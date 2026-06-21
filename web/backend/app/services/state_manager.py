from datetime import datetime

from sqlalchemy.orm import Session

from app.config import settings
import app.database as db
from app.models import DeviceStatus, EventType, MatchEvent
from app.services.commentary_service import trigger_commentary
from app.services.match_service import complete_match, create_match, resume_active_match
from app.services.protocol import GameState
from app.services.serial_logger import format_parse_summary, log_serial
from app.ws.broadcast import broadcast_manager

TIME_WARNINGS = {2400, 1800, 1200, 600, 0}


class StateManager:
    def __init__(self):
        self.last_state: GameState | None = None
        self.current_state = GameState()
        self.current_match_id: int | None = None
        self._warned_times: set[int] = set()
        self._memory_event_id = 0

    def init_from_db(self):
        if not db.db_ready:
            log_serial("WARN", "数据库不可用，跳过续接比赛")
            return
        session = db.open_session()
        if session is None:
            return
        try:
            self.current_match_id = resume_active_match(session)
            if self.current_match_id:
                log_serial("INFO", f"续接进行中的比赛 #{self.current_match_id}")
        except Exception as exc:
            log_serial("WARN", f"读取数据库失败: {exc}")
        finally:
            session.close()

    def _ensure_match(self, session: Session | None, cur: GameState):
        """首次得分/犯规/开始时自动创建比赛，避免未按「开始」键时不触发讲解。"""
        if self.current_match_id:
            return
        if session is not None:
            match = create_match(session, cur)
            self.current_match_id = match.id
            cur.match_id = match.id
            log_serial("INFO", f"检测到比赛活动，自动创建比赛 #{match.id}")
        else:
            self.current_match_id = -1
            cur.match_id = -1
            log_serial("INFO", "检测到比赛活动，内存模式记录（未入库）")

    def _save_event(self, session: Session, event_type: EventType, state: GameState) -> MatchEvent:
        event = MatchEvent(
            match_id=self.current_match_id,
            event_type=event_type,
            a_score=state.a_score,
            b_score=state.b_score,
            a_foul=state.a_foul,
            b_foul=state.b_foul,
            time_remaining=state.time,
            attack_time=state.attack,
            game_state=state.state,
        )
        session.add(event)
        session.commit()
        session.refresh(event)
        return event

    def _event_label(self, event_type: EventType, prev: GameState, cur: GameState) -> str:
        mapping = {
            EventType.SCORE_A: f"HOME 队得分 +1（{prev.a_score}→{cur.a_score}）",
            EventType.SCORE_B: f"AWAY 队得分 +1（{prev.b_score}→{cur.b_score}）",
            EventType.FOUL_A: f"HOME 队犯规 +1（{prev.a_foul}→{cur.a_foul}）",
            EventType.FOUL_B: f"AWAY 队犯规 +1（{prev.b_foul}→{cur.b_foul}）",
            EventType.MATCH_START: "比赛开始",
            EventType.MATCH_PAUSE: "比赛暂停",
            EventType.MATCH_RESUME: "比赛继续",
            EventType.MATCH_END: "比赛结束",
            EventType.TIME_WARNING: f"关键时间节点 剩余{cur.time}秒",
        }
        return mapping.get(event_type, event_type.value)

    def _handle_events(
        self, session: Session | None, prev: GameState, cur: GameState, events: list[EventType]
    ):
        for event_type in events:
            event_id: int | None = None
            if session is not None and self.current_match_id and self.current_match_id > 0:
                saved = self._save_event(session, event_type, cur)
                event_id = saved.id
                log_serial("EVENT", f"{self._event_label(event_type, prev, cur)} → 已写入数据库 #{saved.id}")
                if event_type == EventType.MATCH_END:
                    from app.models import Match
                    match = session.query(Match).filter(Match.id == self.current_match_id).first()
                    if match:
                        complete_match(session, match, cur)
                    self.current_match_id = None
                    cur.match_id = None
            else:
                self._memory_event_id += 1
                event_id = self._memory_event_id
                log_serial("EVENT", f"{self._event_label(event_type, prev, cur)} → 已记录")

            trigger_commentary(
                self.current_match_id if self.current_match_id and self.current_match_id > 0 else 0,
                event_id,
                event_type.value,
                cur.to_dict(),
                persist=session is not None and self.current_match_id is not None and self.current_match_id > 0,
            )

    def process(self, incoming: GameState, raw_line: str, is_tick: bool = False):
        session = db.open_session()
        try:
            incoming.connected = True
            if self.last_state is None:
                self.last_state = incoming.copy()
                self.current_state = incoming.copy()
                self.current_state.match_id = self.current_match_id
                log_serial("INFO", f"原始帧 → {raw_line.strip()}")
                log_serial("PARSE", format_parse_summary(incoming.to_dict()))
                self._broadcast(incoming)
                return

            prev = self.last_state
            cur = incoming.copy()
            cur.match_id = self.current_match_id
            events: list[EventType] = []

            if prev.state == 0 and cur.state == 1 and cur.time >= settings.game_time_seconds - 5:
                self._ensure_match(session, cur)
                self._warned_times.clear()
                events.append(EventType.MATCH_START)

            # 得分/犯规：无论是否按过「开始」，都要检测并触发讲解
            score_or_foul_changed = (
                cur.a_score != prev.a_score
                or cur.b_score != prev.b_score
                or cur.a_foul != prev.a_foul
                or cur.b_foul != prev.b_foul
            )
            if score_or_foul_changed and not self.current_match_id:
                self._ensure_match(session, cur)

            if cur.a_score > prev.a_score:
                events.extend([EventType.SCORE_A] * (cur.a_score - prev.a_score))
            if cur.b_score > prev.b_score:
                events.extend([EventType.SCORE_B] * (cur.b_score - prev.b_score))
            if cur.a_foul > prev.a_foul:
                events.append(EventType.FOUL_A)
            if cur.b_foul > prev.b_foul:
                events.append(EventType.FOUL_B)

            if self.current_match_id:
                if prev.state == 1 and cur.state == 2:
                    events.append(EventType.MATCH_PAUSE)
                if prev.state == 2 and cur.state == 1:
                    events.append(EventType.MATCH_RESUME)
                if cur.time in TIME_WARNINGS and cur.time not in self._warned_times and cur.state == 1:
                    self._warned_times.add(cur.time)
                    events.append(EventType.TIME_WARNING)
                if cur.time == 0 and cur.state == 0 and prev.time > 0:
                    events.append(EventType.MATCH_END)

            if not is_tick:
                log_serial("INFO", f"原始帧 → {raw_line.strip()}")
            elif settings.serial_log_verbose:
                log_serial("INFO", f"心跳 tick（剩余 {cur.time} 秒，进攻 {cur.attack} 秒）")

            if not is_tick or events:
                log_serial("PARSE", format_parse_summary(cur.to_dict()))

            if events:
                self._handle_events(session, prev, cur, events)

            self.last_state = cur.copy()
            self.current_state = cur.copy()
            if session is not None:
                self._update_device(session, True)
            self._broadcast(cur)
        except Exception as exc:
            log_serial("ERROR", f"处理状态失败: {exc}")
            if session is not None:
                session.rollback()
        finally:
            if session is not None:
                session.close()

    def set_disconnected(self):
        self.current_state.connected = False
        session = db.open_session()
        if session:
            try:
                self._update_device(session, False)
            except Exception as exc:
                log_serial("WARN", f"更新设备状态失败: {exc}")
            finally:
                session.close()
        self._broadcast(self.current_state)

    def _update_device(self, session: Session, connected: bool):
        row = session.query(DeviceStatus).first()
        if not row:
            row = DeviceStatus()
            session.add(row)
        row.serial_port = settings.serial_port
        row.is_connected = connected
        if connected:
            row.last_heartbeat = datetime.now()
        session.commit()

    def _broadcast(self, state: GameState):
        broadcast_manager.broadcast_state(state.to_dict())


state_manager = StateManager()

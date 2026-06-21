from typing import Generator

from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.orm import Session

from app.config import settings
import app.database as db
from app.models import Match, MatchCommentary, MatchEvent
from app.schemas import (
    CommentaryOut,
    DeviceStatusOut,
    LiveResponse,
    LiveState,
    MatchEventOut,
    MatchListResponse,
    MatchOut,
)
from app.services.state_manager import state_manager

router = APIRouter(prefix="/api")


def get_db_optional() -> Generator[Session | None, None, None]:
    session = db.open_session()
    if session is None:
        yield None
        return
    try:
        yield session
    finally:
        session.close()


@router.get("/live", response_model=LiveResponse)
def get_live(db: Session | None = Depends(get_db_optional)):
    s = state_manager.current_state
    live = LiveState(
        a_score=s.a_score,
        b_score=s.b_score,
        a_foul=s.a_foul,
        b_foul=s.b_foul,
        time=s.time,
        attack=s.attack,
        state=s.state,
        match_id=s.match_id if s.match_id and s.match_id > 0 else None,
        connected=s.connected,
    )
    recent: list[CommentaryOut] = []
    if db and s.match_id and s.match_id > 0:
        rows = (
            db.query(MatchCommentary)
            .filter(MatchCommentary.match_id == s.match_id)
            .order_by(MatchCommentary.id.desc())
            .limit(20)
            .all()
        )
        recent = [CommentaryOut.model_validate(r) for r in reversed(rows)]
    return LiveResponse(live=live, recent_commentaries=recent)


@router.get("/device/status", response_model=DeviceStatusOut)
def device_status(db: Session | None = Depends(get_db_optional)):
    from app.models import DeviceStatus

    if db:
        row = db.query(DeviceStatus).first()
        if row:
            return DeviceStatusOut.model_validate(row)
    return DeviceStatusOut(
        serial_port=settings.serial_port,
        is_connected=state_manager.current_state.connected,
    )


@router.get("/matches", response_model=MatchListResponse)
def list_matches(
    page: int = Query(1, ge=1),
    page_size: int = Query(20, ge=1, le=100),
    db: Session | None = Depends(get_db_optional),
):
    if not db:
        return MatchListResponse(total=0, items=[])
    q = db.query(Match).order_by(Match.id.desc())
    total = q.count()
    items = q.offset((page - 1) * page_size).limit(page_size).all()
    return MatchListResponse(total=total, items=[MatchOut.model_validate(m) for m in items])


@router.get("/matches/{match_id}", response_model=MatchOut)
def get_match(match_id: int, db: Session | None = Depends(get_db_optional)):
    if not db:
        raise HTTPException(status_code=503, detail="数据库未连接")
    match = db.query(Match).filter(Match.id == match_id).first()
    if not match:
        raise HTTPException(status_code=404, detail="比赛不存在")
    return MatchOut.model_validate(match)


@router.get("/matches/{match_id}/events", response_model=list[MatchEventOut])
def get_match_events(match_id: int, db: Session | None = Depends(get_db_optional)):
    if not db:
        return []
    rows = (
        db.query(MatchEvent)
        .filter(MatchEvent.match_id == match_id)
        .order_by(MatchEvent.id.asc())
        .all()
    )
    return [MatchEventOut.model_validate(r) for r in rows]


@router.get("/matches/{match_id}/commentaries", response_model=list[CommentaryOut])
def get_match_commentaries(match_id: int, db: Session | None = Depends(get_db_optional)):
    if not db:
        return []
    rows = (
        db.query(MatchCommentary)
        .filter(MatchCommentary.match_id == match_id)
        .order_by(MatchCommentary.id.asc())
        .all()
    )
    return [CommentaryOut.model_validate(r) for r in rows]

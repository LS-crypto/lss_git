from datetime import datetime
from enum import Enum

from sqlalchemy import BigInteger, Boolean, DateTime, Enum as SAEnum, ForeignKey, Integer, String, Text, func
from sqlalchemy.orm import Mapped, mapped_column, relationship

from app.database import Base


class MatchStatus(str, Enum):
    ACTIVE = "active"
    COMPLETED = "completed"
    ABORTED = "aborted"


class EventType(str, Enum):
    MATCH_START = "match_start"
    MATCH_PAUSE = "match_pause"
    MATCH_RESUME = "match_resume"
    MATCH_END = "match_end"
    SCORE_A = "score_a"
    SCORE_B = "score_b"
    FOUL_A = "foul_a"
    FOUL_B = "foul_b"
    TIME_WARNING = "time_warning"


class CommentaryStatus(str, Enum):
    PENDING = "pending"
    DONE = "done"
    FAILED = "failed"


class Match(Base):
    __tablename__ = "matches"

    id: Mapped[int] = mapped_column(BigInteger, primary_key=True, autoincrement=True)
    team_a_name: Mapped[str] = mapped_column(String(64), default="HOME")
    team_b_name: Mapped[str] = mapped_column(String(64), default="AWAY")
    status: Mapped[MatchStatus] = mapped_column(
        SAEnum(MatchStatus, values_callable=lambda obj: [e.value for e in obj], native_enum=False, length=20),
        default=MatchStatus.ACTIVE,
    )
    started_at: Mapped[datetime] = mapped_column(DateTime, server_default=func.now())
    ended_at: Mapped[datetime | None] = mapped_column(DateTime, nullable=True)
    final_a_score: Mapped[int] = mapped_column(Integer, default=0)
    final_b_score: Mapped[int] = mapped_column(Integer, default=0)
    final_a_foul: Mapped[int] = mapped_column(Integer, default=0)
    final_b_foul: Mapped[int] = mapped_column(Integer, default=0)

    events: Mapped[list["MatchEvent"]] = relationship(back_populates="match")
    commentaries: Mapped[list["MatchCommentary"]] = relationship(back_populates="match")


class MatchEvent(Base):
    __tablename__ = "match_events"

    id: Mapped[int] = mapped_column(BigInteger, primary_key=True, autoincrement=True)
    match_id: Mapped[int] = mapped_column(BigInteger, ForeignKey("matches.id", ondelete="CASCADE"))
    event_type: Mapped[EventType] = mapped_column(
        SAEnum(EventType, values_callable=lambda obj: [e.value for e in obj], native_enum=False, length=32)
    )
    a_score: Mapped[int] = mapped_column(Integer, default=0)
    b_score: Mapped[int] = mapped_column(Integer, default=0)
    a_foul: Mapped[int] = mapped_column(Integer, default=0)
    b_foul: Mapped[int] = mapped_column(Integer, default=0)
    time_remaining: Mapped[int] = mapped_column(Integer, default=0)
    attack_time: Mapped[int] = mapped_column(Integer, default=0)
    game_state: Mapped[int] = mapped_column(Integer, default=0)
    created_at: Mapped[datetime] = mapped_column(DateTime, server_default=func.now())

    match: Mapped["Match"] = relationship(back_populates="events")


class DeviceStatus(Base):
    __tablename__ = "device_status"

    id: Mapped[int] = mapped_column(Integer, primary_key=True, autoincrement=True)
    serial_port: Mapped[str] = mapped_column(String(32), default="")
    is_connected: Mapped[bool] = mapped_column(Boolean, default=False)
    last_heartbeat: Mapped[datetime | None] = mapped_column(DateTime, nullable=True)
    updated_at: Mapped[datetime] = mapped_column(DateTime, server_default=func.now(), onupdate=func.now())


class MatchCommentary(Base):
    __tablename__ = "match_commentaries"

    id: Mapped[int] = mapped_column(BigInteger, primary_key=True, autoincrement=True)
    match_id: Mapped[int] = mapped_column(BigInteger, ForeignKey("matches.id", ondelete="CASCADE"))
    event_id: Mapped[int | None] = mapped_column(
        BigInteger, ForeignKey("match_events.id", ondelete="SET NULL"), nullable=True
    )
    event_type: Mapped[str | None] = mapped_column(String(32), nullable=True)
    content: Mapped[str] = mapped_column(Text)
    status: Mapped[CommentaryStatus] = mapped_column(
        SAEnum(CommentaryStatus, values_callable=lambda obj: [e.value for e in obj], native_enum=False, length=16),
        default=CommentaryStatus.PENDING,
    )
    created_at: Mapped[datetime] = mapped_column(DateTime, server_default=func.now())
    updated_at: Mapped[datetime] = mapped_column(DateTime, server_default=func.now(), onupdate=func.now())

    match: Mapped["Match"] = relationship(back_populates="commentaries")

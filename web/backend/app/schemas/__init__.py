from datetime import datetime
from typing import Optional

from pydantic import BaseModel, ConfigDict


class LiveState(BaseModel):
    a_score: int = 0
    b_score: int = 0
    a_foul: int = 0
    b_foul: int = 0
    time: int = 2400
    attack: int = 24
    state: int = 0
    match_id: Optional[int] = None
    connected: bool = False


class LiveResponse(BaseModel):
    live: LiveState
    recent_commentaries: list["CommentaryOut"] = []


class DeviceStatusOut(BaseModel):
    serial_port: str
    is_connected: bool
    last_heartbeat: Optional[datetime] = None

    model_config = ConfigDict(from_attributes=True)


class MatchOut(BaseModel):
    id: int
    team_a_name: str
    team_b_name: str
    status: str
    started_at: datetime
    ended_at: Optional[datetime] = None
    final_a_score: int
    final_b_score: int
    final_a_foul: int
    final_b_foul: int

    model_config = ConfigDict(from_attributes=True)


class MatchListResponse(BaseModel):
    total: int
    items: list[MatchOut]


class MatchEventOut(BaseModel):
    id: int
    match_id: int
    event_type: str
    a_score: int
    b_score: int
    a_foul: int
    b_foul: int
    time_remaining: int
    attack_time: int
    game_state: int
    created_at: datetime

    model_config = ConfigDict(from_attributes=True)


class CommentaryOut(BaseModel):
    id: int
    match_id: int
    event_id: Optional[int] = None
    event_type: Optional[str] = None
    content: str
    status: str
    created_at: datetime

    model_config = ConfigDict(from_attributes=True)


LiveResponse.model_rebuild()

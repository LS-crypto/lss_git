from datetime import datetime

from sqlalchemy.orm import Session

from app.models import Match, MatchStatus
from app.services.protocol import GameState


def get_active_match(db: Session) -> Match | None:
    return db.query(Match).filter(Match.status == MatchStatus.ACTIVE).order_by(Match.id.desc()).first()


def create_match(db: Session, state: GameState) -> Match:
    active = get_active_match(db)
    if active:
        active.status = MatchStatus.ABORTED
        active.ended_at = datetime.now()
    match = Match(
        team_a_name="HOME",
        team_b_name="AWAY",
        status=MatchStatus.ACTIVE,
        started_at=datetime.now(),
    )
    db.add(match)
    db.commit()
    db.refresh(match)
    return match


def complete_match(db: Session, match: Match, state: GameState):
    match.status = MatchStatus.COMPLETED
    match.ended_at = datetime.now()
    match.final_a_score = state.a_score
    match.final_b_score = state.b_score
    match.final_a_foul = state.a_foul
    match.final_b_foul = state.b_foul
    db.commit()


def resume_active_match(db: Session) -> int | None:
    active = get_active_match(db)
    return active.id if active else None

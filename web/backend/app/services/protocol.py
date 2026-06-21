import re
from dataclasses import dataclass, asdict
from typing import Optional

SERIAL_PATTERN = re.compile(
    r"A_SCORE:(?P<a_score>\d+),B_SCORE:(?P<b_score>\d+),"
    r"A_FOUL:(?P<a_foul>\d+),B_FOUL:(?P<b_foul>\d+),"
    r"TIME:(?P<time>\d+),ATTACK:(?P<attack>\d+),STATE:(?P<state>\d+)"
)


@dataclass
class GameState:
    a_score: int = 0
    b_score: int = 0
    a_foul: int = 0
    b_foul: int = 0
    time: int = 2400
    attack: int = 24
    state: int = 0
    match_id: Optional[int] = None
    connected: bool = False

    def to_dict(self) -> dict:
        return asdict(self)

    def copy(self) -> "GameState":
        return GameState(**self.to_dict())


def parse_serial_line(line: str) -> Optional[GameState]:
    line = line.strip()
    m = SERIAL_PATTERN.match(line)
    if not m:
        return None
    return GameState(
        a_score=int(m.group("a_score")),
        b_score=int(m.group("b_score")),
        a_foul=int(m.group("a_foul")),
        b_foul=int(m.group("b_foul")),
        time=int(m.group("time")),
        attack=int(m.group("attack")),
        state=int(m.group("state")),
    )

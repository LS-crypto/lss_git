import logging
from datetime import datetime

from app.ws.broadcast import broadcast_manager

logger = logging.getLogger("basketball.serial")

STATE_LABELS = {0: "停止", 1: "运行中", 2: "暂停"}


def _prefix(level: str) -> str:
    return {
        "INFO": "[串口]",
        "PARSE": "[解析]",
        "EVENT": "[事件]",
        "COMMENTARY": "[讲解]",
        "WARN": "[警告]",
        "ERROR": "[错误]",
    }.get(level, "[日志]")


def log_serial(level: str, message: str):
    line = f"{_prefix(level)} {message}"
    if level == "ERROR":
        logger.error(line)
    elif level == "WARN":
        logger.warning(line)
    else:
        logger.info(line)
    broadcast_manager.broadcast_log(level, message)


def format_time(seconds: int) -> str:
    m, s = divmod(max(0, seconds), 60)
    return f"{m:02d}:{s:02d}"


def format_parse_summary(state: dict) -> str:
    return (
        f"HOME {state['a_score']}分 | AWAY {state['b_score']}分 | "
        f"犯规 {state['a_foul']}:{state['b_foul']} | "
        f"剩余 {format_time(state['time'])} | "
        f"进攻 {state['attack']}秒 | "
        f"状态: {STATE_LABELS.get(state['state'], '未知')}"
    )

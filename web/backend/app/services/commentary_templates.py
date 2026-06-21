EVENT_LABELS = {
    "score_a": "HOME 得分",
    "score_b": "AWAY 得分",
    "foul_a": "HOME 犯规",
    "foul_b": "AWAY 犯规",
    "match_start": "比赛开始",
    "match_pause": "比赛暂停",
    "match_resume": "比赛继续",
    "match_end": "比赛结束",
    "time_warning": "时间提醒",
}


def template_commentary(event_type: str, state: dict) -> str:
    a, b = state["a_score"], state["b_score"]
    if event_type == "score_a":
        return f"HOME 队得分！当前比分 {a} 比 {b}。"
    if event_type == "score_b":
        return f"AWAY 队得分！当前比分 {a} 比 {b}。"
    if event_type == "foul_a":
        return f"HOME 队犯规，当前犯规 {state['a_foul']} 次，比分 {a} 比 {b}。"
    if event_type == "foul_b":
        return f"AWAY 队犯规，当前犯规 {state['b_foul']} 次，比分 {a} 比 {b}。"
    if event_type == "match_start":
        return "比赛开始！双方蓄势待发，让我们见证精彩对决！"
    if event_type == "match_pause":
        return "比赛暂停，双方稍作调整。"
    if event_type == "match_resume":
        return "比赛继续！双方回到赛场。"
    if event_type == "match_end":
        return f"比赛结束！最终比分 HOME {a} 比 AWAY {b}。"
    if event_type == "time_warning":
        mins = state["time"] // 60
        return f"时间提醒：比赛剩余 {mins} 分钟。"
    return f"比赛动态更新，当前比分 {a} 比 {b}。"


def should_trigger_commentary(event_type: str) -> bool:
    if event_type in ("score_a", "score_b"):
        return True
    if event_type in ("match_start", "match_end"):
        return True
    return event_type in ("foul_a", "foul_b", "match_pause", "match_resume", "time_warning")


def build_qwen_prompt(event_type: str, state: dict) -> str:
    label = EVENT_LABELS.get(event_type, event_type)
    m, s = divmod(state["time"], 60)
    return (
        f"事件: {event_type}（{label}）\n"
        f"当前比分: HOME {state['a_score']} - AWAY {state['b_score']}\n"
        f"犯规: HOME {state['a_foul']} - AWAY {state['b_foul']}\n"
        f"剩余时间: {m:02d}:{s:02d}\n"
        f"24秒进攻: {state['attack']}秒\n"
        f"状态: {state['state']}\n"
        f"请用1-2句激情简体中文实时口播解说。"
    )

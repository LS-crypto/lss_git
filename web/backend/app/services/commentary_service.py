import itertools
from concurrent.futures import ThreadPoolExecutor

import app.database as db
from app.config import settings
from app.models import CommentaryStatus, MatchCommentary
from app.services.commentary_templates import (
    EVENT_LABELS,
    build_qwen_prompt,
    should_trigger_commentary,
    template_commentary,
)
from app.services.serial_logger import log_serial
from app.ws.broadcast import broadcast_manager

_executor = ThreadPoolExecutor(max_workers=2, thread_name_prefix="qwen")
_memory_commentary_id = itertools.count(1)


def _call_qwen(prompt: str) -> str | None:
    if not settings.qwen_commentary_enabled or not settings.dashscope_api_key:
        return None
    if settings.dashscope_api_key.startswith("sk-your"):
        return None
    try:
        import dashscope
        from dashscope import Generation

        dashscope.api_key = settings.dashscope_api_key
        resp = Generation.call(
            model=settings.qwen_model,
            messages=[
                {
                    "role": "system",
                    "content": (
                        "你是一名篮球比赛现场解说员。"
                        "用简洁、有激情的简体中文做实时口播，1~2句话，不超过80字。"
                    ),
                },
                {"role": "user", "content": prompt},
            ],
            max_tokens=settings.qwen_max_tokens,
            result_format="message",
        )
        if resp.status_code == 200:
            return resp.output.choices[0].message.content.strip()
        log_serial("WARN", f"Qwen 返回异常 status={resp.status_code} msg={getattr(resp, 'message', '')}")
    except Exception as exc:
        log_serial("WARN", f"Qwen 调用失败: {exc}")
    return None


def _polish_commentary(
    commentary_id: int,
    event_type: str,
    state: dict,
    template_text: str,
    persist: bool,
):
    ai_text = _call_qwen(build_qwen_prompt(event_type, state))
    content = ai_text or template_text
    status = "done" if ai_text else "failed"

    if ai_text:
        log_serial("COMMENTARY", f"Qwen 润色完成: 「{ai_text}」")
    else:
        log_serial("COMMENTARY", f"保留模板播报: {template_text}")

    if persist and db.db_ready:
        session = db.open_session()
        if session:
            try:
                row = session.query(MatchCommentary).filter(MatchCommentary.id == commentary_id).first()
                if row:
                    row.content = content
                    row.status = CommentaryStatus.DONE if ai_text else CommentaryStatus.FAILED
                    session.commit()
                    status = row.status.value
            finally:
                session.close()

    broadcast_manager.broadcast_commentary({
        "commentary_id": commentary_id,
        "match_id": state.get("match_id"),
        "event_type": event_type,
        "event_label": EVENT_LABELS.get(event_type, event_type),
        "status": status,
        "content": content,
    })


def trigger_commentary(
    match_id: int,
    event_id: int | None,
    event_type: str,
    state: dict,
    persist: bool = True,
):
    if not should_trigger_commentary(event_type):
        return

    template_text = template_commentary(event_type, state)
    log_serial("COMMENTARY", f"即时播报: {template_text}")

    commentary_id = next(_memory_commentary_id)
    if persist and db.db_ready and match_id > 0:
        session = db.open_session()
        if session:
            try:
                row = MatchCommentary(
                    match_id=match_id,
                    event_id=event_id,
                    event_type=event_type,
                    content=template_text,
                    status=CommentaryStatus.PENDING,
                )
                session.add(row)
                session.commit()
                session.refresh(row)
                commentary_id = row.id
            finally:
                session.close()

    broadcast_manager.broadcast_commentary({
        "commentary_id": commentary_id,
        "match_id": match_id,
        "event_id": event_id,
        "event_type": event_type,
        "event_label": EVENT_LABELS.get(event_type, event_type),
        "status": "pending",
        "content": template_text,
    })

    if settings.qwen_commentary_enabled and settings.dashscope_api_key:
        _executor.submit(
            _polish_commentary,
            commentary_id,
            event_type,
            state.copy(),
            template_text,
            persist and db.db_ready and match_id > 0,
        )

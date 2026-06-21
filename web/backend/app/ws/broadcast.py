import asyncio
import json
from datetime import datetime
from typing import Any, Callable, Optional, Set

from fastapi import WebSocket


class BroadcastManager:
    def __init__(self):
        self._clients: Set[WebSocket] = set()
        self._loop: Optional[asyncio.AbstractEventLoop] = None

    def set_loop(self, loop: asyncio.AbstractEventLoop):
        self._loop = loop

    async def connect(self, ws: WebSocket):
        await ws.accept()
        self._clients.add(ws)

    def disconnect(self, ws: WebSocket):
        self._clients.discard(ws)

    async def _send_all(self, payload: dict[str, Any]):
        dead: list[WebSocket] = []
        text = json.dumps(payload, ensure_ascii=False, default=str)
        for ws in list(self._clients):
            try:
                await ws.send_text(text)
            except Exception:
                dead.append(ws)
        for ws in dead:
            self.disconnect(ws)

    def broadcast_sync(self, payload: dict[str, Any]):
        if not self._clients:
            return
        if self._loop and self._loop.is_running():
            asyncio.run_coroutine_threadsafe(self._send_all(payload), self._loop)
        else:
            try:
                loop = asyncio.get_event_loop()
                if loop.is_running():
                    asyncio.run_coroutine_threadsafe(self._send_all(payload), loop)
            except RuntimeError:
                pass

    async def broadcast(self, payload: dict[str, Any]):
        await self._send_all(payload)

    def broadcast_state(self, state: dict[str, Any]):
        self.broadcast_sync({"type": "state", **state})

    def broadcast_log(self, level: str, message: str):
        self.broadcast_sync({
            "type": "log",
            "level": level,
            "message": message,
            "ts": datetime.now().isoformat(timespec="seconds"),
        })

    def broadcast_commentary(self, data: dict[str, Any]):
        self.broadcast_sync({"type": "commentary", **data})


broadcast_manager = BroadcastManager()

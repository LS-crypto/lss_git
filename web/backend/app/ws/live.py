from fastapi import APIRouter, WebSocket, WebSocketDisconnect

from app.services.state_manager import state_manager
from app.ws.broadcast import broadcast_manager

router = APIRouter()


@router.websocket("/ws/live")
async def ws_live(ws: WebSocket):
    await broadcast_manager.connect(ws)
    try:
        await ws.send_json({"type": "state", **state_manager.current_state.to_dict()})
        while True:
            await ws.receive_text()
    except WebSocketDisconnect:
        broadcast_manager.disconnect(ws)

import asyncio
import logging
from contextlib import asynccontextmanager

from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware

from app.api.routes import router as api_router
from app.config import settings
from app.database import db_ready, setup_database
from app.services.serial_logger import log_serial
from app.services.serial_reader import serial_reader
from app.ws.broadcast import broadcast_manager
from app.ws.live import router as ws_router

logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s %(levelname)s %(message)s",
)


@asynccontextmanager
async def lifespan(app: FastAPI):
    broadcast_manager.set_loop(asyncio.get_running_loop())
    if setup_database():
        log_serial("INFO", "数据库连接成功，历史记录功能已启用")
    else:
        log_serial(
            "WARN",
            "数据库未连接：请修改 .env 中 DATABASE_URL 为正确的 MySQL 密码，"
            "或删除 DATABASE_URL 让系统自动使用 SQLite",
        )
    serial_reader.start()
    yield
    serial_reader.stop()


app = FastAPI(title="Basketball Score API", lifespan=lifespan)

app.add_middleware(
    CORSMiddleware,
    allow_origins=settings.cors_origin_list,
    allow_credentials=True,
    allow_methods=["GET"],
    allow_headers=["*"],
)

app.include_router(api_router)
app.include_router(ws_router)


@app.get("/")
def root():
    return {
        "name": "Basketball Score Backend",
        "mode": "read-only",
        "db_ready": db_ready,
        "note": "仅展示数据，请使用硬件按键操作计分器",
    }

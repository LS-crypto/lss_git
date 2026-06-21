import logging
from pathlib import Path

from sqlalchemy import create_engine, text
from sqlalchemy.orm import DeclarativeBase, sessionmaker

from app.config import settings

logger = logging.getLogger("basketball.db")

db_ready = False
engine = None
SessionLocal = None


class Base(DeclarativeBase):
    pass


def _make_engine(url: str):
    kwargs = {"pool_pre_ping": True}
    if url.startswith("sqlite"):
        kwargs["connect_args"] = {"check_same_thread": False}
    else:
        kwargs["pool_recycle"] = 3600
    return create_engine(url, **kwargs)


def setup_database() -> bool:
    """尝试连接数据库并建表；MySQL 失败时自动回退 SQLite。"""
    global engine, SessionLocal, db_ready

    candidates: list[str] = [settings.database_url]
    if not settings.database_url.startswith("sqlite"):
        sqlite_path = Path(__file__).resolve().parent.parent / "data" / "basketball_score.db"
        sqlite_path.parent.mkdir(parents=True, exist_ok=True)
        candidates.append(f"sqlite:///{sqlite_path.as_posix()}")

    last_error: Exception | None = None
    for url in candidates:
        try:
            eng = _make_engine(url)
            with eng.connect() as conn:
                conn.execute(text("SELECT 1"))
            # 延迟导入，确保模型已注册到 Base.metadata
            import app.models  # noqa: F401

            Base.metadata.create_all(bind=eng)
            engine = eng
            SessionLocal = sessionmaker(autocommit=False, autoflush=False, bind=engine)
            db_ready = True
            if url.startswith("sqlite"):
                logger.info("[数据库] 已连接 SQLite: %s", url)
            else:
                logger.info("[数据库] 已连接 MySQL")
            _seed_device_status()
            return True
        except Exception as exc:
            last_error = exc
            logger.warning("[数据库] 连接失败 (%s): %s", url.split("@")[-1] if "@" in url else url, exc)

    db_ready = False
    logger.error(
        "[数据库] 无法连接任何数据库，将以「仅内存模式」运行（实时展示可用，历史记录不可用）。"
        "请检查 .env 中 DATABASE_URL 的用户名和密码。"
    )
    if last_error:
        logger.error("[数据库] 最后一次错误: %s", last_error)
    return False


def _seed_device_status():
    if SessionLocal is None:
        return
    from app.models import DeviceStatus

    db = SessionLocal()
    try:
        if not db.query(DeviceStatus).first():
            db.add(DeviceStatus())
            db.commit()
    finally:
        db.close()


def open_session():
    """获取数据库会话（运行时读取 SessionLocal，避免导入快照为 None）。"""
    if not db_ready or SessionLocal is None:
        return None
    return SessionLocal()


def get_db():
    db = open_session()
    if db is None:
        raise RuntimeError("数据库未就绪")
    try:
        yield db
    finally:
        db.close()

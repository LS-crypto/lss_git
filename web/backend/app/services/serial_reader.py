import threading
import time

from app.config import settings
from app.services.protocol import parse_serial_line
from app.services.serial_logger import log_serial
from app.services.state_manager import state_manager


class SerialReader:
    def __init__(self):
        self._thread: threading.Thread | None = None
        self._stop = threading.Event()

    def start(self):
        state_manager.init_from_db()
        self._stop.clear()
        self._thread = threading.Thread(target=self._run, daemon=True, name="serial-reader")
        self._thread.start()

    def stop(self):
        self._stop.set()

    def _run(self):
        if settings.serial_mock:
            self._run_mock()
            return
        while not self._stop.is_set():
            try:
                import serial

                log_serial("INFO", f"正在监听 {settings.serial_port} @ {settings.serial_baud} …")
                with serial.Serial(
                    settings.serial_port,
                    settings.serial_baud,
                    timeout=1,
                ) as ser:
                    log_serial("INFO", "连接成功，等待硬件数据")
                    while not self._stop.is_set():
                        raw = ser.readline()
                        if not raw:
                            continue
                        line = raw.decode("utf-8", errors="ignore")
                        parsed = parse_serial_line(line)
                        if parsed is None:
                            log_serial("WARN", f"解析失败，丢弃: {line.strip()}")
                            continue
                        prev = state_manager.last_state
                        is_tick = (
                            prev is not None
                            and parsed.a_score == prev.a_score
                            and parsed.b_score == prev.b_score
                            and parsed.a_foul == prev.a_foul
                            and parsed.b_foul == prev.b_foul
                            and parsed.state == prev.state
                            and (parsed.time != prev.time or parsed.attack != prev.attack)
                        )
                        state_manager.process(parsed, line, is_tick=is_tick)
            except Exception as exc:
                state_manager.set_disconnected()
                log_serial("WARN", f"串口读取失败: {exc}，3秒后重连…")
                time.sleep(3)

    def _run_mock(self):
        log_serial("INFO", "模拟模式：未连接真实串口，等待 Web 演示数据")
        state_manager.set_disconnected()
        while not self._stop.is_set():
            time.sleep(1)


serial_reader = SerialReader()

"""Transporte serial: leitura em thread, histórico de linhas e rastreio das tags lidas."""

from __future__ import annotations

import re
import threading
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Optional

import serial
from serial.tools import list_ports

TAG_STREAM_RE = re.compile(r"^#T\+@([^|]*)\|([^|]*)\|([^|]*)\|([^|]*)(?:\|(on|off))?$", re.I)


@dataclass
class Line:
    ts: float
    text: str


@dataclass
class TagInfo:
    epc: str
    tid: str = ""
    ant: str = ""
    rssi: str = ""
    count: int = 1

    def label(self) -> str:
        tid = self.tid or "-"
        return f"EPC {self.epc} | TID {tid} | ANT {self.ant} | RSSI {self.rssi} | lido {self.count}x"


def parse_tags_line(text: str) -> list[TagInfo]:
    """Interpreta '#tags:@EPC|TID|ANT|RSSI@EPC2...' (ou apenas '@EPC' sem os demais campos)."""
    if not text.lower().startswith("#tags:"):
        return []
    tags = []
    for chunk in text[6:].split("@"):
        chunk = chunk.strip()
        if not chunk:
            continue
        parts = chunk.split("|")
        parts += [""] * (4 - len(parts))
        tags.append(TagInfo(epc=parts[0], tid=parts[1], ant=parts[2], rssi=parts[3]))
    return tags


DEVICE_VID = 0x0001
DEVICE_PID = 0x0001


def list_serial_ports() -> list[tuple[str, str]]:
    return [(p.device, p.description) for p in list_ports.comports()]


def find_device_ports() -> list[str]:
    """Portas cujo USB tem VID=0x0001 e PID=0x0001 (definidos no firmware)."""
    return [p.device for p in list_ports.comports() if p.vid == DEVICE_VID and p.pid == DEVICE_PID]


class SerialLink:
    def __init__(self, port: str, baud: int = 115200, log_path: Optional[Path] = None):
        self.port = port
        self.baud = baud
        self.lines: list[Line] = []
        self.tags: dict[str, TagInfo] = {}
        self.connected = False
        self._ser: Optional[serial.Serial] = None
        self._lock = threading.Lock()
        self._stop = threading.Event()
        self._thread: Optional[threading.Thread] = None
        self._log = open(log_path, "a", encoding="utf-8") if log_path else None
        self._t0 = time.time()

    # ------------------------------------------------------------------ conexão
    def open(self) -> None:
        self._ser = serial.Serial(self.port, self.baud, timeout=0.1)
        # CDC nativo do ESP32-S3 (USBCDC) so transmite com DTR ativo (porta "aberta" pelo host),
        # como fazem os terminais seriais. RTS fica baixo para nao disparar reset.
        try:
            self._ser.dtr = True
            self._ser.rts = False
        except (OSError, serial.SerialException):
            pass
        self._ser.reset_input_buffer()
        self.connected = True
        self._stop.clear()
        self._thread = threading.Thread(target=self._run, daemon=True)
        self._thread.start()

    def close(self) -> None:
        self._stop.set()
        if self._thread:
            self._thread.join(timeout=1)
        self._thread = None
        if self._ser:
            try:
                self._ser.close()
            except (OSError, serial.SerialException):
                pass
        self._ser = None
        self.connected = False

    def shutdown(self) -> None:
        self.close()
        if self._log:
            self._log.close()
            self._log = None

    def reconnect(self, timeout: float = 40.0) -> bool:
        """Fecha e tenta reabrir a porta (útil depois de #restart, a porta USB reenumera)."""
        self.close()
        deadline = time.time() + timeout
        time.sleep(1.0)
        while time.time() < deadline:
            try:
                self.open()
                return True
            except (OSError, serial.SerialException):
                time.sleep(0.5)
        return False

    # ------------------------------------------------------------------ I/O
    def _log_write(self, direction: str, text: str) -> None:
        if self._log:
            self._log.write(f"{time.time() - self._t0:9.3f} {direction} {text}\n")
            self._log.flush()

    def _run(self) -> None:
        buffer = b""
        while not self._stop.is_set():
            try:
                chunk = self._ser.read(256) if self._ser else b""
            except (OSError, serial.SerialException):
                self.connected = False
                return
            if not chunk:
                continue
            buffer += chunk
            while b"\n" in buffer:
                raw, buffer = buffer.split(b"\n", 1)
                text = raw.decode("utf-8", errors="replace").strip("\r \x00")
                if text:
                    self._push(text)

    def _push(self, text: str) -> None:
        match = TAG_STREAM_RE.match(text)
        with self._lock:
            self.lines.append(Line(time.time(), text))
            if match:
                epc, tid, ant, rssi = match.group(1), match.group(2), match.group(3), match.group(4)
                key = tid or epc
                known = self.tags.get(key)
                if known:
                    known.count += 1
                    known.ant, known.rssi = ant, rssi
                else:
                    self.tags[key] = TagInfo(epc, tid, ant, rssi)
        self._log_write("RX", text)

    def send(self, cmd: str) -> None:
        if not self._ser or not self.connected:
            raise serial.SerialException("porta serial desconectada")
        self._log_write("TX", cmd)
        self._ser.write((cmd + "\n").encode("utf-8"))
        self._ser.flush()

    def mark(self) -> int:
        with self._lock:
            return len(self.lines)

    def lines_after(self, mark: int) -> list[Line]:
        with self._lock:
            return self.lines[mark:]

    def clear_tags(self) -> None:
        with self._lock:
            self.tags.clear()

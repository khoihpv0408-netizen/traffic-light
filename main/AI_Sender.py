"""
AI_Sender.py — Script trung tâm
Đọc số xe từ shared_counts.json (ghi bởi 4 AI_*.py)
rồi gửi lên ESP32 qua 1 cổng serial duy nhất.

Cách chạy:
  1. Khởi động 4 terminal, mỗi terminal chạy 1 script:
       python AI_North.py
       python AI_South.py
       python AI_East.py
       python AI_West.py
  2. Terminal thứ 5 chạy sender này:
       python AI_Sender.py --port COM3
"""
import argparse, json, pathlib, time
from typing import Optional, Tuple

try:
    import serial
except ImportError:
    print("[ERROR] Chua cai pyserial. Chay: pip install pyserial")
    raise

# ── CLI ──────────────────────────────────────────────────────────
parser = argparse.ArgumentParser()
parser.add_argument("--port",     default="COM3",  help="Cong serial ESP32 (default: COM3)")
parser.add_argument("--baud",     type=int, default=115200)
parser.add_argument("--interval", type=float, default=0.1,
                    help="Tan suat gui (giay, default: 0.1s = 10Hz)")
parser.add_argument("--stale",    type=float, default=5.0,
                    help="Sau bao nhieu giay khong cap nhat thi coi la 0 xe (default: 5s)")
args = parser.parse_args()

SHARED_FILE  = pathlib.Path(__file__).parent / "shared_counts.json"
AI_MSG_HEADER = 0xAA

# ── Xóa file cũ ngay khi khởi động ──────────────────────────────
# Tránh dùng dữ liệu thừa từ lần chạy trước.
if SHARED_FILE.exists():
    SHARED_FILE.unlink()
    print("[INFO] Da xoa shared_counts.json cu")

# ── Helpers ───────────────────────────────────────────────────────
def read_counts() -> Tuple[int, int, int, int]:
    """Đọc counts từ file JSON. Hướng nào stale → trả về 0."""
    if not SHARED_FILE.exists():
        return 0, 0, 0, 0
    try:
        with open(SHARED_FILE, "r") as f:
            data = json.load(f)
    except Exception:
        return 0, 0, 0, 0

    now = time.time()
    def get(direction: str) -> int:
        entry = data.get(direction, {})
        if now - entry.get("ts", 0) > args.stale:
            return 0
        return min(255, max(0, int(entry.get("count", 0))))

    return get("north"), get("south"), get("east"), get("west")

def build_frame(n: int, s: int, e: int, w: int) -> bytes:
    crc = n ^ s ^ e ^ w
    return bytes([AI_MSG_HEADER, n, s, e, w, crc])

def open_serial() -> Optional[serial.Serial]:
    """Mở cổng serial, trả None nếu thất bại."""
    try:
        s = serial.Serial(args.port, args.baud, timeout=1)
        print(f"[INFO] Ket noi serial: {args.port} @ {args.baud} baud")
        return s
    except serial.SerialException as e:
        print(f"[WARN] Khong mo duoc {args.port}: {e}")
        return None

# ── Main loop ─────────────────────────────────────────────────────
ser = None
print(f"[INFO] AI_Sender khoi dong | port={args.port} interval={args.interval}s")

try:
    while True:
        # Kết nối (hoặc kết nối lại) nếu cần
        if ser is None or not ser.is_open:
            ser = open_serial()
            if ser is None:
                print("[WARN] Thu lai sau 3s...")
                time.sleep(3)
                continue

        n, s, e, w = read_counts()
        frame = build_frame(n, s, e, w)

        try:
            ser.write(frame)
            print(f"\r[SEND] N={n:3d} S={s:3d} E={e:3d} W={w:3d} | {frame.hex()}", end="", flush=True)
        except serial.SerialException as ex:
            print(f"\n[ERROR] Mat ket noi serial: {ex} — se thu ket noi lai")
            try:
                ser.close()
            except Exception:
                pass
            ser = None  # trigger kết nối lại ở vòng lặp tiếp theo

        time.sleep(args.interval)

except KeyboardInterrupt:
    print("\n[INFO] AI_Sender dung.")
finally:
    if ser and ser.is_open:
        ser.close()

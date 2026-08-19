"""
AI_North.py — phát hiện xe hướng BẮC
Ghi số xe MỚI (delta, không đếm lại xe đang đứng yên) vào shared_counts.json
để AI_Sender.py đọc, cộng dồn qua UART, rồi reset về 0.
"""
import json, os, time, pathlib, sys, contextlib, torch, cv2, numpy as np
from ultralytics import YOLO
from boxmot.trackers.registry import create_tracker

# ── Video source ──────────────────────────────────────────────
VIDEO_SOURCE = r"C:\Users\Admin\Videos\video_project1.mp4"  # ← video hướng Bắc

# ── Config ────────────────────────────────────────────────────
TARGET_W, TARGET_H  = 1280, 720
ALLOWED_CLASSES     = {"car", "truck", "bus", "motorcycle"}
MODEL_FILE          = "yolo26n.pt"
DIRECTION           = "north"
ID_TIMEOUT_S        = 3.0   # xe roi khoi zone qua lau -> xoa ID, cho phep dem lai neu quay lai

# File JSON dùng chung với 3 script kia và AI_Sender.py
SHARED_FILE = pathlib.Path(__file__).parent / "shared_counts.json"
LOCK_FILE   = SHARED_FILE.with_suffix(".lock")
LOCK_STALE_S = 5.0

# ── Zone phát hiện (toàn bộ khung hình hướng Bắc) ─────────────
# Bạn có thể thay bằng polygon nhỏ hơn để chỉ đếm 1 làn.
ZONE = np.array([[0, 0], [TARGET_W, 0], [TARGET_W, TARGET_H], [0, TARGET_H]], dtype=np.int32)

@contextlib.contextmanager
def locked_shared_file(timeout: float = 2.0):
    """Khoa file de 4 script AI_*.py + AI_Sender.py khong ghi de len nhau."""
    deadline = time.time() + timeout
    fd = None
    while fd is None:
        try:
            fd = os.open(LOCK_FILE, os.O_CREAT | os.O_EXCL | os.O_RDWR)
        except OSError:
            # Windows co the tra PermissionError thay vi FileExistsError
            # khi 2 tien trinh cham lock file cung luc.
            try:
                if time.time() - os.path.getmtime(LOCK_FILE) > LOCK_STALE_S:
                    os.remove(LOCK_FILE)  # lock mo coi do tien trinh cu bi crash
                    continue
            except OSError:
                pass
            if time.time() > deadline:
                raise TimeoutError("Khong lay duoc lock shared_counts.json")
            time.sleep(0.005)
    try:
        data = {}
        if SHARED_FILE.exists():
            with open(SHARED_FILE, "r") as f:
                data = json.load(f)
        yield data
        tmp = SHARED_FILE.with_suffix(".tmp")
        with open(tmp, "w") as f:
            json.dump(data, f)
        tmp.replace(SHARED_FILE)
    finally:
        os.close(fd)
        try:
            os.remove(LOCK_FILE)
        except FileNotFoundError:
            pass

def add_new_vehicles(delta: int) -> None:
    """Cong don so xe MOI (delta) vao file JSON dung chung.
    AI_Sender.py se doc roi reset ve 0 sau khi gui qua UART, nen o day
    chi CONG THEM chu khong ghi de — tranh mat du lieu do rang buoc thoi gian."""
    try:
        with locked_shared_file() as data:
            entry = data.get(DIRECTION, {"delta": 0, "ts": 0})
            entry["delta"] = entry.get("delta", 0) + delta
            entry["ts"] = time.time()
            data[DIRECTION] = entry
    except Exception as e:
        print(f"[WARN] Loi ghi shared file: {e}")

def count_new_vehicles(tracks, polygon, now: float, seen_ids: dict) -> int:
    """Dem so track ID MOI xuat hien trong zone o frame nay.
    Xe da co ID trong seen_ids (kem ca dang dung yen o den do) khong bi dem lai."""
    new_count = 0
    for row in tracks:
        x1, y1, x2, y2, track_id = row[0], row[1], row[2], row[3], int(row[4])
        cx, cy = float((x1 + x2) / 2), float((y1 + y2) / 2)
        if cv2.pointPolygonTest(polygon, (cx, cy), False) >= 0:
            if track_id not in seen_ids:
                new_count += 1
            seen_ids[track_id] = now

    stale = [tid for tid, t in seen_ids.items() if now - t > ID_TIMEOUT_S]
    for tid in stale:
        del seen_ids[tid]

    return new_count

# ── Model, tracker và video ────────────────────────────────────
model       = YOLO(MODEL_FILE)
allowed_ids = {i for i, n in model.names.items() if n in ALLOWED_CLASSES}
tracker     = create_tracker("bytetrack")
seen_ids    = {}   # track_id -> lan cuoi thay trong zone (giu ID xe dang dung yen)

cap = cv2.VideoCapture(VIDEO_SOURCE)
if not cap.isOpened():
    print(f"[ERROR] Khong mo duoc video: {VIDEO_SOURCE}")
    sys.exit(1)

print(f"[INFO] AI_North bat dau | source={VIDEO_SOURCE}")

while True:
    ret, frame = cap.read()
    if not ret:
        break

    frame   = cv2.resize(frame, (TARGET_W, TARGET_H))
    results = model(frame)

    mask = torch.zeros_like(results[0].boxes.cls, dtype=torch.bool)
    for cid in allowed_ids:
        mask |= (results[0].boxes.cls == cid)
    filtered = results[0][mask]

    if len(filtered.boxes) > 0:
        dets = np.hstack([
            filtered.boxes.xyxy.cpu().numpy(),
            filtered.boxes.conf.cpu().numpy()[:, None],
            filtered.boxes.cls.cpu().numpy()[:, None],
        ]).astype(np.float32)
    else:
        dets = np.empty((0, 6), dtype=np.float32)

    tracks = tracker.update(dets, frame)
    new_vehicles = count_new_vehicles(tracks, ZONE, time.time(), seen_ids)

    add_new_vehicles(new_vehicles)

    # Hiển thị
    annotated = filtered.plot()
    cv2.polylines(annotated, [ZONE], True, (255, 0, 0), 2)
    cv2.putText(annotated, f"NORTH moi: {new_vehicles} | dang o zone: {len(seen_ids)}", (10, 40),
                cv2.FONT_HERSHEY_SIMPLEX, 1.0, (255, 0, 0), 2)
    cv2.imshow("AI_North", annotated)
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()
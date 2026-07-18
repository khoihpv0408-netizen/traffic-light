"""
AI_North.py — phát hiện xe hướng BẮC
Ghi số xe vào shared_counts.json để AI_Sender.py đọc và gửi ESP32.
"""
import json, time, pathlib, sys, torch, cv2, numpy as np
from ultralytics import YOLO

# ── Video source ──────────────────────────────────────────────
VIDEO_SOURCE = r"C:\Users\Admin\Videos\Video_test_2.mp4"  # ← video hướng Bắc

# ── Config ────────────────────────────────────────────────────
TARGET_W, TARGET_H  = 1280, 720
ALLOWED_CLASSES     = {"car", "truck", "bus", "motorcycle"}
MODEL_FILE          = "yolo26n.pt"
DIRECTION           = "north"

# File JSON dùng chung với 3 script kia và AI_Sender.py
SHARED_FILE = pathlib.Path(__file__).parent / "shared_counts.json"

# ── Zone phát hiện (toàn bộ khung hình hướng Bắc) ─────────────
# Bạn có thể thay bằng polygon nhỏ hơn để chỉ đếm 1 làn.
ZONE = np.array([[0, 0], [TARGET_W, 0], [TARGET_W, TARGET_H], [0, TARGET_H]], dtype=np.int32)

def update_shared(count: int) -> None:
    """Ghi count của hướng này vào file JSON dùng chung (atomic write)."""
    try:
        data = {}
        if SHARED_FILE.exists():
            with open(SHARED_FILE, "r") as f:
                data = json.load(f)
        data[DIRECTION] = {"count": count, "ts": time.time()}
        tmp = SHARED_FILE.with_suffix(".tmp")
        with open(tmp, "w") as f:
            json.dump(data, f)
        tmp.replace(SHARED_FILE)
    except Exception as e:
        print(f"[WARN] Loi ghi shared file: {e}")

def count_in_zone(boxes_xyxy, polygon) -> int:
    count = 0
    for box in boxes_xyxy:
        x1, y1, x2, y2 = box
        cx, cy = float((x1 + x2) / 2), float((y1 + y2) / 2)
        if cv2.pointPolygonTest(polygon, (cx, cy), False) >= 0:
            count += 1
    return count

# ── Model và video ────────────────────────────────────────────
model      = YOLO(MODEL_FILE)
allowed_ids = {i for i, n in model.names.items() if n in ALLOWED_CLASSES}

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

    boxes = filtered.boxes.xyxy.cpu().numpy() if len(filtered.boxes) > 0 else np.empty((0, 4))
    count = count_in_zone(boxes, ZONE)

    update_shared(count)

    # Hiển thị
    annotated = filtered.plot()
    cv2.polylines(annotated, [ZONE], True, (255, 0, 0), 2)
    cv2.putText(annotated, f"NORTH: {count}", (10, 40),
                cv2.FONT_HERSHEY_SIMPLEX, 1.2, (255, 0, 0), 2)
    cv2.imshow("AI_North", annotated)
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()

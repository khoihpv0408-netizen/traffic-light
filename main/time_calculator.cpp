#include "time_calculator.hpp"
#include "esp_log.h"

static const char *TAG = "TIME_CALC";

TimeCalculator::TimeCalculator() {
    reset();
    ESP_LOGI(TAG, "TimeCalculator init — default %ds/huong", DEFAULT_GREEN_TIME);
}

TimeCalculator::~TimeCalculator() {}

// ============================================================
// reset() — gọi ở 200s đầu tiên (default mode)
// ============================================================
void TimeCalculator::reset(void) {
    north_green_time = DEFAULT_GREEN_TIME;  // 45s
    south_green_time = DEFAULT_GREEN_TIME;
    east_green_time  = DEFAULT_GREEN_TIME;
    west_green_time  = DEFAULT_GREEN_TIME;
    // Tổng = 4 × 45 = 180s = TOTAL_GREEN_S ✓
}

// ============================================================
// recalculate() — gọi MỘT LẦN sau mỗi chu kỳ 200s
//
// Công thức:
//   raw[i] = (count[i] / total) × 180
//
// Ràng buộc:
//   MIN_GREEN_TIME (10s) ≤ t[i] ≤ MAX_GREEN_TIME (60s)
//   sum(t) = TOTAL_GREEN_S (180s)
//
// Redistribution:
//   - Nếu t[i] > 60: cắt về 60, phần dư chia đều cho 3 hướng còn lại
//   - Nếu t[i] < 10: nâng lên 10, phần thiếu lấy đều từ 3 hướng còn lại
//   Lặp tối đa 8 vòng cho tới khi ổn định.
// ============================================================
void TimeCalculator::recalculate(uint32_t north_count, uint32_t south_count,
                                  uint32_t east_count,  uint32_t west_count) {
    uint32_t total = north_count + south_count + east_count + west_count;

    if (total == 0) {
        reset();
        ESP_LOGD(TAG, "Khong co xe — dung mac dinh %ds", DEFAULT_GREEN_TIME);
        return;
    }

    // ── Bước 1: Tính tỉ lệ ban đầu ─────────────────────────────
    float t[4] = {
        (float)north_count / total * TOTAL_GREEN_S,
        (float)south_count / total * TOTAL_GREEN_S,
        (float)east_count  / total * TOTAL_GREEN_S,
        (float)west_count  / total * TOTAL_GREEN_S,
    };

    // ── Bước 2: Clamp và phân phối lại (tối đa 8 vòng) ─────────
    // Tổng t[] được bảo toàn qua mỗi bước phân phối.
    for (int iter = 0; iter < 8; iter++) {
        bool changed = false;

        // Xử lý các hướng vượt MAX
        for (int i = 0; i < 4; i++) {
            if (t[i] > MAX_GREEN_TIME) {
                float excess = (t[i] - MAX_GREEN_TIME) / 3.0f;
                t[i] = MAX_GREEN_TIME;
                for (int j = 0; j < 4; j++) if (j != i) t[j] += excess;
                changed = true;
            }
        }

        // Xử lý các hướng dưới MIN
        for (int i = 0; i < 4; i++) {
            if (t[i] < MIN_GREEN_TIME) {
                float deficit = (MIN_GREEN_TIME - t[i]) / 3.0f;
                t[i] = MIN_GREEN_TIME;
                for (int j = 0; j < 4; j++) if (j != i) t[j] -= deficit;
                changed = true;
            }
        }

        if (!changed) break;
    }

    // ── Bước 3: Làm tròn và đảm bảo tổng đúng 180s ─────────────
    // Làm tròn xuống rồi cộng phần dư vào hướng lớn nhất
    uint8_t rounded[4];
    int sum = 0;
    for (int i = 0; i < 4; i++) {
        rounded[i] = (uint8_t)t[i];
        sum += rounded[i];
    }
    int remainder = TOTAL_GREEN_S - sum;  // ≤ 4 do làm tròn xuống
    // Cộng phần dư vào hướng có giá trị float lớn nhất (ít sai số nhất)
    for (int r = 0; r < remainder; r++) {
        int best = 0;
        float best_frac = t[0] - (int)t[0];
        for (int i = 1; i < 4; i++) {
            float frac = t[i] - (int)t[i];
            if (frac > best_frac) { best_frac = frac; best = i; }
        }
        rounded[best]++;
        t[best] = (float)rounded[best];  // prevent picking same index again
    }

    north_green_time = rounded[0];
    south_green_time = rounded[1];
    east_green_time  = rounded[2];
    west_green_time  = rounded[3];

    ESP_LOGI(TAG, "Recalc (tong xe=%lu): N=%ds S=%ds E=%ds W=%ds | tong xanh=%ds",
             (unsigned long)total,
             north_green_time, south_green_time,
             east_green_time,  west_green_time,
             north_green_time + south_green_time + east_green_time + west_green_time);
}

uint8_t TimeCalculator::getNorthGreenTime(void) const { return north_green_time; }
uint8_t TimeCalculator::getSouthGreenTime(void) const { return south_green_time; }
uint8_t TimeCalculator::getEastGreenTime(void)  const { return east_green_time;  }
uint8_t TimeCalculator::getWestGreenTime(void)  const { return west_green_time;  }

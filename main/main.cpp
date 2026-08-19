#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "gpio_controller.hpp"
#include "time_calculator.hpp"
#include "fsm_controller.hpp"
#include "ai_receiver.hpp"
#include "time_manager.hpp"
#include "wifi_manager.hpp"

static GPIOController *g_gpio        = nullptr;
static TimeCalculator *g_time_calc   = nullptr;
static FSMController  *g_fsm         = nullptr;
static AIReceiver     *g_ai_receiver = nullptr;

static const char *TAG = "MAIN";

static void setAllYellowLights(void) {
    g_gpio->setLight(DIR_NORTH, LIGHT_YELLOW);
    g_gpio->setLight(DIR_SOUTH, LIGHT_YELLOW);
    g_gpio->setLight(DIR_EAST,  LIGHT_YELLOW);
    g_gpio->setLight(DIR_WEST,  LIGHT_YELLOW);
}

// ============================================================
// Traffic Control Task
// ============================================================
static void traffic_control_task(void *arg) {
    ESP_LOGI(TAG, "Traffic control task started");

    const uint32_t TICK_MS = 100;
    TickType_t last_wake   = xTaskGetTickCount();

    static bool night_mode_active = false;

    // ── Tích lũy số xe trong suốt chu kỳ 200s ─────────────────
    // Mỗi lần nhận dữ liệu UART cộng dồn vào đây.
    // Khi FSM hoàn thành 1 chu kỳ, gọi recalculate() rồi reset.
    static uint32_t acc_north = 0, acc_south = 0, acc_east = 0, acc_west = 0;

    while (1) {
        // ── Night mode ────────────────────────────────────────────
        if (time_manager_is_night()) {
            if (!night_mode_active) {
                ESP_LOGI(TAG, "Night mode: all yellow, FSM paused");
                setAllYellowLights();
                night_mode_active = true;
            }
        } else {
            if (night_mode_active) {
                ESP_LOGI(TAG, "Night mode exit: resuming at North Green");
                // Chuyển về NORTH_GREEN (không có ALL_RED nữa —
                // đèn vàng vừa tắt đủ để xe thoát giao lộ)
                g_fsm->setState(FSM_NORTH_GREEN);
                // Reset tích lũy để bắt đầu chu kỳ mới sạch
                acc_north = acc_south = acc_east = acc_west = 0;
                night_mode_active = false;
            }

            // ── 1. Nhận dữ liệu UART và tích lũy ─────────────────
            VehicleCount vd;
            if (g_ai_receiver->receive(vd)) {
                acc_north += vd.north;
                acc_south += vd.south;
                acc_east  += vd.east;
                acc_west  += vd.west;
                ESP_LOGD(TAG, "Received N=%u S=%u E=%u W=%u | acc N=%lu S=%lu E=%lu W=%lu",
                         vd.north, vd.south, vd.east, vd.west,
                         (unsigned long)acc_north, (unsigned long)acc_south,
                         (unsigned long)acc_east,  (unsigned long)acc_west);
            }

            // ── 2. Cập nhật FSM ────────────────────────────────────
            // update() trả true khi FSM vừa vào WEST_YELLOW — còn 5s
            // trước khi chu kỳ mới (NORTH_GREEN) bắt đầu, đủ để tính lại
            // và có sẵn giá trị mới cho CẢ 4 hướng ngay từ đầu chu kỳ sau
            // (tránh hướng Bắc bị chốt thời lượng bằng giá trị cũ).
            bool ready_to_recalc = g_fsm->update(TICK_MS);

            if (ready_to_recalc) {
                // Khi video hết, AI gửi toàn 0 → recalculate() tự gọi reset() → 45s mặc định.
                g_time_calc->recalculate(acc_north, acc_south, acc_east, acc_west);
                ESP_LOGI(TAG, "Tinh truoc chu ky moi (con 5s vang Tay): N=%ds S=%ds E=%ds W=%ds",
                         g_time_calc->getNorthGreenTime(),
                         g_time_calc->getSouthGreenTime(),
                         g_time_calc->getEastGreenTime(),
                         g_time_calc->getWestGreenTime());
                acc_north = acc_south = acc_east = acc_west = 0;
            }

            // ── 3. Log định kỳ (mỗi 1s) ───────────────────────────
            static uint32_t log_tick = 0;
            if (++log_tick >= 10) {
                log_tick = 0;
                ESP_LOGD(TAG, "State: %s", g_fsm->getStateName(g_fsm->getState()));
            }
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(TICK_MS));
    }

    vTaskDelete(NULL);
}

// ============================================================
// App Main
// ============================================================
extern "C" void app_main(void) {
    ESP_LOGI(TAG, "=== Traffic Light Control System ===");

    g_gpio        = new GPIOController();
    g_time_calc   = new TimeCalculator();
    g_fsm         = new FSMController(*g_gpio, *g_time_calc);
    g_ai_receiver = new AIReceiver();

    wifi_manager_connect();  // kết nối WiFi trước khi dùng NTP
    time_manager_init();
    if (!time_manager_wait_for_sync(10000)) {
        ESP_LOGW(TAG, "NTP sync that bai — night mode co the khong chinh xac");
    }

    g_gpio->init();
    g_time_calc->reset();   // 200s đầu: default 45s/hướng
    g_fsm->init();
    g_ai_receiver->init();

    xTaskCreate(
        traffic_control_task,
        "traffic_ctrl",
        4096,   // words — đủ cho ESP_LOG + local buffers
        NULL,
        1,
        NULL
    );

    while (1) vTaskDelay(pdMS_TO_TICKS(10000));
}

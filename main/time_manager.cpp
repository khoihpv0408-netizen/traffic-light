#include "time_manager.hpp"
#include "esp_log.h"
#include "esp_sntp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdlib.h>

static const char *TAG = "TIME_MGR";
// Mutable buffer — older IDF SNTP APIs declare the parameter as char*, not const char*.
static char NTP_SERVER[] = "pool.ntp.org";
static const char *TIMEZONE = "UTC-7"; // Vietnam timezone (UTC+7)

bool time_manager_init(void) {
    setenv("TZ", TIMEZONE, 1);
    tzset();
    ESP_LOGI(TAG, "Timezone set to %s", TIMEZONE);

    // Guard against calling init twice (e.g., after a soft-reset without full power cycle).
    if (esp_sntp_enabled()) {
        ESP_LOGW(TAG, "SNTP already running — skipping re-init");
        return true;
    }

    esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, NTP_SERVER);
    esp_sntp_init();
    ESP_LOGI(TAG, "SNTP initialized with server %s", NTP_SERVER);
    return true;
}

bool time_manager_wait_for_sync(uint32_t timeout_ms) {
    const uint32_t start_ticks = xTaskGetTickCount();
    time_t now = 0;
    struct tm timeinfo = {};

    while (true) {
        time(&now);
        localtime_r(&now, &timeinfo);
        if (timeinfo.tm_year >= (2016 - 1900)) {
            ESP_LOGI(TAG, "System time synchronized: %04d-%02d-%02d %02d:%02d:%02d",
                     timeinfo.tm_year + 1900,
                     timeinfo.tm_mon + 1,
                     timeinfo.tm_mday,
                     timeinfo.tm_hour,
                     timeinfo.tm_min,
                     timeinfo.tm_sec);
            return true;
        }

        if ((xTaskGetTickCount() - start_ticks) * portTICK_PERIOD_MS >= timeout_ms) {
            ESP_LOGW(TAG, "Time sync timeout after %u ms", timeout_ms);
            return false;
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

bool time_manager_is_night(void) {
    time_t raw_time = time(NULL);
    if (raw_time == (time_t)-1) {
        return false;
    }

    struct tm time_info;
    localtime_r(&raw_time, &time_info);

    // NTP chưa sync → tm_year vẫn là 1970; đừng kích hoạt night mode
    if (time_info.tm_year < (2020 - 1900)) {
        return false;
    }

    int hour = time_info.tm_hour;
    return (hour >= 23 || hour < 5);
}

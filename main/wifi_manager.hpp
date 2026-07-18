#ifndef WIFI_MANAGER_HPP
#define WIFI_MANAGER_HPP

// ── Điền thông tin WiFi của bạn vào đây ──────────────────────
#define WIFI_SSID     "toi la ai"
#define WIFI_PASSWORD "toilakhoi"
// ─────────────────────────────────────────────────────────────

// Kết nối WiFi và block cho đến khi có IP (hoặc thất bại sau 10s).
// Gọi trước time_manager_init().
void wifi_manager_connect(void);

#endif // WIFI_MANAGER_HPP

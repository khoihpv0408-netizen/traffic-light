#ifndef WIFI_MANAGER_HPP
#define WIFI_MANAGER_HPP

// WIFI_SSID / WIFI_PASSWORD định nghĩa trong wifi_credentials.h (không commit —
// xem wifi_credentials.h.example để tạo file của bạn).
#include "wifi_credentials.h"

// Kết nối WiFi và block cho đến khi có IP (hoặc thất bại sau 10s).
// Gọi trước time_manager_init().
void wifi_manager_connect(void);

#endif // WIFI_MANAGER_HPP

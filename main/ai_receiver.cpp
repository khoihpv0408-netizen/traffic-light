#include "ai_receiver.hpp"
#include "esp_log.h"

static const char *TAG = "AI_RECV";

// ========================================
// Constructor
// ========================================
AIReceiver::AIReceiver() {
    last_vehicle_count = {0, 0, 0, 0};
}

// ========================================
// Destructor
// ========================================
AIReceiver::~AIReceiver() {
    deinit();
}

// ========================================
// Initialize UART
// ========================================
void AIReceiver::init(void) {
    uart_config_t uart_cfg = {};           // ← zero-init tất cả
    uart_cfg.baud_rate           = AI_UART_BAUD_RATE;
    uart_cfg.data_bits           = UART_DATA_8_BITS;
    uart_cfg.parity              = UART_PARITY_DISABLE;
    uart_cfg.stop_bits           = UART_STOP_BITS_1;
    uart_cfg.flow_ctrl           = UART_HW_FLOWCTRL_DISABLE;
    uart_cfg.rx_flow_ctrl_thresh = 0;
    uart_cfg.source_clk          = UART_SCLK_DEFAULT;
    // không cần .flags nữa, đã = 0 hết rồi

    ESP_ERROR_CHECK(uart_driver_install(AI_UART_NUM, AI_UART_BUF_SIZE, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(AI_UART_NUM, &uart_cfg));
    ESP_ERROR_CHECK(uart_set_pin(AI_UART_NUM, AI_UART_TX_PIN, AI_UART_RX_PIN,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_LOGI(TAG, "UART initialized: Baud=%u", AI_UART_BAUD_RATE);
}

// ========================================
// Calculate simple CRC (XOR checksum)
// ========================================
uint8_t AIReceiver::calculateCRC(const uint8_t *data, int length) {
    uint8_t crc = 0;
    for (int i = 0; i < length; i++) {
        crc ^= data[i];
    }
    return crc;
}

// ========================================
// Validate message CRC
// ========================================
bool AIReceiver::validateMessage(const uint8_t *buffer, int length) {
    if (length != AI_MSG_LENGTH) {
        ESP_LOGW(TAG, "Invalid message length: %d", length);
        return false;
    }

    if (buffer[0] != AI_MSG_HEADER) {
        ESP_LOGW(TAG, "Invalid header: 0x%02X", buffer[0]);
        return false;
    }

    // CRC covers data bytes only — buffer[1..4] (north, south, east, west).
    // The header (buffer[0]) is excluded so a header bit-flip is still detectable.
    uint8_t calculated_crc = calculateCRC(&buffer[1], AI_MSG_LENGTH - 2);
    uint8_t received_crc = buffer[AI_MSG_LENGTH - 1];

    if (calculated_crc != received_crc) {
        ESP_LOGW(TAG, "CRC mismatch: calc=0x%02X, recv=0x%02X", calculated_crc, received_crc);
        return false;
    }

    return true;
}

// ========================================
// Parse message and extract vehicle counts
// ========================================
bool AIReceiver::parseMessage(const uint8_t *buffer, VehicleCount &vehicle_data) {
    if (!validateMessage(buffer, AI_MSG_LENGTH)) {
        return false;
    }

    vehicle_data.north = buffer[1];
    vehicle_data.south = buffer[2];
    vehicle_data.east = buffer[3];
    vehicle_data.west = buffer[4];

    ESP_LOGI(TAG, "Received: N=%u, S=%u, E=%u, W=%u", 
             vehicle_data.north, vehicle_data.south, 
             vehicle_data.east, vehicle_data.west);

    return true;
}

// ========================================
// Receive and check for new vehicle data
// ========================================
bool AIReceiver::receive(VehicleCount &vehicle_data) {
    // Drain the full UART ring buffer each call so queued messages don't pile up.
    // Using AI_UART_BUF_SIZE (256) instead of the 6-byte message length prevents
    // the previous off-by-one and ensures we catch up after bursts.
    uint8_t buffer[AI_UART_BUF_SIZE];
    int available = uart_read_bytes(AI_UART_NUM, buffer, sizeof(buffer),
                                    pdMS_TO_TICKS(10));

    if (available < AI_MSG_LENGTH) {
        return false;
    }

    // Scan byte-by-byte for the header — provides automatic stream resync
    // if a corrupted byte desynchronised the frame boundary.
    for (int i = 0; i + AI_MSG_LENGTH <= available; i++) {
        if (buffer[i] == AI_MSG_HEADER) {
            if (parseMessage(&buffer[i], vehicle_data)) {
                last_vehicle_count = vehicle_data;
                return true;
            }
        }
    }

    return false;
}

// ========================================
// Get last received vehicle count
// ========================================
const VehicleCount& AIReceiver::getLastVehicleCount(void) const {
    return last_vehicle_count;
}

// ========================================
// Deinit UART
// ========================================
void AIReceiver::deinit(void) {
    uart_driver_delete(AI_UART_NUM);
    ESP_LOGI(TAG, "UART deinitialized");
}

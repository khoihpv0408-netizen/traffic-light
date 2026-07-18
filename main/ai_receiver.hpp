#ifndef AI_RECEIVER_HPP
#define AI_RECEIVER_HPP

#include "driver/uart.h"
#include "driver/gpio.h" 
#include <cstdint>

// ========================================
// UART Configuration
// ========================================
#define AI_UART_NUM          UART_NUM_1
#define AI_UART_TX_PIN       UART_PIN_NO_CHANGE   // ESP32 chỉ nhận, không gửi → TX bỏ trống
#define AI_UART_RX_PIN       GPIO_NUM_21
#define AI_UART_BAUD_RATE    115200
#define AI_UART_BUF_SIZE     256

// ========================================
// Message protocol structure
// Message format: [HEADER] [N_count] [S_count] [E_count] [W_count] [CRC]
// HEADER = 0xAA (1 byte)
// Each count = 1 byte (0-255 vehicles)
// CRC = 1 byte (simple checksum)
// ========================================
#define AI_MSG_HEADER        0xAA
#define AI_MSG_LENGTH        6  // 1(header) + 4(counts) + 1(crc)

// ========================================
// Vehicle data structure
// ========================================
typedef struct {
    uint8_t north;   // Number of vehicles at North
    uint8_t south;   // Number of vehicles at South
    uint8_t east;    // Number of vehicles at East
    uint8_t west;    // Number of vehicles at West
} VehicleCount;

// ========================================
// AI Receiver Class
// Nhận dữ liệu xe từ UART
// ========================================
class AIReceiver {
public:
    // Constructor & Destructor
    AIReceiver();
    ~AIReceiver();

    // Initialize UART and receiver
    void init(void);

    // Check if new data available and read it
    // Returns true if valid message received
    bool receive(VehicleCount &vehicle_data);

    // Get last received vehicle count
    const VehicleCount& getLastVehicleCount(void) const;

    // Deinit UART
    void deinit(void);

private:
    VehicleCount last_vehicle_count;

    // Helper functions
    bool validateMessage(const uint8_t *buffer, int length);
    uint8_t calculateCRC(const uint8_t *data, int length);
    bool parseMessage(const uint8_t *buffer, VehicleCount &vehicle_data);
};

#endif // AI_RECEIVER_HPP

#ifndef GPIO_CONTROLLER_HPP
#define GPIO_CONTROLLER_HPP

#include "driver/gpio.h"
#include <cstdint>

// ========================================
// GPIO Pin definitions (4 directions × 3 colors)
// 4 hướng: Bắc (N), Nam (S), Đông (E), Tây (W)
// ========================================
#define NORTH_RED    GPIO_NUM_0
#define NORTH_YELLOW GPIO_NUM_1
#define NORTH_GREEN  GPIO_NUM_2

#define SOUTH_RED    GPIO_NUM_3
#define SOUTH_YELLOW GPIO_NUM_4
#define SOUTH_GREEN  GPIO_NUM_5

#define EAST_RED     GPIO_NUM_6
#define EAST_YELLOW  GPIO_NUM_7
#define EAST_GREEN   GPIO_NUM_8

#define WEST_RED     GPIO_NUM_9
#define WEST_YELLOW  GPIO_NUM_10
#define WEST_GREEN   GPIO_NUM_20

// ========================================
// Light color enum
// ========================================
typedef enum {
    LIGHT_RED = 0,
    LIGHT_YELLOW = 1,
    LIGHT_GREEN = 2
} LightColor;

// ========================================
// Direction enum (4 hướng)
// ========================================
typedef enum {
    DIR_NORTH = 0,
    DIR_SOUTH = 1,
    DIR_EAST = 2,
    DIR_WEST = 3,
    DIR_COUNT = 4
} Direction;

// ========================================
// GPIO Controller Class
// ========================================
class GPIOController {
public:
    // Constructor & Destructor
    GPIOController();
    ~GPIOController();

    // Initialize all 12 GPIO pins
    void init(void);

    // Set light color for a specific direction
    void setLight(Direction dir, LightColor color);

    // Turn off light for a specific direction
    void offLight(Direction dir);

    // Turn off all lights
    void allLightsOff(void);

    // Get current light state for a direction
    LightColor getLight(Direction dir) const;

private:
    // Store current light state for each direction
    LightColor light_state[DIR_COUNT];

    // Get GPIO pin number based on direction and color
    gpio_num_t getGPIOPin(Direction dir, LightColor color) const;

    // Helper to set GPIO level
    void setGPIOLevel(gpio_num_t pin, uint32_t level);
};

#endif // GPIO_CONTROLLER_HPP

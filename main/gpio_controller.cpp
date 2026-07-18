#include "gpio_controller.hpp"
#include "esp_log.h"

static const char *TAG = "GPIO_CTRL";

// Mapping: Direction + Color -> GPIO Pin
static const gpio_num_t pin_map[DIR_COUNT][3] = {
    // DIR_NORTH: RED, YELLOW, GREEN
    {NORTH_RED, NORTH_YELLOW, NORTH_GREEN},
    // DIR_SOUTH: RED, YELLOW, GREEN
    {SOUTH_RED, SOUTH_YELLOW, SOUTH_GREEN},
    // DIR_EAST: RED, YELLOW, GREEN
    {EAST_RED, EAST_YELLOW, EAST_GREEN},
    // DIR_WEST: RED, YELLOW, GREEN
    {WEST_RED, WEST_YELLOW, WEST_GREEN}
};

// ========================================
// Constructor
// ========================================
GPIOController::GPIOController() {
    for (int i = 0; i < DIR_COUNT; i++) {
        light_state[i] = LIGHT_RED;
    }
}

// ========================================
// Destructor
// ========================================
GPIOController::~GPIOController() {
    allLightsOff();
}

// ========================================
// Initialize all GPIO pins
// ========================================
void GPIOController::init(void) {
    // Tính pin_mask trước
    uint64_t pin_mask = 0;
    for (int dir = 0; dir < DIR_COUNT; dir++) {
        for (int color = 0; color < 3; color++) {
            pin_mask |= (1ULL << pin_map[dir][color]);
        }
    }

    gpio_config_t io_conf = {
        .pin_bit_mask = pin_mask,
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };

    ESP_ERROR_CHECK(gpio_config(&io_conf));
    allLightsOff();
    ESP_LOGI(TAG, "GPIO Controller initialized");
}

// ========================================
// Get GPIO pin based on direction and color
// ========================================
gpio_num_t GPIOController::getGPIOPin(Direction dir, LightColor color) const {
    if (dir >= DIR_COUNT || color >= 3) {
        return GPIO_NUM_NC;
    }
    return pin_map[dir][color];
}

// ========================================
// Set GPIO level
// ========================================
void GPIOController::setGPIOLevel(gpio_num_t pin, uint32_t level) {
    if (pin != GPIO_NUM_NC) {
        gpio_set_level(pin, level);
    }
}

// ========================================
// Set light color for a direction
// ========================================
void GPIOController::setLight(Direction dir, LightColor color) {
    if (dir >= DIR_COUNT) return;

    // Turn off all colors for this direction first
    offLight(dir);

    // Turn on the desired color
    gpio_num_t pin = getGPIOPin(dir, color);
    setGPIOLevel(pin, 1);

    light_state[dir] = color;
    ESP_LOGD(TAG, "Dir %d -> Color %d", dir, color);
}

// ========================================
// Turn off light for a direction
// ========================================
void GPIOController::offLight(Direction dir) {
    if (dir >= DIR_COUNT) return;

    for (int color = 0; color < 3; color++) {
        gpio_num_t pin = getGPIOPin(dir, static_cast<LightColor>(color));
        setGPIOLevel(pin, 0);
    }
}

// ========================================
// Turn off all lights
// ========================================
void GPIOController::allLightsOff(void) {
    for (int dir = 0; dir < DIR_COUNT; dir++) {
        offLight((Direction)dir);
    }
}

// ========================================
// Get current light state
// ========================================
LightColor GPIOController::getLight(Direction dir) const {
    if (dir >= DIR_COUNT) return LIGHT_RED;
    return light_state[dir];
}

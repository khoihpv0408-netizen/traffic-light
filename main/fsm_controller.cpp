#include "fsm_controller.hpp"
#include "esp_log.h"

static const char *TAG = "FSM_CTRL";

FSMController::FSMController(GPIOController &gpio_ctrl, TimeCalculator &time_calc)
    : gpio(gpio_ctrl), time_calc(time_calc),
      current_state(FSM_NORTH_GREEN), state_enter_time(0), state_duration(0) {}

FSMController::~FSMController() {}

// ============================================================
// init — khởi tạo, dùng thời gian default 45s
// ============================================================
void FSMController::init(void) {
    current_state    = FSM_NORTH_GREEN;
    state_enter_time = 0;
    state_duration   = getStateDuration(current_state);
    applyStateConfig();
    ESP_LOGI(TAG, "FSM init: %s (%ums)", getStateName(current_state), state_duration);
}

// ============================================================
// Tên trạng thái
// ============================================================
const char* FSMController::getStateName(FSMState state) const {
    switch (state) {
        case FSM_NORTH_GREEN:  return "NORTH_GREEN";
        case FSM_NORTH_YELLOW: return "NORTH_YELLOW";
        case FSM_SOUTH_GREEN:  return "SOUTH_GREEN";
        case FSM_SOUTH_YELLOW: return "SOUTH_YELLOW";
        case FSM_EAST_GREEN:   return "EAST_GREEN";
        case FSM_EAST_YELLOW:  return "EAST_YELLOW";
        case FSM_WEST_GREEN:   return "WEST_GREEN";
        case FSM_WEST_YELLOW:  return "WEST_YELLOW";
        default:               return "UNKNOWN";
    }
}

// ============================================================
// Thời gian mỗi trạng thái — snapshot tại thời điểm vào pha
// ============================================================
uint32_t FSMController::getStateDuration(FSMState state) const {
    switch (state) {
        case FSM_NORTH_GREEN:  return time_calc.getNorthGreenTime() * 1000U;
        case FSM_SOUTH_GREEN:  return time_calc.getSouthGreenTime() * 1000U;
        case FSM_EAST_GREEN:   return time_calc.getEastGreenTime()  * 1000U;
        case FSM_WEST_GREEN:   return time_calc.getWestGreenTime()  * 1000U;
        case FSM_NORTH_YELLOW:
        case FSM_SOUTH_YELLOW:
        case FSM_EAST_YELLOW:
        case FSM_WEST_YELLOW:  return time_calc.getYellowTime() * 1000U;
        default:               return 1000U;
    }
}

// ============================================================
// GPIO — chỉ đúng 1 hướng xanh/vàng, còn lại đỏ
// ============================================================
void FSMController::applyStateConfig(void) {
    gpio.setLight(DIR_NORTH, LIGHT_RED);
    gpio.setLight(DIR_SOUTH, LIGHT_RED);
    gpio.setLight(DIR_EAST,  LIGHT_RED);
    gpio.setLight(DIR_WEST,  LIGHT_RED);

    switch (current_state) {
        case FSM_NORTH_GREEN:  gpio.setLight(DIR_NORTH, LIGHT_GREEN);  break;
        case FSM_NORTH_YELLOW: gpio.setLight(DIR_NORTH, LIGHT_YELLOW); break;
        case FSM_SOUTH_GREEN:  gpio.setLight(DIR_SOUTH, LIGHT_GREEN);  break;
        case FSM_SOUTH_YELLOW: gpio.setLight(DIR_SOUTH, LIGHT_YELLOW); break;
        case FSM_EAST_GREEN:   gpio.setLight(DIR_EAST,  LIGHT_GREEN);  break;
        case FSM_EAST_YELLOW:  gpio.setLight(DIR_EAST,  LIGHT_YELLOW); break;
        case FSM_WEST_GREEN:   gpio.setLight(DIR_WEST,  LIGHT_GREEN);  break;
        case FSM_WEST_YELLOW:  gpio.setLight(DIR_WEST,  LIGHT_YELLOW); break;
        default: break;
    }
}

// ============================================================
// Chu kỳ chuyển trạng thái (200s tổng):
//   N_GREEN → N_YELLOW → S_GREEN → S_YELLOW →
//   E_GREEN → E_YELLOW → W_GREEN → W_YELLOW → (quay lại N_GREEN)
//
// Trả về true nếu vừa bắt đầu chu kỳ MỚI (N_GREEN),
// dùng để main.cpp gọi recalculate().
// ============================================================
bool FSMController::handleStateTransition(void) {
    FSMState next;
    switch (current_state) {
        case FSM_NORTH_GREEN:  next = FSM_NORTH_YELLOW; break;
        case FSM_NORTH_YELLOW: next = FSM_SOUTH_GREEN;  break;
        case FSM_SOUTH_GREEN:  next = FSM_SOUTH_YELLOW; break;
        case FSM_SOUTH_YELLOW: next = FSM_EAST_GREEN;   break;
        case FSM_EAST_GREEN:   next = FSM_EAST_YELLOW;  break;
        case FSM_EAST_YELLOW:  next = FSM_WEST_GREEN;   break;
        case FSM_WEST_GREEN:   next = FSM_WEST_YELLOW;  break;
        case FSM_WEST_YELLOW:  next = FSM_NORTH_GREEN;  break;  // ← chu kỳ mới
        default:               next = FSM_NORTH_GREEN;  break;
    }

    current_state    = next;
    state_enter_time = 0;
    state_duration   = getStateDuration(current_state);
    applyStateConfig();
    ESP_LOGI(TAG, "→ %s (%ums)", getStateName(current_state), state_duration);

    return (current_state == FSM_NORTH_GREEN);  // true = chu kỳ mới bắt đầu
}

// ============================================================
// update() — gọi mỗi TICK_INTERVAL_MS
// Trả về true nếu chu kỳ 200s vừa hoàn thành (để recalculate)
// ============================================================
bool FSMController::update(uint32_t elapsed_ms) {
    state_enter_time += elapsed_ms;
    if (state_enter_time >= state_duration) {
        return handleStateTransition();
    }
    return false;
}

FSMState FSMController::getState(void) const { return current_state; }

void FSMController::setState(FSMState new_state) {
    if (new_state != current_state) {
        current_state    = new_state;
        state_enter_time = 0;
        state_duration   = getStateDuration(current_state);
        applyStateConfig();
        ESP_LOGI(TAG, "Forced → %s (%ums)", getStateName(current_state), state_duration);
    }
}

void FSMController::reset(void) { init(); }

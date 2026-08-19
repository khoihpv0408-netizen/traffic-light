#ifndef FSM_CONTROLLER_HPP
#define FSM_CONTROLLER_HPP

#include "gpio_controller.hpp"
#include "time_calculator.hpp"
#include <cstdint>

// ========================================
// FSM States - 4 pha độc lập
// ========================================
typedef enum {
    FSM_NORTH_GREEN,    // Bắc xanh
    FSM_NORTH_YELLOW,   // Bắc vàng (5s)
    FSM_EAST_GREEN,     // Đông xanh
    FSM_EAST_YELLOW,    // Đông vàng (5s)
    FSM_SOUTH_GREEN,    // Nam xanh
    FSM_SOUTH_YELLOW,   // Nam vàng (5s)
    FSM_WEST_GREEN,     // Tây xanh
    FSM_WEST_YELLOW,    // Tây vàng (5s)
    // Chu kỳ: N_GREEN→N_YELLOW→E_GREEN→E_YELLOW→S_GREEN→S_YELLOW→W_GREEN→W_YELLOW→(lặp)
    // Tổng = T_N + 5 + T_E + 5 + T_S + 5 + T_W + 5 = 180 + 20 = 200s
} FSMState;

// ========================================
// FSM Controller Class
// Quản lý finite state machine 4 pha
// ========================================
class FSMController {
public:
    // Constructor & Destructor
    FSMController(GPIOController &gpio_ctrl, TimeCalculator &time_calc);
    ~FSMController();

    // Initialize FSM (enter first state: PHASE1_GREEN)
    void init(void);

    // Execute FSM - must be called periodically
    // Returns true right when FSM enters W_YELLOW (5s before the new
    // cycle starts) — enough lead time to recalculate() before N_GREEN
    bool update(uint32_t elapsed_ms);

    // Get current FSM state
    FSMState getState(void) const;

    // Get state name for debugging
    const char* getStateName(FSMState state) const;

    // Force transition to a specific state
    void setState(FSMState new_state);

    // Reset FSM to initial state
    void reset(void);

private:
    GPIOController &gpio;
    TimeCalculator &time_calc;
    
    FSMState current_state;
    uint32_t state_enter_time;      // Timestamp when entered current state (ms)
    uint32_t state_duration;        // Duration to stay in current state (ms)

    // Apply light configuration for current state
    void applyStateConfig(void);

    // Chuyển trạng thái, trả true nếu chu kỳ 200s mới bắt đầu
    bool handleStateTransition(void);

    // Get duration for current state
    uint32_t getStateDuration(FSMState state) const;
};

#endif // FSM_CONTROLLER_HPP

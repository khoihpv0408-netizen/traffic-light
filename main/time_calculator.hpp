#ifndef TIME_CALCULATOR_HPP
#define TIME_CALCULATOR_HPP

#include <cstdint>

// ============================================================
// Thông số chu kỳ — tổng chu kỳ LUÔN LUÔN = 200 giây
// ============================================================
#define CYCLE_TOTAL_S       200   // tổng một chu kỳ (giây)
#define NUM_DIRECTIONS      4     // số hướng
#define YELLOW_TIME         5     // giây đèn vàng mỗi hướng
// Thời gian xanh khả dụng = 200 - 4*5 = 180 giây
#define TOTAL_GREEN_S       (CYCLE_TOTAL_S - NUM_DIRECTIONS * YELLOW_TIME)  // 180

#define DEFAULT_GREEN_TIME  45    // giây — chế độ mặc định (200s đầu tiên)
#define MIN_GREEN_TIME      10    // giây — tối thiểu mỗi hướng
#define MAX_GREEN_TIME      90    // giây — tối đa mỗi hướng

// ============================================================
// Time Calculator
// Tính thời gian xanh cho 4 hướng riêng biệt.
// Tổng 4 thời gian xanh = TOTAL_GREEN_S = 180 giây.
// ============================================================
class TimeCalculator {
public:
    TimeCalculator();
    ~TimeCalculator();

    // Tính lại thời gian dựa trên số xe tích lũy trong chu kỳ vừa rồi.
    // Nhận uint32_t để tránh overflow khi tích lũy nhiều frame.
    void recalculate(uint32_t north_count, uint32_t south_count,
                     uint32_t east_count,  uint32_t west_count);

    // Getter thời gian xanh từng hướng (giây)
    uint8_t getNorthGreenTime(void) const;
    uint8_t getSouthGreenTime(void) const;
    uint8_t getEastGreenTime(void)  const;
    uint8_t getWestGreenTime(void)  const;

    // Hằng số
    uint8_t getYellowTime(void) const { return YELLOW_TIME; }

    // Reset về mặc định (dùng ở 200s đầu tiên)
    void reset(void);

private:
    uint8_t north_green_time;
    uint8_t south_green_time;
    uint8_t east_green_time;
    uint8_t west_green_time;
};

#endif // TIME_CALCULATOR_HPP

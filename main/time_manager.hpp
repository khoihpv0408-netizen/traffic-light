#ifndef TIME_MANAGER_HPP
#define TIME_MANAGER_HPP

#include <cstdint>
#include <ctime>

// Initialize time manager and start SNTP synchronization.
// Returns true if initialization succeeded.
bool time_manager_init(void);

// Wait for system time synchronization to complete.
// Returns true if time is synced before the timeout.
bool time_manager_wait_for_sync(uint32_t timeout_ms = 10000);

// Return true if current local hour is between 23:00 and 04:59.
// Requires the system time to be valid and local time zone configured.
bool time_manager_is_night(void);

#endif // TIME_MANAGER_HPP

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <chrono>
#include <optional>

namespace MM3D {
// Android PowerManager thermal status (0 none, 3 severe).
inline std::atomic<int> thermal_status{0};
class GpuHeadroom {
public:
    bool Allowed() const { return allowed && !thermal_blocked; }
    bool ObserveThermal(int status) {
        const bool before = Allowed();
        if (status >= 3) thermal_blocked = true;
        else if (status <= 1) thermal_blocked = false;
        return before != Allowed();
    }
    void Reset() { *this = {}; }
    // Completed GPU times arrive in batches; average over a second rather than
    // treating one collection as the cost of a single frame.
    bool Observe(std::optional<std::chrono::nanoseconds> busy) {
        if (!busy) return false;
        total += *busy;
        if (++samples < 60) return false;
        const auto elapsed = total;
        total = {};
        samples = 0;
        if (elapsed.count() == 0) return false;
        const bool before = allowed;
        if (allowed && elapsed > std::chrono::milliseconds(780)) {
            allowed = false;
            cool_windows = 0;
        } else if (!allowed) {
            if (elapsed < std::chrono::milliseconds(480)) {
                if (++cool_windows >= 3) allowed = true;
            } else {
                cool_windows = 0;
            }
        }
        return before != allowed;
    }
private:
    bool allowed = true;
    bool thermal_blocked = false;
    unsigned samples{}, cool_windows{};
    std::chrono::nanoseconds total{};
};
} // namespace MM3D

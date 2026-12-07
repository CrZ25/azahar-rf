// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <chrono>
#include <optional>

namespace MM3D {
class GpuHeadroom {
public:
    bool Allowed() const { return allowed; }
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
    unsigned samples{}, cool_windows{};
    std::chrono::nanoseconds total{};
};
} // namespace MM3D

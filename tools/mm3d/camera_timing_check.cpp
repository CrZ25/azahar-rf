// SPDX-License-Identifier: GPL-2.0-or-later
#include "mm3d/camera_midpoint.h"
#include <cassert>
#include <iostream>

using namespace MM3D::CameraMidpoint;

int main() {
    PresentationClock clock;
    assert(clock.Next(1, 0, true) == Presentation::Native);
    assert(clock.Next(2, 33, true) == Presentation::Native);
    assert(clock.Next(3, 66, true) == Presentation::Pair);
    assert(clock.Next(3, 82, true) == Presentation::Skip);
    assert(clock.Next(4, 99, false) == Presentation::Native);
    assert(clock.Next(5, 132, true) == Presentation::Pair);
    assert(clock.Next(6, 148, true) == Presentation::Native);
    assert(clock.Next(8, 214, true) == Presentation::Native);
    clock.Reset();
    assert(clock.Next(1, 0, true, 0) == Presentation::Native);
    assert(clock.Next(2, 75, true, 33) == Presentation::Native);
    assert(clock.Next(3, 121, true, 66) == Presentation::Pair);
    assert(clock.Next(4, 122, true, 66) == Presentation::Native);

    PresentationPacer pacer;
    assert(pacer.Deadline(0, true) == 0);
    assert(pacer.Deadline(100, true) == PresentationPacer::Period);
    assert(pacer.Deadline(100000000, true) == 100000000);
    assert(pacer.Deadline(100000001, false) == 100000001);
    assert(pacer.Deadline(100000002, true) == 100000002);
    assert(IsCompletedCapture(2, 3));
    assert(!IsCompletedCapture(3, 3));
    assert(!IsCompletedCapture(std::nullopt, 3));

    auto start = Identity(), end = Identity();
    end[0][3] = 20.0;
    const auto midpoint = Midpoint(start, end);
    assert(Near(midpoint, midpoint, 0.0));
    assert(std::abs(midpoint[0][3] - 10.0) < 1e-9);
    assert(start[0][3] == 0.0 && end[0][3] == 20.0);
    std::cout << "Camera midpoint, 30 Hz cadence, duplicate suppression and pacing passed.\n";
}

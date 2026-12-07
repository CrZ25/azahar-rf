#include "mm3d/gpu_headroom.h"
#include <cassert>
using namespace std::chrono_literals;
int main() {
    MM3D::GpuHeadroom guard;
    for (int i=0;i<60;i++) guard.Observe(15ms);
    assert(!guard.Allowed());
    for (int i=0;i<179;i++) guard.Observe(5ms);
    assert(!guard.Allowed());
    guard.Observe(5ms);
    assert(guard.Allowed());
    guard.Reset();
    for (int i=0;i<120;i++) guard.Observe(std::nullopt);
    assert(guard.Allowed());
    assert(guard.ObserveThermal(3));
    assert(!guard.Allowed());
    assert(!guard.ObserveThermal(2));
    assert(!guard.Allowed());
    assert(guard.ObserveThermal(1));
    assert(guard.Allowed());
}

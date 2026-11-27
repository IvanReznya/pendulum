#pragma once
#include "geometry/point.h"
#include <array>
namespace geometry {
// Углы от вертикали вниз; угловые скорости в радианах в секунду.
using PendulumState = std::array<double, 4>; // theta1, omega1, theta2, omega2
struct PendulumParameters {
    double length1 = 1, length2 = 1, mass1 = 1, mass2 = 1, gravity = 9.81;
};
PendulumState pendulumDerivative(const PendulumState &, const PendulumParameters &parameters = {});
PendulumState rk4Step(const PendulumState &, double dt, const PendulumParameters &parameters = {});
std::array<Point, 2> pendulumPositions(const PendulumState &,
                                       const PendulumParameters &parameters = {});
double pendulumEnergy(const PendulumState &, const PendulumParameters &parameters = {});
} // namespace geometry

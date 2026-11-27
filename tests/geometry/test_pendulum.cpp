#include "check.h"
#include "geometry/pendulum.h"
#include <algorithm>
#include <cmath>
using namespace geometry;
PendulumState integrate(PendulumState s, double dt, int count) {
    for (int i = 0; i < count; ++i)
        s = rk4Step(s, dt);
    return s;
}
double error(PendulumState a, PendulumState b) {
    double e = 0;
    for (int i = 0; i < 4; ++i)
        e += std::abs(a[i] - b[i]);
    return e;
}
int main() {
    PendulumState equilibrium{};
    check(rk4Step(equilibrium, .01) == equilibrium, "stable resting position");
    PendulumState initial{1.2, .1, -.8, -.2};
    check(rk4Step(initial, 0) == initial, "zero time step");
    auto mirrored = initial;
    for (auto &x : mirrored)
        x = -x;
    auto a = rk4Step(initial, .002), b = rk4Step(mirrored, .002);
    for (int i = 0; i < 4; ++i)
        check(std::abs(a[i] + b[i]) < 1e-12, "reflection symmetry");
    auto positions = pendulumPositions(initial);
    check(std::abs(std::hypot(positions[0].x, positions[0].y) - 1) < 1e-12, "first rod length");
    check(std::abs(std::hypot(positions[1].x - positions[0].x, positions[1].y - positions[0].y) -
                   1) < 1e-12,
          "second rod length");
    auto final = integrate(initial, .002, 5000);
    check(std::abs(pendulumEnergy(initial) - pendulumEnergy(final)) < 1e-5,
          "energy conservation over ten seconds");
    auto ref = integrate(initial, .0005, 4000), coarse = integrate(initial, .02, 100),
         fine = integrate(initial, .01, 200);
    check(error(coarse, ref) > 10 * error(fine, ref), "fourth-order convergence");
    PendulumState start{2.0943951023931953, 0, -.17453292519943295, 0}, perturbed = start;
    perturbed[2] += .0001;
    double maximum = 0;
    for (int i = 0; i < 30000; ++i) {
        start = rk4Step(start, .002);
        perturbed = rk4Step(perturbed, .002);
        auto p = pendulumPositions(start)[1], q = pendulumPositions(perturbed)[1];
        maximum = std::max(maximum, std::hypot(p.x - q.x, p.y - q.y));
    }
    check(maximum > .1, "nearby initial states diverge");
    bool caught = false;
    try {
        rk4Step(initial, .2);
    } catch (const std::invalid_argument &) {
        caught = true;
    }
    check(caught, "invalid time step");
}

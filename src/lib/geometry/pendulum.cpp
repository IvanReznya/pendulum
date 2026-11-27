#include "geometry/pendulum.h"
#include <cmath>
#include <stdexcept>
namespace geometry {
namespace {
void validate(const PendulumState &s, const PendulumParameters &p) {
    for (double v : s)
        if (!std::isfinite(v))
            throw std::invalid_argument("Неконечное состояние");
    for (double v : {p.length1, p.length2, p.mass1, p.mass2, p.gravity})
        if (!std::isfinite(v) || v <= 0)
            throw std::invalid_argument("Параметры должны быть положительными");
}
} // namespace
PendulumState pendulumDerivative(const PendulumState &s, const PendulumParameters &p) {
    validate(s, p);
    double t1 = s[0], w1 = s[1], t2 = s[2], w2 = s[3], delta = t1 - t2;
    double denominator = 2 * p.mass1 + p.mass2 - p.mass2 * std::cos(2 * delta);
    double a1 = (-p.gravity * (2 * p.mass1 + p.mass2) * std::sin(t1) -
                 p.mass2 * p.gravity * std::sin(t1 - 2 * t2) -
                 2 * std::sin(delta) * p.mass2 *
                     (w2 * w2 * p.length2 + w1 * w1 * p.length1 * std::cos(delta))) /
                (p.length1 * denominator);
    double a2 = 2 * std::sin(delta) *
                (w1 * w1 * p.length1 * (p.mass1 + p.mass2) +
                 p.gravity * (p.mass1 + p.mass2) * std::cos(t1) +
                 w2 * w2 * p.length2 * p.mass2 * std::cos(delta)) /
                (p.length2 * denominator);
    return {w1, a1, w2, a2};
}
PendulumState rk4Step(const PendulumState &s, double dt, const PendulumParameters &p) {
    if (!std::isfinite(dt) || std::abs(dt) > 0.1)
        throw std::invalid_argument("Нужен конечный шаг |dt| <= 0.1");
    auto shifted = [&](const PendulumState &k, double factor) {
        auto out = s;
        for (int i = 0; i < 4; ++i)
            out[i] += factor * dt * k[i];
        return out;
    };
    auto a = pendulumDerivative(s, p), b = pendulumDerivative(shifted(a, 0.5), p),
         c = pendulumDerivative(shifted(b, 0.5), p), d = pendulumDerivative(shifted(c, 1), p);
    auto out = s;
    for (int i = 0; i < 4; ++i)
        out[i] += dt * (a[i] + 2 * b[i] + 2 * c[i] + d[i]) / 6;
    validate(out, p);
    return out;
}
std::array<Point, 2> pendulumPositions(const PendulumState &s, const PendulumParameters &p) {
    validate(s, p);
    Point a{p.length1 * std::sin(s[0]), -p.length1 * std::cos(s[0])};
    return {a, Point{a.x + p.length2 * std::sin(s[2]), a.y - p.length2 * std::cos(s[2])}};
}
double pendulumEnergy(const PendulumState &s, const PendulumParameters &p) {
    validate(s, p);
    double w1 = s[1], w2 = s[3];
    return 0.5 * (p.mass1 + p.mass2) * p.length1 * p.length1 * w1 * w1 +
           0.5 * p.mass2 * p.length2 * p.length2 * w2 * w2 +
           p.mass2 * p.length1 * p.length2 * w1 * w2 * std::cos(s[0] - s[2]) -
           (p.mass1 + p.mass2) * p.gravity * p.length1 * std::cos(s[0]) -
           p.mass2 * p.gravity * p.length2 * std::cos(s[2]);
}
} // namespace geometry

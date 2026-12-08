#include "game/HalfPlaneAttack.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
template <typename Action> void rejects(Action action, const char* message) {
    try { action(); }
    catch (const std::invalid_argument&) { return; }
    throw std::runtime_error(message);
}
double area(const demo::Polygon& polygon) {
    double twice = 0.0;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const auto a = polygon[i];
        const auto b = polygon[(i + 1) % polygon.size()];
        twice += static_cast<double>(a.x) * b.y - static_cast<double>(a.y) * b.x;
    }
    return std::abs(twice) * 0.5;
}
}

int main() {
    try {
        using demo::HalfPlaneSide;
        demo::HalfPlaneAttack attack({0, 0, 100, 100}, {2, 3, 2});
        require(attack.finished() && !attack.step() && !attack.hitsCircle({0, 0}, 10),
                "An unstarted attack must be inactive");
        attack.start({1, 0, -50});
        require(attack.hitsCircle({75, 50}, 0) && !attack.hitsCircle({25, 50}, 0),
                "Positive vertical half-plane must attack the right side");
        require(attack.hitsCircle({40, 50}, 10) && !attack.hitsCircle({39, 50}, 10),
                "Circle tangency must count, but a gap must remain safe");
        require(!attack.hitsCircle({42, -8}, 10), "Collision must respect the clipped arena corner");
        require(!attack.hitsCircle({150, 50}, 1), "Half-plane must not extend damage outside arena");
        attack.start({1, 0, -50}, HalfPlaneSide::Negative);
        require(attack.hitsCircle({25, 50}, 0) && !attack.hitsCircle({75, 50}, 0),
                "Negative side must reverse the attacked region");
        attack.start({0, 1, -50});
        require(attack.hitsCircle({50, 75}, 0) && !attack.hitsCircle({50, 25}, 0),
                "Positive y is down in screen coordinates");

        attack.start({1, 1, -100});
        require(attack.hitsCircle({75, 75}, 0) && !attack.hitsCircle({25, 25}, 0),
                "Diagonal line must select the correct triangular region");
        require(attack.hitsCircle({49, 49}, 2) && !attack.hitsCircle({49, 49}, 1),
                "Diagonal distance must account for the whole target circle");
        require(std::abs(area(attack.snapshot().area) - 5000) < 0.01, "Centered diagonal must bisect arena");
        attack.start({1, 1, -25});
        require(attack.snapshot().area.size() == 5, "A corner cut must support a five-vertex polygon");
        const double positiveArea = area(attack.snapshot().area);
        attack.start({1, 1, -25}, HalfPlaneSide::Negative);
        require(std::abs(positiveArea + area(attack.snapshot().area) - 10000) < 0.01,
                "Opposite sides must partition the entire arena");

        // Scaling coefficients must preserve both geometry and circle-radius handling.
        for (const double scale : {1e-12, 1.0, 1e12}) {
            attack.start({scale, scale, -100 * scale});
            require(attack.hitsCircle({49, 49}, 2) && !attack.hitsCircle({49, 49}, 1),
                    "Positive coefficient scaling must not change collision");
        }
        attack.start({-1, -1, 100}, HalfPlaneSide::Negative);
        require(attack.hitsCircle({75, 75}, 0) && !attack.hitsCircle({25, 25}, 0),
                "Negating the equation and side must preserve geometry");

        attack.start({1, 0, 10});
        require(std::abs(area(attack.snapshot().area) - 10000) < 0.01, "Outside line may attack full arena");
        attack.start({1, 0, -110});
        require(attack.snapshot().area.empty() && !attack.hitsCircle({100, 50}, 20),
                "An empty clipped half-plane must never hit");
        attack.start({1, 0, -100});
        require(attack.snapshot().area.size() == 2 && attack.hitsCircle({90, 50}, 10) &&
                !attack.hitsCircle({89, 50}, 10), "A boundary-only region must behave as a segment");
        attack.start({1, 1, -200});
        require(attack.snapshot().area.size() == 1 && attack.hitsCircle({94, 92}, 10) &&
                !attack.hitsCircle({90, 90}, 10), "A corner-only region must behave as a point");

        rejects([&] { attack.start({0, 0, 1}); }, "Zero-normal line must be rejected");
        rejects([&] { attack.start({std::numeric_limits<double>::infinity(), 1, 0}); },
                "Infinite coefficient must be rejected");
        rejects([&] { attack.start({1, 0, std::numeric_limits<double>::quiet_NaN()}); },
                "NaN coefficient must be rejected");
        rejects([&] { attack.start({1, 0, 0}, HalfPlaneSide::Positive, -1); },
                "Negative delay must be rejected");

        attack.start({1, 0, -50}, HalfPlaneSide::Positive, 1);
        require(!attack.step() && attack.snapshot().phase == demo::AttackPhase::Telegraph,
                "Delay must transition to warning without resolving damage");
        require(!attack.step(), "Warning must last the configured number of ticks");
        require(attack.step() && attack.snapshot().phase == demo::AttackPhase::Impact,
                "Exactly the warning-to-impact tick must resolve damage");
        int laterResolutions = 0;
        for (int i = 0; i < 20; ++i) laterResolutions += attack.step() ? 1 : 0;
        require(attack.finished() && laterResolutions == 0, "Impact and recovery must not resolve again");
        attack.start({0, 1, -50});
        require(!attack.step() && attack.step(), "A reused attack must resolve once again after start");
        std::cout << "PASS: line sides, axes, diagonals, clipping, scale, tangency, validation, lifecycle, reuse\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}

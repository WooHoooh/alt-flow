// Flies the pilot (src/pilot.hpp) through made up levels and checks that it touches nothing.
//
//     c++ -std=c++20 -O2 tests/pilot_test.cpp -o pilot_test && ./pilot_test
//     prints: pilot_test: ok

#include "../src/pilot.hpp"

#include <cstdio>
#include <vector>

using namespace aa::pilot;

namespace {

int g_failed = 0;

void check(bool ok, char const* what) {
    if (!ok) {
        std::printf("pilot_test: FAILED - %s\n", what);
        ++g_failed;
    }
}

struct Flight {
    bool crashed = false;
    double x = 0.0, y = 0.0, lowest = 1e9, highest = -1e9;
    int presses = 0, shortest = 1 << 20; // the shortest time between two switches, in ticks
};

// A small copy of the game: the pilot only gets what the mod can see, the crash check is separate.
Flight fly(Craftwork c, Course course, std::vector<Wall> const& walls, double y, double length, double lo = -1e6, double hi = 1e6) {
    Flight f;
    Pilot pilot;
    pilot.start(y);
    Physics const physics(c);
    State s;
    s.y = y;
    s.held = true;
    int pull = c.craft == Craft::Swing ? (c.up < 0.0 ? 1 : -1) : 0;
    int run = 1 << 16;
    while (s.x < length) {
        bool const want = pilot.step(s, c, course, walls, lo, hi);
        bool const pressed = want && !s.held;
        if (want != s.held) {
            f.shortest = std::min(f.shortest, run);
            run = 0;
            s.since = 0;
        }
        f.presses += pressed;
        ++run;
        ++s.since;
        s.held = want;
        physics.step(s.y, s.v, pull, want, pressed);
        if (c.craft == Craft::Swing) c.up = pull > 0 ? -1.0 : 1.0; // the game flips the gravity, the mod reads it
        s.x += c.dx;
        f.lowest = std::min(f.lowest, s.y);
        f.highest = std::max(f.highest, s.y);
        for (auto const& w : walls) {
            if (s.x + c.half <= w.l || s.x - c.half >= w.r || s.y + c.half <= w.b || s.y - c.half >= w.t) continue;
            bool hit = true;
            if (w.shape == Wall::Shape::Circle) {
                double const cx = (w.l + w.r) * .5, cy = (w.b + w.t) * .5, r = (w.r - w.l) * .5;
                hit = std::hypot(cx - std::clamp(cx, s.x - c.half, s.x + c.half), cy - std::clamp(cy, s.y - c.half, s.y + c.half)) < r;
            }
            if (w.shape == Wall::Shape::Slope) { // any corner of the hitbox beyond the long side
                hit = false;
                for (double side : {-1.0, 1.0}) {
                    double const px = std::clamp(s.x + side * c.half, double(w.l), double(w.r));
                    double const t = (px - w.l) / (w.r - w.l), edge = w.b + (w.t - w.b) * (w.rising ? t : 1.0 - t);
                    hit = hit || (w.ceiling ? s.y + c.half > edge : s.y - c.half < edge);
                }
            }
            if (hit) {
                f.crashed = true;
                f.x = s.x;
                f.y = s.y;
                return f;
            }
        }
    }
    f.x = s.x;
    f.y = s.y;
    return f;
}

// A tunnel of slopes that climbs and falls. `gap` is its height.
std::vector<Wall> tunnel(double from, double floor, double gap, int parts, unsigned seed) {
    std::vector<Wall> walls;
    int way = 1, left = 3;
    float x = static_cast<float>(from), f = static_cast<float>(floor), g = static_cast<float>(gap);
    for (int i = 0; i < parts; ++i, x += 60.f) {
        if (left-- <= 0) {
            seed = seed * 1103515245u + 12345u;
            way = static_cast<int>((seed >> 16) % 3) - 1;
            left = 1 + static_cast<int>((seed >> 20) % 4);
        }
        if (way == 0) {
            walls.push_back({x, f - 3000.f, x + 60.f, f});
            walls.push_back({x, f + g, x + 60.f, f + g + 3000.f});
            continue;
        }
        bool const rising = way > 0;
        float const b = rising ? f : f - 30.f;
        walls.push_back({x, b, x + 60.f, b + 30.f, Wall::Shape::Slope, rising, false});
        walls.push_back({x, b + g, x + 60.f, b + g + 30.f, Wall::Shape::Slope, rising, true});
        // solid behind the slopes, so there is no way around the outside
        walls.push_back({x, b - 3000.f, x + 60.f, b});
        walls.push_back({x, b + g + 30.f, x + 60.f, b + g + 3000.f});
        f += rising ? 30.f : -30.f;
    }
    return walls;
}

Craftwork craft(Craft kind, bool mini, double dx = 1.2983) {
    Craftwork c;
    c.craft = kind;
    c.mini = mini;
    c.dx = dx;
    c.rise = dx * (mini ? 2.0 : 1.0);
    c.half = kind == Craft::Wave ? (mini ? 3.0 : 5.0) : (mini ? 9.0 : 15.0);
    return c;
}

Course spam(double cps, double slope = 0.0) {
    Course course;
    course.period = 240.0 / cps;
    course.slope = slope;
    return course;
}

void testOpenSky() {
    for (auto kind : {Craft::Wave, Craft::Ship, Craft::Ufo, Craft::Swing}) {
        for (bool mini : {false, true}) {
            for (double up : {1.0, -1.0}) {
                auto c = craft(kind, mini);
                c.up = up;
                auto const f = fly(c, spam(15.0), {}, 300.0, 3000.0);
                check(f.lowest > 250.0 && f.highest < 350.0, "an open sky is flown at the height it started at");
                check(f.presses > 10, "it keeps clicking");
                check(f.shortest >= 7, "it never switches faster than the CPS setting allows in the open"); // half of 16 ticks, less one for rounding
            }
        }
    }
}

void testClimb() {
    for (double slope : {0.364, -0.364}) { // 20 degrees
        auto const f = fly(craft(Craft::Wave, false), spam(15.0, slope), {}, 1000.0, 2000.0);
        check(std::abs(f.y - (1000.0 + slope * 2000.0)) < 30.0, "a tilted wave follows its angle");
    }
}

void testTunnels() {
    for (unsigned seed = 1; seed <= 12; ++seed) {
        for (double cps : {15.0, 20.0}) {
            check(!fly(craft(Craft::Wave, true, 1.95), spam(cps), tunnel(400, 500, 58, 90, seed), 530, 5800).crashed, "a fast mini wave gets through a narrow tunnel of slopes");
            check(!fly(craft(Craft::Wave, false), spam(cps), tunnel(400, 500, 60, 60, seed), 530, 4000).crashed, "a wave gets through a tunnel of slopes");
            check(!fly(craft(Craft::Ship, false), spam(cps), tunnel(400, 500, 110, 60, seed), 555, 4000).crashed, "a ship gets through a tunnel of slopes");
            check(!fly(craft(Craft::Ship, true), spam(cps), tunnel(400, 500, 80, 60, seed), 540, 4000).crashed, "a mini ship gets through a tunnel of slopes");
            check(!fly(craft(Craft::Swing, false), spam(cps), tunnel(400, 500, 120, 60, seed), 560, 4000).crashed, "a swing gets through a tunnel of slopes");
            check(!fly(craft(Craft::Ufo, false), spam(cps), tunnel(400, 500, 150, 60, seed), 570, 4000).crashed, "a ufo gets through a tunnel of slopes");
        }
    }
}

// Clicks that are not the pilot's, watched by the guard. Returns whether it crashed; `taken` is the share
// of the time the pilot had the button.
bool flyGuarded(Craftwork c, double cps, double share, std::vector<Wall> const& walls, double y, double length, bool guarded, double& taken) {
    static Guard guard;
    guard.reset();
    Pilot pilot;
    Physics const physics(c);
    Columns columns;
    State s;
    s.y = y;
    int const period = static_cast<int>(std::lround(240.0 / cps)), hold = static_cast<int>(std::lround(period * share));
    int pull = c.up < 0.0 ? 1 : -1, steps = 0, had = 0;
    Course course;
    course.period = period;
    for (; s.x < length; ++steps) {
        bool want = steps % period < hold; // the player's rhythm, blind
        if (guarded) {
            if (guard.tick()) {
                guard.look(s, c, course, [&](int i, bool) { return (steps + i) % period < hold; }, walls, -1e6, 1e6);
                if (!guard.taken()) pilot.reset();
            }
            if (guard.taken()) {
                if (!pilot.running()) pilot.start(s.y);
                want = pilot.step(s, c, course, walls, -1e6, 1e6);
                ++had;
            }
        }
        bool const pressed = want && !s.held;
        if (want != s.held) s.since = 0;
        ++s.since;
        s.held = want;
        physics.step(s.y, s.v, pull, want, pressed);
        if (c.craft == Craft::Swing) c.up = pull > 0 ? -1.0 : 1.0;
        s.x += c.dx;
        columns.build(walls, s.x, c.dx, c.half - kMargin, -1e6, 1e6, 0);
        if (!columns.find(0, s.y)) return true;
    }
    taken = static_cast<double>(had) / steps;
    return false;
}

void testGuard() {
    double taken = 0.0;
    for (unsigned seed = 1; seed <= 12; ++seed) {
        for (double share : {0.4, 0.5, 0.65}) {
            check(!flyGuarded(craft(Craft::Wave, true, 1.95), 15.0, share, tunnel(400, 500, 58, 60, seed), 530, 3900, true, taken), "a guarded rhythm gets a fast mini wave through a tunnel");
            check(!flyGuarded(craft(Craft::Wave, false), 15.0, share, tunnel(400, 500, 60, 60, seed), 530, 3900, true, taken), "a guarded rhythm gets a wave through a tunnel");
            check(!flyGuarded(craft(Craft::Ship, false), 15.0, share, tunnel(400, 500, 110, 60, seed), 555, 3900, true, taken), "a guarded rhythm gets a ship through a tunnel");
            check(!flyGuarded(craft(Craft::Swing, false), 15.0, share, tunnel(400, 500, 120, 60, seed), 560, 3900, true, taken), "a guarded rhythm gets a swing through a tunnel");
        }
    }
    check(flyGuarded(craft(Craft::Wave, true, 1.95), 15.0, 0.5, tunnel(400, 500, 58, 60, 1), 530, 3900, false, taken), "the same rhythm crashes without the guard");
    check(!flyGuarded(craft(Craft::Wave, false), 15.0, 0.65, {}, 500, 3000, true, taken) && taken == 0.0, "nothing in the way: the clicks are left alone");
}

void testObstacles() {
    std::vector<Wall> walls = {{600, 480, 630, 520}, {900, 500, 960, 560, Wall::Shape::Circle}, {1200, 0, 1230, 510}, {1500, 490, 1530, 1000}};
    for (auto kind : {Craft::Wave, Craft::Ship, Craft::Ufo, Craft::Swing}) {
        check(!fly(craft(kind, false), spam(15.0), walls, 500, 2200).crashed, "blocks and saws in the way are flown around");
    }
}

void testFasterOnlyWhenNeeded() {
    // 8 CPS holds the fast mini wave for 58 units a stretch, too long for a gap of 51: it has to click faster
    auto const c = craft(Craft::Wave, true, 1.95);
    auto const walls = tunnel(400, 500, 58, 60, 5);
    Planner planner;
    State s;
    s.x = 300.0;
    s.y = 530.0;
    auto course = spam(8.0);
    course.y = 530.0;
    auto const narrow = planner.plan(s, c, course, walls, -1e6, 1e6);
    check(narrow.safe && narrow.cps > 8.5, "too slow a setting is raised where nothing slower gets through");
    course = spam(20.0);
    course.y = 530.0;
    auto const fine = planner.plan(s, c, course, walls, -1e6, 1e6);
    check(fine.safe && std::abs(fine.cps - 20.0) < .01, "a setting that is fast enough is kept");
}

void testDeadEnd() {
    // a closed wall: there is no way, but it must still answer and fly as far as it can
    Planner planner;
    State s;
    s.y = 500.0;
    auto course = spam(15.0);
    course.y = 500.0;
    auto const plan = planner.plan(s, craft(Craft::Wave, false), course, {{150, -9000, 180, 9000}}, -1e6, 1e6);
    check(!plan.safe && plan.walls && plan.ticks > 90 && plan.ticks < 116, "a dead end is flown up to");
    check(plan.held.size() == static_cast<size_t>(plan.ticks) + 1, "a short plan has a button for each of its ticks");
}

} // namespace

int main() {
    testOpenSky();
    testClimb();
    testTunnels();
    testObstacles();
    testGuard();
    testFasterOnlyWhenNeeded();
    testDeadEnd();
    if (g_failed) {
        std::printf("pilot_test: %d failed\n", g_failed);
        return 1;
    }
    std::printf("pilot_test: ok\n");
    return 0;
}

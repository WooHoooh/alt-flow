#pragma once

// The pilot: decides every click of the assist in the flying modes (wave, ship, ufo, swing).
//
// The engine before this one looked at the height only and pulled the player back to it, so it flew
// straight into any slope in the way. The pilot looks ahead instead. It knows how each mode moves in
// one physics tick, takes the walls in front of the player and tries out click patterns against them:
//
//   1. Walls become columns: for every tick ahead, the heights the player's center must not be at.
//   2. A beam search moves copies of the player through those columns, tick by tick. A copy that
//      touches a wall is dropped. Copies that end up in the same state are merged, the better stays.
//   3. The best one left gives the clicks. "Best" stays near the line you want to fly on, keeps
//      clear of walls and switches as evenly as spam does.
//
// Clicks are never closer together than the CPS setting allows. Only when no path survives at that
// speed, the pilot tries faster clicks, up to kFastest.
//
// The plan is made again a few times a second, and at once when the player is not where it should be.
//
// No Geode or Cocos in here, so tests/pilot_test.cpp can check it.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace aa::pilot {

enum class Craft { Wave, Ship, Ufo, Swing };

// Something that kills on touch. Everything is in level units, y up.
struct Wall {
    enum class Shape : std::uint8_t { Box, Slope, Circle };
    float l = 0.f, b = 0.f, r = 0.f, t = 0.f;
    Shape shape = Shape::Box;
    bool rising = false;  // slope: its long side goes up to the right
    bool ceiling = false; // slope: the solid part is above the long side
};

// How the player moves right now, read from the game.
struct Craftwork {
    Craft craft = Craft::Wave;
    bool mini = false;
    double up = 1.0;     // +1: pressing pulls up on screen, -1 with flipped gravity
    double dx = 1.3;     // level units to the right per tick
    double rise = 1.3;   // wave: level units up or down per tick
    double half = 15.0;  // half the size of the hitbox
    double tps = 240.0;  // physics ticks per second
};

struct State {
    double x = 0.0, y = 0.0;
    double v = 0.0;    // vertical speed on screen, in level units per tick
    bool held = false; // the button, as the game has it
    int since = 1 << 16; // ticks since the last press or release
};

// What the player wants: a line to fly on.
struct Course {
    double y = 0.0;      // the height of the line at the player
    double slope = 0.0;  // rise per unit to the right
    double period = 16.0; // ticks from one press to the next, from the CPS setting
};

constexpr int kHorizon = 200;       // ticks a plan looks ahead, .83 seconds
constexpr int kReplan = 40;         // ticks until the next look
constexpr int kBeam = 220;          // copies kept per tick
constexpr int kWideBeam = 1400;     // ...when the quick search ends in a wall
constexpr double kFastest = 60.0;   // clicks per second when nothing slower survives
constexpr double kMargin = 0.35;    // walls count as this much thicker, for rounding
constexpr double kClear = 9.0;      // closer to a wall than this costs something
constexpr double kPerSpeed = 0.225; // the game moves the player by its speed value x this, every tick

// ---- how each mode moves in one tick ----

struct Physics {
    Craft craft;
    double up, rise;
    double holdSlow, holdFast, fallSlow, fallFast, band, top, bottom, jump; // in level units per tick

    explicit Physics(Craftwork const& c) : craft(c.craft), up(c.up < 0.0 ? -1.0 : 1.0), rise(c.rise) {
        // measured in the game at 240 ticks per second, normal and mini
        double const s = std::clamp(240.0 / std::max(c.tps, 30.0), 0.05, 8.0), move = kPerSpeed * s, pull = move * s;
        double const big = c.mini ? 1.0 / 0.85 : 1.0;
        holdSlow = holdFast = fallSlow = fallFast = jump = 0.0;
        band = 1.92 * move;
        top = 8.0 * big * move;
        bottom = 6.4 * big * move;
        switch (c.craft) {
            case Craft::Ship:
                holdSlow = (c.mini ? 0.127 : 0.108) * pull;
                holdFast = (c.mini ? 0.101 : 0.086) * pull;
                fallSlow = (c.mini ? 0.081 : 0.069) * pull;
                fallFast = (c.mini ? 0.122 : 0.103) * pull;
                break;
            case Craft::Ufo:
                fallSlow = (c.mini ? 0.101 : 0.086) * pull;
                fallFast = (c.mini ? 0.152 : 0.129) * pull;
                jump = (c.mini ? 6.8 : 7.0) * move;
                break;
            case Craft::Swing:
                fallSlow = fallFast = (c.mini ? 0.129 : 0.086) * pull;
                top = bottom;
                break;
            case Craft::Wave: break;
        }
    }

    // ufo and swing act on the press itself; the wave and the ship on the button being down
    bool taps() const { return craft == Craft::Ufo || craft == Craft::Swing; }

    // One tick. `pull` is the swing's gravity: +1 up on screen, -1 down.
    void step(double& y, double& v, int& pull, bool held, bool pressed) const {
        switch (craft) {
            case Craft::Wave:
                v = (held ? rise : -rise) * up;
                break;
            case Craft::Ship: {
                double w = v * up;
                w += held ? (w < band ? holdSlow : holdFast) : -(w > band ? fallFast : fallSlow);
                v = std::clamp(w, -bottom, top) * up;
                break;
            }
            case Craft::Ufo: {
                double w = v * up;
                if (pressed) w = jump;
                w -= w > band ? fallFast : fallSlow;
                v = std::clamp(w, -bottom, top) * up;
                break;
            }
            case Craft::Swing:
                if (pressed) {
                    pull = -pull;
                    v *= 0.8;
                }
                v = std::clamp(v + pull * fallSlow, -bottom, top);
                break;
        }
        y += v;
    }
};

// ---- the walls ahead, one column per tick ----

struct Gap {
    float lo, hi;
};

class Columns {
public:
    // `lo` and `hi` are the ground and the ceiling the center can reach
    void build(std::vector<Wall> const& walls, double x, double dx, double half, double lo, double hi, int count) {
        m_first.assign(static_cast<size_t>(count) + 2, 0);
        m_gaps.clear();
        m_walls = 0;
        // by left edge, so a column only looks at walls that have begun
        m_order.clear();
        for (auto const& w : walls) {
            if (w.r + half >= x && w.l - half <= x + dx * count) m_order.push_back(&w);
        }
        std::sort(m_order.begin(), m_order.end(), [](Wall const* a, Wall const* b) { return a->l < b->l; });
        m_live.clear();
        size_t next = 0;
        for (int i = 0; i <= count; ++i) {
            double const cx = x + dx * i;
            while (next < m_order.size() && m_order[next]->l < cx + half) m_live.push_back(m_order[next++]);
            std::erase_if(m_live, [&](Wall const* w) { return w->r <= cx - half; });
            m_cuts.clear();
            for (auto const* w : m_live) {
                auto const cut = blocked(*w, cx, half);
                if (cut.hi > cut.lo) m_cuts.push_back(cut);
            }
            m_walls += static_cast<int>(m_cuts.size());
            std::sort(m_cuts.begin(), m_cuts.end(), [](Gap a, Gap b) { return a.lo < b.lo; });
            m_first[static_cast<size_t>(i)] = static_cast<int>(m_gaps.size());
            float from = static_cast<float>(lo);
            for (auto const& cut : m_cuts) {
                if (cut.lo > from) m_gaps.push_back({from, std::min(cut.lo, static_cast<float>(hi))});
                from = std::max(from, cut.hi);
                if (from >= hi) break;
            }
            if (from < hi) m_gaps.push_back({from, static_cast<float>(hi)});
        }
        m_first[static_cast<size_t>(count) + 1] = static_cast<int>(m_gaps.size());
    }

    // the free space around this height, or null when it is inside a wall
    Gap const* find(int column, double y) const {
        for (int i = m_first[static_cast<size_t>(column)]; i < m_first[static_cast<size_t>(column) + 1]; ++i) {
            if (y > m_gaps[static_cast<size_t>(i)].lo && y < m_gaps[static_cast<size_t>(i)].hi) return &m_gaps[static_cast<size_t>(i)];
        }
        return nullptr;
    }

    bool anyWalls() const { return m_walls > 0; }

private:
    std::vector<int> m_first;
    std::vector<Gap> m_gaps, m_cuts;
    std::vector<Wall const*> m_order, m_live;
    int m_walls = 0;

    // heights of the center at which the hitbox touches this wall
    static Gap blocked(Wall const& w, double cx, double half) {
        double const reach = half + kMargin;
        double lo = w.b - reach, hi = w.t + reach;
        if (cx + reach <= w.l || cx - reach >= w.r) return {0.f, 0.f};
        if (w.shape == Wall::Shape::Slope) {
            // the corner of the hitbox that meets the long side first
            double const corner = cx + (w.rising != w.ceiling ? reach : -reach);
            double const t = std::clamp((corner - w.l) / std::max(0.01, static_cast<double>(w.r - w.l)), 0.0, 1.0);
            double const edge = w.b + (w.t - w.b) * (w.rising ? t : 1.0 - t);
            (w.ceiling ? lo : hi) = edge + (w.ceiling ? -reach : reach);
        }
        else if (w.shape == Wall::Shape::Circle) {
            double const r = (w.r - w.l) * .5, off = std::max(0.0, std::abs(cx - (w.l + w.r) * .5) - half);
            if (off >= r) return {0.f, 0.f};
            double const tall = std::sqrt(r * r - off * off) + reach, cy = (w.b + w.t) * .5;
            lo = cy - tall, hi = cy + tall;
        }
        return {static_cast<float>(lo), static_cast<float>(hi)};
    }
};

// ---- the plan ----

struct Plan {
    std::vector<float> y;        // where the player should be after each tick, y[0] is now
    std::vector<std::uint8_t> held; // the button for each tick
    int ticks = 0;     // how far it goes
    bool safe = false; // reaches the end of the look ahead
    bool walls = false; // something is in the way at all
    double cps = 0.0;  // the fastest clicking it allows itself
};

class Planner {
public:
    // The best plan for this course. Slower clicks are always preferred to faster ones.
    Plan const& plan(State const& s, Craftwork const& c, Course const& course, std::vector<Wall> const& walls, double lo, double hi, int horizon = kHorizon) {
        m_columns.build(walls, s.x, c.dx, c.half, lo, hi, horizon);
        double const fastest = std::max(4.0, c.tps / kFastest);
        double const wanted = std::max(course.period, 4.0);
        m_best.ticks = -1;
        auto survives = [&](double period, int beam) {
            search(s, c, course, period, horizon, beam);
            if (m_try.ticks > m_best.ticks) std::swap(m_best, m_try);
            m_best.walls = m_columns.anyWalls();
            return m_best.safe;
        };
        // quick first, then thorough, and only then with faster clicks
        if (survives(wanted, kBeam) || survives(wanted, kWideBeam)) return m_best;
        for (double period = wanted; period > fastest;) {
            period = std::max(fastest, period * 0.66);
            if (survives(period, kWideBeam)) break;
        }
        return m_best;
    }

private:
    struct Node {
        float y, v, cost;
        int parent;
        std::int16_t since;
        std::int8_t pull;
        bool held;
    };
    struct Slot {
        std::uint64_t key = 0;
        int stamp = 0, node = 0;
    };

    Columns m_columns;
    std::vector<Node> m_nodes;
    std::vector<int> m_layer, m_next;
    std::array<Slot, 8192> m_slots{};
    int m_stamp = 0;
    Plan m_best, m_try;

    void search(State const& s, Craftwork const& c, Course const& course, double period, int horizon, int beam) {
        Physics const physics(c);
        bool const taps = physics.taps();
        int const dwell = std::max(1, static_cast<int>(std::lround(period * .5)));   // shortest press or release
        int const gap = std::max(2, static_cast<int>(std::lround(period)));          // shortest time between two taps
        int const tapHold = std::max(1, dwell);
        int const limit = taps ? gap : dwell;
        double const yBin = c.craft == Craft::Wave ? std::max(c.rise * .5, .05) : 1.5, vBin = .045 * 240.0 / std::max(c.tps, 30.0);

        m_nodes.clear();
        m_nodes.push_back({static_cast<float>(s.y), static_cast<float>(s.v), 0.f, -1, static_cast<std::int16_t>(std::min(s.since, 4096)),
            static_cast<std::int8_t>(c.up < 0.0 ? -1 : 1), s.held});
        // the swing falls the way gravity points; `up` says where a press sends it
        if (c.craft == Craft::Swing) m_nodes[0].pull = c.up < 0.0 ? 1 : -1;
        m_layer.assign(1, 0);
        // resting on something at the start is no crash: only what is hit after being free counts
        bool freed = m_columns.find(0, s.y) != nullptr;
        int reached = 0;

        for (int i = 1; i <= horizon; ++i) {
            m_next.clear();
            if (++m_stamp == 0) m_stamp = 1;
            double const line = course.y + course.slope * c.dx * i;
            bool anyFree = false;
            for (int index : m_layer) {
                Node const from = m_nodes[static_cast<size_t>(index)];
                for (int turn = 0; turn < 2; ++turn) {
                    bool held = from.held, pressed = false;
                    int since = from.since + 1;
                    if (taps) {
                        // a tap ends by itself; the choice is only whether a new one starts
                        if (held && since > tapHold) held = false;
                        if (turn) {
                            if (since <= gap || held) continue;
                            held = pressed = true;
                            since = 1;
                        }
                    }
                    else if (turn) {
                        if (from.since < dwell) continue;
                        held = !held;
                        since = 1;
                    }
                    double y = from.y, v = from.v;
                    int pull = from.pull;
                    physics.step(y, v, pull, held, pressed);
                    Gap const* room = m_columns.find(i, y);
                    if (!room && freed) continue;
                    anyFree = anyFree || room;

                    double cost = from.cost;
                    if (room) {
                        // in the open: the line. between walls: as close to it as leaves space
                        double const width = room->hi - room->lo, pad = std::min(kClear * 1.6, width * .5);
                        double const off = y - std::clamp(line, room->lo + pad, room->hi - pad);
                        double const close = kClear - std::min(y - room->lo, room->hi - y);
                        cost += off * off * .01;
                        if (close > 0.0) cost += close * close * .06;
                    }
                    else cost += 4.0;
                    if (!taps && since > dwell * 2) cost += .05 * (since - dwell * 2); // even clicks, like spam
                    if (c.craft != Craft::Wave) cost += v * v * .6;                     // calm flight

                    auto const key = static_cast<std::uint64_t>(static_cast<std::uint32_t>(std::lround(y / yBin) + (1 << 20)))
                        | static_cast<std::uint64_t>(static_cast<std::uint32_t>(std::lround((c.craft == Craft::Wave ? 0.0 : v) / vBin) + 2048) & 4095u) << 32
                        | static_cast<std::uint64_t>(std::min(since, limit + 1)) << 44 | static_cast<std::uint64_t>(held) << 56 | static_cast<std::uint64_t>(pull > 0) << 57;
                    keep({static_cast<float>(y), static_cast<float>(v), static_cast<float>(cost), index, static_cast<std::int16_t>(std::min(since, 4096)),
                        static_cast<std::int8_t>(pull), held}, key);
                }
            }
            if (m_next.empty()) break;
            freed = freed || anyFree;
            if (static_cast<int>(m_next.size()) > beam) thin(beam);
            std::swap(m_layer, m_next);
            reached = i;
        }

        int best = m_layer.front();
        for (int index : m_layer) {
            if (m_nodes[static_cast<size_t>(index)].cost < m_nodes[static_cast<size_t>(best)].cost) best = index;
        }
        m_try.ticks = reached;
        m_try.safe = reached == horizon;
        m_try.cps = c.tps / period;
        m_try.y.assign(static_cast<size_t>(reached) + 1, 0.f);
        m_try.held.assign(static_cast<size_t>(reached) + 1, 0);
        for (int i = reached; i >= 0; --i) {
            Node const& node = m_nodes[static_cast<size_t>(best)];
            m_try.y[static_cast<size_t>(i)] = node.y;
            m_try.held[static_cast<size_t>(i)] = node.held;
            best = node.parent;
        }
    }

    // Too many copies: keep the best. The thorough search also keeps some at every height, because the
    // cheapest ones all fly the same line and would all hit the same block.
    void thin(int beam) {
        auto cheaper = [this](int a, int b) { return m_nodes[static_cast<size_t>(a)].cost < m_nodes[static_cast<size_t>(b)].cost; };
        if (beam < kWideBeam) {
            std::nth_element(m_next.begin(), m_next.begin() + beam, m_next.end(), cheaper);
            m_next.resize(static_cast<size_t>(beam));
            return;
        }
        constexpr int shelves = 64, perShelf = kWideBeam / 40;
        constexpr float shelf = 12.f;
        std::array<int, shelves> taken{};
        std::sort(m_next.begin(), m_next.end(), cheaper);
        float const base = m_nodes[0].y - shelf * shelves * .5f;
        size_t kept = 0;
        for (int index : m_next) {
            int const at = std::clamp(static_cast<int>((m_nodes[static_cast<size_t>(index)].y - base) / shelf), 0, shelves - 1);
            if (taken[static_cast<size_t>(at)]++ < perShelf) m_next[kept++] = index;
        }
        m_next.resize(std::min(kept, static_cast<size_t>(beam)));
    }

    // Two copies in the same state have the same future, so only the cheaper one goes on.
    void keep(Node const& node, std::uint64_t key) {
        std::uint64_t hash = key * 0x9E3779B97F4A7C15ull;
        for (size_t at = static_cast<size_t>(hash >> 51), tries = 0; tries < 24; ++tries, at = (at + 1) & (m_slots.size() - 1)) {
            Slot& slot = m_slots[at];
            if (slot.stamp != m_stamp) {
                slot = {key, m_stamp, static_cast<int>(m_nodes.size())};
                m_next.push_back(slot.node);
                m_nodes.push_back(node);
                return;
            }
            if (slot.key == key) {
                if (node.cost < m_nodes[static_cast<size_t>(slot.node)].cost) m_nodes[static_cast<size_t>(slot.node)] = node;
                return;
            }
        }
    }
};

// ---- flying it ----

// Keeps a plan going from tick to tick: follows it, checks it and asks for a new one in time.
class Pilot {
public:
    void reset() {
        m_running = false;
        m_plan = {};
    }

    // Take over at this height.
    void start(double y) {
        reset();
        m_line = y;
        m_running = true;
        m_at = 0;
        m_have = false;
    }

    bool running() const { return m_running; }
    Plan const& current() const { return m_plan; }
    double line() const { return m_line; }

    // True when `step` wants to see the walls ahead now.
    bool needsLook(State const& s, Craftwork const& c, Course const& course) const {
        if (!m_have || m_at >= kReplan || m_at >= m_plan.ticks) return true;
        if (c.craft != m_craft.craft || c.mini != m_craft.mini || c.up != m_craft.up || std::abs(c.dx - m_craft.dx) > .02) return true;
        if (course.period != m_period || course.slope != m_slope) return true;
        return std::abs(m_plan.y[static_cast<size_t>(m_at)] - s.y) > .8;
    }

    // The button for this tick. `walls` is only read when needsLook() said so.
    bool step(State const& s, Craftwork const& c, Course course, std::vector<Wall> const& walls, double lo, double hi) {
        if (needsLook(s, c, course)) {
            course.y = m_line;
            m_plan = m_planner.plan(s, c, course, walls, lo, hi);
            m_have = true;
            m_at = 0;
            m_craft = c;
            m_period = course.period;
            m_slope = course.slope;
        }
        // the line moves on with the player, and gives way where a wall is on it
        m_line += course.slope * c.dx;
        ++m_at;
        if (m_plan.walls) {
            constexpr double slack = 30.0;
            double const y = m_plan.y[static_cast<size_t>(std::min(m_at, m_plan.ticks))];
            m_line = std::clamp(m_line, y - slack, y + slack);
        }
        if (m_plan.ticks < 1) return s.held;
        return m_plan.held[static_cast<size_t>(std::min(m_at, m_plan.ticks))] != 0;
    }

private:
    Planner m_planner;
    Plan m_plan;
    Craftwork m_craft;
    bool m_running = false, m_have = false;
    int m_at = 0;
    double m_line = 0.0, m_period = 0.0, m_slope = 0.0;
};

// For clicks that do not come from the pilot: a fixed rhythm, or a wave you steer yourself. The guard
// lets them fly as long as that leaves a way out. When it does not, the pilot has to take over until
// it does again.
class Guard {
public:
    static constexpr int kAhead = 20; // steps the clicks are followed before a way out has to exist
    static constexpr int kFree = 5;   // steps between two looks while a known rhythm is left alone
    static constexpr int kSteered = 2; // ...while a person steers, whose next click nobody knows
    static constexpr int kTaken = 20; // ...and while the pilot has them

    void reset() {
        m_wait = 0;
        m_taken = false;
    }

    // Counts a step. True when look() is due.
    bool tick() { return --m_wait <= 0; }

    // `clicks(i, down)` plays the clicks ahead: the button in step i (from 0, which is now) when it was
    // `down` before. Course: its period is that of the clicks, its slope is where they lead.
    template <class Clicks>
    void look(State const& s, Craftwork const& c, Course const& course, Clicks&& clicks, std::vector<Wall> const& walls, double lo, double hi, bool steered = false) {
        m_taken = !open(s, c, course, clicks, walls, lo, hi);
        m_wait = m_taken ? kTaken : steered ? kSteered : kFree;
        m_slope = course.slope;
    }

    bool taken() const { return m_taken; }
    double slope() const { return m_slope; }

private:
    Planner m_planner;
    Columns m_columns;
    int m_wait = 0;
    bool m_taken = false;
    double m_slope = 0.0;

    template <class Clicks>
    bool open(State s, Craftwork c, Course course, Clicks& clicks, std::vector<Wall> const& walls, double lo, double hi) {
        m_columns.build(walls, s.x, c.dx, c.half, lo, hi, kAhead);
        Physics const physics(c);
        int pull = c.craft == Craft::Swing && c.up > 0.0 ? -1 : 1;
        bool freed = m_columns.find(0, s.y) != nullptr;
        for (int i = 1; i <= kAhead; ++i) {
            bool const before = s.held;
            s.held = clicks(i - 1, before);
            if (s.held != before) s.since = 0;
            ++s.since;
            physics.step(s.y, s.v, pull, s.held, s.held && !before);
            s.x += c.dx;
            bool const room = m_columns.find(i, s.y) != nullptr;
            if (!room && freed) return false;
            freed = freed || room;
        }
        if (c.craft == Craft::Swing) c.up = pull > 0 ? -1.0 : 1.0;
        course.y = s.y;
        return m_planner.plan(s, c, course, walls, lo, hi).safe;
    }
};

} // namespace aa::pilot

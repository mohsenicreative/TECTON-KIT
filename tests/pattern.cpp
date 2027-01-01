// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string_view>
#include <tectonkit/generators/conform.hpp>
#include <tectonkit/generators/execution.hpp>
#include <tectonkit/generators/inspection.hpp>
#include <tectonkit/generators/polygon.hpp>
#include <tectonkit/generators/viewport.hpp>
#include <thread>

using namespace tectonkit;
using namespace tectonkit::planar;
namespace {
void check(bool ok, int line) {
    if (!ok) {
        std::cerr << "Failed line " << line << '\n';
        std::exit(1);
    }
}
#define CHECK(...) check((__VA_ARGS__), __LINE__)
Ring rect(double x, double y, double w, double h) {
    return {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}};
}
const Boundary room{rect(0, 0, 100, 80)};
const PanelPattern single{100, 80, 5, 2};
void verify(const PatternGeometry& f, double expected, double h = 5) {
    CHECK(valid_triangles(f.mesh));
    CHECK(f.visible.size() == f.mesh.triangles.size());
    std::map<std::pair<unsigned, unsigned>, int> edges;
    double area = 0, volume = 0;
    std::size_t k = 0;
    for (auto [i, j, l] : f.mesh.triangles) {
        auto a = f.mesh.vertices[i], b = f.mesh.vertices[j], c = f.mesh.vertices[l];
        const double nz = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (nz != 0) {
            CHECK((a.z == h && nz > 0) || (a.z == 0 && nz < 0));
            if (nz > 0)
                area += nz / 2;
        }
        volume += (a.x * (b.y * c.z - c.y * b.z) + a.y * (b.z * c.x - c.z * b.x) +
                   a.z * (b.x * c.y - c.x * b.y)) /
                  6;
        const int mask = f.visible[k++];
        CHECK(edges.emplace(std::pair{i, j}, mask & 1).second);
        CHECK(edges.emplace(std::pair{j, l}, (mask >> 1) & 1).second);
        CHECK(edges.emplace(std::pair{l, i}, (mask >> 2) & 1).second);
    }
    for (auto [e, visible] : edges)
        CHECK(edges.at({e.second, e.first}) == visible);
    CHECK(std::abs(area - expected) < 1e-6);
    CHECK(std::abs(volume - expected * h) < 1e-5);
}
void clipping() {
    Boundary l{{{0, 0}, {100, 0}, {100, 30}, {40, 30}, {40, 80}, {0, 80}}};
    verify(std::get<PatternGeometry>(generate_pattern(l, single)), 5000);
    Boundary b{room[0], rect(10, 10, 20, 30), rect(50, 20, 10, 10)};
    auto f = std::get<PatternGeometry>(generate_pattern(b, single));
    verify(f, 7300);
    CHECK(f.occupied_tiles == 1);
    std::reverse(b[0].begin(), b[0].end());
    std::swap(b[0], b[1]);
    CHECK(std::get<PatternGeometry>(generate_pattern(b, single)).mesh == f.mesh);
    // A vertical opening splits the middle tile into two disconnected pieces.
    Boundary split{room[0], rect(20, 25, 60, 30)};
    verify(std::get<PatternGeometry>(generate_pattern(split, {32, 80, 5, 2})), 8000 - 320 - 1680);
    verify(std::get<PatternGeometry>(generate_pattern({rect(-75, -50, 55, 60)}, single)), 3300);
    Boundary aligned{room[0], rect(34, 10, 32, 60)};
    verify(std::get<PatternGeometry>(generate_pattern(aligned, {32, 80, 5, 2})), 5760);
}
void invalid() {
    auto rejects = [](Boundary b, Error e) { CHECK(std::get<Error>(generate_pattern(b)) == e); };
    rejects({}, Error::invalid_ring);
    CHECK(std::get<Error>(decompose({{{0, 0}, {2, 0}, {3, 4}, {0, 4}}})) == Error::non_orthogonal);
    rejects({rect(0, 0, 0.01, 20)}, Error::invalid_ring);
    rejects({{{0, 0}, {10, 0}, {10, 10}, {5, 10}, {5, -5}, {0, -5}}}, Error::intersection);
    rejects({{{0, 0}, {10, 0}, {5, 0}, {5, 5}, {0, 5}}}, Error::intersection);
    rejects({room[0], rect(100, 10, 10, 10)}, Error::intersection);
    rejects({room[0], rect(200, 10, 10, 10)}, Error::containment);
    rejects({room[0], rect(10, 10, 30, 30), rect(20, 20, 5, 5)}, Error::containment);
    rejects({room[0], rect(10, 10, 30, 30), rect(20, 20, 30, 30)}, Error::intersection);
    rejects({rect(NAN, 0, 2, 2)}, Error::limit);
    for (double bad :
         {0., -2., 0.09, 10001., static_cast<double>(NAN), static_cast<double>(INFINITY)})
        CHECK(std::get<PatternError>(generate_pattern(room, {10, 20, 3, bad})) ==
              PatternError::invalid_dimensions);
}
void pattern() {
    PanelPattern cuts{30, 80, 5, 2, false, 0, 0, 4};
    verify(std::get<PatternGeometry>(generate_pattern(room, cuts)), 94 * 80);
    cuts.minimum_cut_mm = 4.1;
    auto trimmed = std::get<PatternGeometry>(generate_pattern(room, cuts));
    CHECK(trimmed.discarded_pieces == 1 && trimmed.occupied_tiles == 3);
    verify(trimmed, 90 * 80);
    // Only the 5 mm remnant below the hole fails. Both side pieces
    // survive because each is a single connected panel.
    Boundary split{room[0], rect(20, 5, 60, 30)};
    auto pieces =
        std::get<PatternGeometry>(generate_pattern(split, {32, 80, 5, 2, false, 0, 0, 10}));
    CHECK(pieces.discarded_pieces == 1 && pieces.occupied_tiles == 3);
    verify(pieces, 96 * 80 - 56 * 30 - 32 * 5);
    cuts.minimum_cut_mm = 31;
    CHECK(std::get<PatternError>(generate_pattern(room, cuts)) == PatternError::empty);
    for (double bad : {-1.0, 10001.0, double(NAN), double(INFINITY)})
        CHECK(std::get<PatternError>(generate_pattern(room, {30, 80, 5, 2, false, 0, 0, bad})) ==
              PatternError::invalid_dimensions);
    for (double bad : {-100001.0, 100001.0, double(NAN), double(INFINITY)})
        CHECK(std::get<PatternError>(generate_pattern(room, {30, 80, 5, 2, false, bad})) ==
              PatternError::invalid_dimensions);
    for (int u = -16; u <= 16; u += 4)
        for (int v = -19; v <= 19; v += 3) {
            PanelPattern p{10, 6, 5, 2, true, double(u), double(v)};
            int area = 0;
            auto mod = [](int x, int n) { return (x % n + n) % n; };
            for (int y = 0; y < 80; ++y)
                for (int x = 0; x < 100; ++x)
                    if (mod(y - v, 8) < 6 && mod(x - u + (mod(y - v, 16) >= 8 ? 6 : 0), 12) < 10)
                        ++area;
            auto a = std::get<PatternGeometry>(generate_pattern(room, p));
            verify(a, area);
            p.origin_u_mm += 12;
            p.origin_v_mm -= 16;
            CHECK(std::get<PatternGeometry>(generate_pattern(room, p)).mesh == a.mesh);
        }
    const PanelPattern g{30, 39, 5, 2, true};
    const auto f = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(f.occupied_tiles == 8);
    verify(f, 188 * 39);
    CHECK(f.mesh.vertices[32] == Point{0, 41, 0});
    CHECK(f.mesh.vertices[34].x == 14);
    CHECK(f.mesh == std::get<PatternGeometry>(generate_pattern(room, g)).mesh);
    // Independent integer sampling oracle for aligned and staggered layouts.
    for (int width = 3; width < 20; ++width) {
        for (bool offset : {false, true}) {
            Boundary b{rect(0, 0, 45, 30), rect(11, 10, 20, 9)};
            int area = 0;
            for (int y = 0; y < 30; ++y)
                for (int half = 0; half < 90; ++half) {
                    if (half >= 22 && half < 62 && y >= 10 && y < 19)
                        continue;
                    const int shift = offset && ((y / 8) % 2) ? (width + 2) : 0;
                    if (y % 8 < 6 && (half + shift) % (2 * (width + 2)) < 2 * width)
                        ++area;
                }
            verify(std::get<PatternGeometry>(generate_pattern(b, {double(width), 6, 5, 2, offset})),
                   area / 2.0);
        }
    }
}
void distribution() {
    PanelPattern p{30, 18, 5, 2, true};
    const auto legacy = std::get<PatternGeometry>(generate_pattern(room, p));
    auto& dist = p.distribution;
    dist.pattern = PatternId::half;
    p.stagger = false;
    CHECK(std::get<PatternGeometry>(generate_pattern(room, p)).mesh == legacy.mesh);
    CHECK(row_shift(PatternId::third, 0, -1, 320) == 213);
    CHECK(row_shift(PatternId::third, 0, 1, 320) == 106);
    CHECK(row_shift(PatternId::third, 0, 3, 320) == 0);
    dist.pattern = PatternId::third;
    // 30+30+30+4, 19.4+30+30+14.6, 8.7+30+30+25.3, then repeat.
    const auto thirds = std::get<PatternGeometry>(generate_pattern(room, p));
    verify(thirds, 4 * 94 * 18);
    CHECK(thirds.mesh.vertices.at(34) == Point{19.4, 20, 0});
    CHECK(thirds.mesh.vertices.at(66) == Point{8.7, 40, 0});
    dist.pattern = PatternId::random_rows;
    dist.seed = 73;
    auto rows = std::get<PatternGeometry>(generate_pattern(room, p));
    CHECK(rows.mesh == std::get<PatternGeometry>(generate_pattern(room, p)).mesh);
    dist.seed = 74;
    CHECK(!(rows.mesh == std::get<PatternGeometry>(generate_pattern(room, p)).mesh));
    p = {8, 6, 5, 2};
    dist = {PatternId::aligned, 42, 50, 80};
    // Lock signed-key behavior for saved seeds across compiler builds.
    CHECK(row_shift(PatternId::random_rows, 42, -3, 320) == 301);
    const auto left = sample_panel(dist, {1, -1}, 50);
    const auto below = sample_panel(dist, {-3, -2}, 50);
    CHECK(left.present && left.height == 12 && !below.present && below.height == 31);
    CHECK(sample_panel({PatternId::aligned, 42, 100, 100}, {-3, 2}, 1).height == 1);
    auto distributed = std::get<PatternGeometry>(generate_pattern(room, p));
    std::size_t count = 0;
    for (int y = 0; y < 10; ++y)
        for (int x = 0; x < 10; ++x) {
            auto sample = sample_panel(dist, {y, x}, 50);
            CHECK(sample.height >= 11 && sample.height <= 50);
            auto dense = dist;
            dense.density_percent = 90;
            auto other = sample_panel(dense, {y, x}, 50);
            CHECK(other.height == sample.height && (!sample.present || other.present));
            if (!sample.present)
                continue;
            CHECK(distributed.mesh.vertices.at(count * 8 + 1) ==
                  Point{double(x * 10), double(y * 8), double(sample.height) / 10});
            ++count;
        }
    CHECK(count > 20 && count < 80 && distributed.occupied_tiles == count);
    CHECK(distributed.mesh == std::get<PatternGeometry>(generate_pattern(room, p)).mesh);
    dist.height_variation_percent = 0;
    verify(std::get<PatternGeometry>(generate_pattern(room, p)), static_cast<double>(count) * 48);
    dist.density_percent = 0;
    CHECK(std::get<PatternError>(generate_pattern(room, p)) == PatternError::empty);
    for (auto bad :
         {Distribution{PatternId(21)}, Distribution{PatternId(-2)},
          Distribution{PatternId::half, -1}, Distribution{PatternId::half, 1000001},
          Distribution{PatternId::half, 0, 101}, Distribution{PatternId::half, 0, -1},
          Distribution{PatternId::half, 0, 50, 101}, Distribution{PatternId::half, 0, 50, -1}}) {
        dist = bad;
        CHECK(std::get<PatternError>(generate_pattern(room, p)) ==
              PatternError::invalid_dimensions);
    }
}
void expanded() {
    PanelPattern p{18, 8, 5, 2};
    auto& dist = p.distribution;
    dist.pattern = PatternId::checker;
    Boundary b{rect(0, 0, 40, 40)};
    auto checkers = std::get<PatternGeometry>(generate_pattern(b, p));
    CHECK(checkers.occupied_tiles == 4);
    verify(checkers, 4 * 18 * 8);
    CHECK(checkers.mesh.vertices[8] == Point{20, 10, 0});
    dist.pattern = PatternId::basket;
    auto weave = std::get<PatternGeometry>(generate_pattern(b, p));
    CHECK(weave.occupied_tiles == 8);
    verify(weave, 8 * 18 * 8);
    CHECK(weave.mesh.vertices[2] == Point{18, 0, 0});
    CHECK(weave.mesh.vertices[18] == Point{28, 0, 0});
    b.push_back(rect(3, 3, 4, 4));
    verify(std::get<PatternGeometry>(generate_pattern(b, p)), 8 * 18 * 8 - 16);
    p.origin_u_mm = -20;
    auto opposite = std::get<PatternGeometry>(generate_pattern(b, p));
    verify(opposite, 8 * 18 * 8 - 16);
    CHECK(opposite.mesh != weave.mesh);
    p.origin_u_mm = 0;

    CHECK(row_shift(PatternId::quarter, 0, -1, 200) == 150);
    CHECK(row_shift(PatternId::zigzag, 0, -1, 200) == 66);
    CHECK(row_shift(PatternId::zigzag, 0, 2, 200) == 133);
    CHECK(row_shift(PatternId::zigzag, 0, 3, 200) == 66);
}
double area(const PatternGeometry& f) {
    double total = 0;
    for (auto [i, j, k] : f.mesh.triangles) {
        auto a = f.mesh.vertices[i], b = f.mesh.vertices[j], c = f.mesh.vertices[k];
        if (a.z > 0 && b.z > 0 && c.z > 0)
            total += ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)) / 2;
    }
    return total;
}
// Separating axis test on uncut placement polygons, independent of the clipper.
bool separated(const Ring& a, const Ring& b) {
    auto prev = a.back();
    for (auto p : a) {
        bool outside = true;
        for (auto q : b)
            if ((p.x - prev.x) * (q.y - prev.y) - (p.y - prev.y) * (q.x - prev.x) > 1e-8)
                outside = false;
        if (outside)
            return true;
        prev = p;
    }
    return false;
}
void polygon() {
    for (int id = 8; id <= 19; ++id) {
        std::vector<Ring> placed;
        CHECK(polygon_layout({PatternId(id), 0, 240, 75, 7, -13, 47}, {{-10, -20}, {105, 93}},
                             -17.25, [&](const Ring& panel, PanelKey) {
                                 for (const auto& other : placed)
                                     CHECK(separated(panel, other) || separated(other, panel));
                                 placed.push_back(panel);
                                 return true;
                             }));
        CHECK(placed.size() > 8);
    }
    PanelPattern split{32, 80, 5, 2};
    split.minimum_cut_mm = 10;
    // Endpoints of the sloped hole leave the middle board split into two strips.
    Boundary cut{room.front(), {{20, 5}, {80, 5}, {80, 35}, {20, 36}}};
    const auto pieces = std::get<PatternGeometry>(generate_pattern(cut, split));
    CHECK(pieces.discarded_pieces == 1 && pieces.occupied_tiles == 3);
    verify(pieces, 96 * 80 - 56 * 30.5 - 32 * 5);

    Boundary concave{{{0, 0}, {100, 0}, {100, 80}, {50, 50}, {0, 80}},
                     {{20, 20}, {40, 20}, {30, 40}}};
    auto f = std::get<PatternGeometry>(generate_pattern(concave, single));
    verify(f, 6300);
    std::reverse(concave[0].begin(), concave[0].end());
    std::swap(concave[0], concave[1]);
    CHECK(std::get<PatternGeometry>(generate_pattern(concave, single)).mesh == f.mesh);
    verify(std::get<PatternGeometry>(generate_pattern({{{0, 0}, {30, 40}, {80, 0}}}, single)),
           1600);
    CHECK(std::get<Error>(generate_pattern({{{0, 0}, {40, 40}, {40, 0}, {0, 40}}})) ==
          Error::intersection);
    CHECK(std::get<Error>(generate_pattern({room.front(), {{50, 10}, {90, 20}, {100, 30}}})) ==
          Error::intersection);
    PanelPattern g{18, 8, 5, 1, false, 2, -3};
    for (int id = 0; id < 20; ++id) {
        g.distribution.pattern = PatternId(id);
        for (double angle : {0., 15.5, -32., 45., 90., 177.25}) {
            g.angle_degrees = angle;
            auto result = generate_pattern(concave, g);
            if (!std::holds_alternative<PatternGeometry>(result))
                std::cerr << "Pattern " << id << " angle " << angle << " failed\n";
            CHECK(std::holds_alternative<PatternGeometry>(result));
            auto& panels = std::get<PatternGeometry>(result);
            const double measured = area(panels);
            CHECK(measured > 2000 && measured < 6300);
            verify(panels, measured);
            g.angle_degrees += 360;
            CHECK(std::get<PatternGeometry>(generate_pattern(concave, g)).mesh == panels.mesh);
        }
    }
    g.angle_degrees = NAN;
    CHECK(std::get<PatternError>(generate_pattern(room, g)) == PatternError::invalid_dimensions);
    g.angle_degrees = 12;
    CHECK(std::get<PatternError>(generate_pattern(room, g, 1)) == PatternError::budget);
    g.distribution.pattern = PatternId::diagonal;
    auto diagonal = std::get<PatternGeometry>(generate_pattern(room, g));
    g.angle_degrees += 45;
    g.distribution.pattern = PatternId::aligned;
    CHECK(std::get<PatternGeometry>(generate_pattern(room, g)).mesh == diagonal.mesh);
    // A large footprint averages the narrow joint losses and catches
    // duplicated or missing courses independent of triangle winding.
    for (int id = 8; id < 20; ++id) {
        g.distribution.pattern = PatternId(id);
        g.width_mm = 60;
        g.depth_mm = 20;
        g.gap_mm = 0.1;
        auto full = std::get<PatternGeometry>(generate_pattern({rect(-200, -200, 400, 400)}, g));
        CHECK(area(full) > (id >= 18 ? 156000 : 157000) && area(full) < 160000);
    }
}
// Independent closed-solid check, including collapsed silhouette edges and vertical cuts.
double solid(const PatternGeometry& f) {
    CHECK(valid_triangles(f.mesh));
    CHECK(f.visible.size() == f.mesh.triangles.size());
    std::map<std::pair<unsigned, unsigned>, int> edges;
    double sum = 0;
    for (std::size_t i = 0; i < f.mesh.triangles.size(); ++i) {
        auto tri = f.mesh.triangles[i];
        for (unsigned j = 0; j < 3; ++j)
            CHECK(
                edges.emplace(std::pair{tri[j], tri[(j + 1) % 3]}, (f.visible[i] >> j) & 1).second);
        const auto& v = f.mesh.vertices;
        auto a = v[tri[0]], b = v[tri[1]], c = v[tri[2]];
        sum += a.x * (b.y * c.z - b.z * c.y) + a.y * (b.z * c.x - b.x * c.z) +
               a.z * (b.x * c.y - b.y * c.x);
    }
    for (auto [edge, flag] : edges)
        CHECK(edges.contains({edge.second, edge.first}) &&
              edges.at({edge.second, edge.first}) == flag);
    CHECK(sum > 0);
    return sum / 6;
}
void openings() {
    auto g = single;
    auto& o = g.openings;
    o.cuts = {{CutKind::door, 10, 0, 20, 45, {}}, {CutKind::window, 45, 20, 25, 30, {}}};
    verify(std::get<PatternGeometry>(generate_pattern(room, g)), 8000 - 900 - 750);
    o.border = 2;
    o.clearance = 1;
    verify(std::get<PatternGeometry>(generate_pattern(room, g)), 96 * 76 - 22 * 44 - 27 * 32);
    auto reversed = room;
    std::reverse(reversed.front().begin(), reversed.front().end());
    verify(std::get<PatternGeometry>(generate_pattern(reversed, g)), 96 * 76 - 22 * 44 - 27 * 32);
    o.clearance = 0;
    o.border = 0;
    o.cuts.push_back({CutKind::spline, 78, 10, 1, 1, {{-1, 2}, {9, 2}, {4, 12}}});
    CHECK(std::abs(solid(std::get<PatternGeometry>(generate_pattern(room, g))) - 6300 * 5) < 1e-5);
    auto invalid = [&] {
        return std::get<PatternError>(generate_pattern(room, g)) == PatternError::invalid_openings;
    };
    o.cuts.back().u = 50;
    o.cuts.back().v = 25;
    CHECK(invalid());
    o.cuts.pop_back();
    o.cuts[0].u = 0;
    CHECK(invalid());
    o.cuts[0].u = 10;
    o.border = 41;
    CHECK(invalid());
    o.border = 0;
    o.clearance = -1;
    CHECK(invalid());
    o.clearance = 0;
    o.cuts.resize(17);
    CHECK(invalid());
    o.cuts.clear();
    o.clearance = 2;
    verify(std::get<PatternGeometry>(generate_pattern({rect(20, 20, 10, 20), room.front()}, g)),
           8000 - 14 * 24);
    o.clearance = 0;
    o.cuts = {{CutKind::spline, 15, 12, 1, 1, {{0, 0}, {10, 10}, {0, 10}, {10, 0}}}};
    CHECK(invalid());
    o.cuts[0].profile.resize(max_points);
    CHECK(invalid());
    o.cuts = {{CutKind::window, 100, 10, 1, 1, {}}};
    CHECK(invalid());
    o.cuts = {{CutKind::door, 60, 0, 10, 15, {}}, {CutKind::door, 10, 0, 10, 20, {}}};
    verify(std::get<PatternGeometry>(generate_pattern(room, g)), 8000 - 150 - 200);
    CHECK(std::get<PatternError>(generate_pattern(room, g, 1)) == PatternError::budget);
    o.cuts = {{CutKind::window, 35, 20, 30, 30, {}}};
    g.path.enabled = true;
    g.path.height = 80;
    auto bent = std::get<PatternGeometry>(generate_pattern({{{0, 0}, {50, 0}, {50, 50}}}, g));
    CHECK(std::abs(solid(bent) - 7100 * 5) < 1e-4);
    CHECK(bent.mesh.vertices ==
          std::get<PatternGeometry>(generate_pattern({{{0, 0}, {50, 0}, {50, 50}}}, g))
              .mesh.vertices);
}
void continuity_tests() {
    auto stepped = single;
    Boundary wallOutline{{{0, 0}, {50, 0}, {50, 10}, {75, 10}, {100, 10}, {100, 80}, {0, 80}}};
    stepped.openings.cuts = {{CutKind::door, 60, 0, 30, 45, {}}};
    verify(std::get<PatternGeometry>(generate_pattern(wallOutline, stepped)), 7500 - 30 * 35);
    std::reverse(wallOutline.front().begin(), wallOutline.front().end());
    verify(std::get<PatternGeometry>(generate_pattern(wallOutline, stepped)), 7500 - 30 * 35);
    stepped.openings.cuts.front().u = 40;
    CHECK(std::get<PatternError>(generate_pattern(wallOutline, stepped)) ==
          PatternError::invalid_openings);
    // A 400 mm closed loop has 398 mm of developed wall and a 2 mm seam.
    auto g = single;
    g.width_mm = 500;
    g.path.enabled = g.path.closed = true;
    g.path.height = 80;
    Boundary loop{rect(0, 0, 100, 100)};
    auto checkWall = [&](double area, bool sloped = false) {
        auto boundary = std::get<Boundary>(cut_openings({rect(0, 0, 398, 80)}, g.openings, 2));
        CHECK(boundary.size() == 1);
        auto prev = boundary.front().back();
        double twice = 0;
        for (auto p : boundary.front()) {
            twice += prev.x * p.y - prev.y * p.x;
            prev = p;
        }
        CHECK(std::abs(std::abs(twice) * .5 - area) < 1e-6);
        double firstVolume = 0;
        for (double seam : {0., 12.5, 25., 100.}) {
            g.path.seam = seam;
            auto result = generate_pattern(loop, g);
            CHECK(std::holds_alternative<PatternGeometry>(result));
            auto volume = solid(std::get<PatternGeometry>(result));
            // The sloping head becomes a nonplanar quad at a miter. Check the
            // exact area before sweep and rotational invariance afterwards.
            if (!sloped)
                CHECK(std::abs(volume - area * 5) < 1e-5);
            if (firstVolume)
                CHECK(std::abs(volume - firstVolume) < 1e-5);
            firstVolume = volume;
        }
    };
    auto& cuts = g.openings.cuts;
    cuts = {{CutKind::window, 380, 20, 45, 30, {}}};
    checkWall(398 * 80 - 43 * 30);
    cuts[0].kind = CutKind::door;
    checkWall(398 * 80 - 43 * 30);
    cuts[0] = {CutKind::spline, 380, 20, 1, 1, rect(0, 0, 45, 30)};
    checkWall(398 * 80 - 43 * 30);
    g.openings.border = 2;
    g.openings.clearance = 1;
    checkWall(394 * 76 - 41 * 32);
    // Two smaller openings may wrap at different heights without sharing a notch.
    g.openings.border = 0;
    g.openings.clearance = 0;
    cuts = {{CutKind::window, 380, 5, 45, 15, {}}, {CutKind::window, 390, 30, 22, 20, {}}};
    checkWall(398 * 80 - 43 * 15 - 20 * 20);
    cuts = {{CutKind::spline, 380, 10, 1, 1, {{0, 0}, {40, 0}, {40, 40}, {0, 20}}}};
    // The 2 mm joint takes out a trapezoid of heights 29 and 30.
    checkWall(398 * 80 - 1200 + 59, true);
    std::reverse(cuts.front().profile.begin(), cuts.front().profile.end());
    checkWall(398 * 80 - 1200 + 59, true);
    cuts = {{CutKind::window, 380, 20, 45, 30, {}}};
    cuts.push_back({CutKind::window, 10, 25, 10, 20, {}});
    auto invalid = [&] {
        CHECK(std::get<PatternError>(generate_pattern(loop, g)) == PatternError::invalid_openings);
    };
    invalid();
    cuts = {{CutKind::door, 375, 0, 400, 40, {}}};
    invalid();
    cuts = {{CutKind::window, 380, 20, 45, 30, {}}};
    g.path.closed = false;
    invalid();

    // Vertical seed, two folds, two UV channels and one uninterrupted panel.
    TargetMesh target{{{{0, 0, 0},
                        {0, 50, 0},
                        {50, 50, 0},
                        {50, 100, 0},
                        {0, 0, 80},
                        {0, 50, 80},
                        {50, 50, 80},
                        {50, 100, 80}},
                       {{0, 1, 5}, {0, 5, 4}, {1, 2, 6}, {1, 6, 5}, {2, 3, 7}, {2, 7, 6}}},
                      {}};
    PanelPattern sheet{150, 80, 5, 2};
    sheet.surface.maps[0] = {Mapping::continuous, {50, 20, 0}};
    sheet.surface.weighted = true;
    sheet.surface.palette[0] = {4, 1};
    sheet.surface.maps[3].mode = Mapping::panel;
    ConformSettings cfg;
    cfg.preserve = cfg.deform = true;
    cfg.subdivisions = 2;
    ProjectionReport report;
    std::shared_ptr<ProjectionCache> cache;
    auto render = [&] {
        return conform({}, sheet, target, cfg, report, 64u << 20, nullptr, &cache);
    };
    auto wall = render();
    CHECK(std::holds_alternative<PatternGeometry>(wall));
    auto& part = std::get<PatternGeometry>(wall);
    CHECK(report.placed == 1 && solid(part) > 0 && part.surfaces.size() == 1);
    for (int channel : {0, 3})
        CHECK(part.surfaces[0].map(channel).triangles.size() == part.mesh.triangles.size());
    CHECK(std::get<PatternGeometry>(render()).mesh == part.mesh && report.reused);

    // A centered sample on a 3:4 ridge must lie on both offset planes.
    target = {{{{0, 0, 0}, {50, 0, 37.5}, {100, 0, 0}, {0, 80, 0}, {50, 80, 37.5}, {100, 80, 0}},
               {{0, 1, 4}, {0, 4, 3}, {1, 2, 5}, {1, 5, 4}}},
              {}};
    sheet.width_mm = 125;
    auto roof = std::get<PatternGeometry>(render());
    CHECK(solid(roof) > 0);
    bool crest = false;
    for (auto p : roof.mesh.vertices)
        if (std::abs(p.x - 50) < 1e-6 && std::abs(p.z - 43.75) < 1e-6)
            crest = true;
    CHECK(crest);
    // No subdivision sample lies at this 37.5 mm station.
    auto original = target;
    cfg.subdivisions = 0;
    // A near foldback exceeds the 4x miter cap. Count the vertices that
    // fall back to a source face and report error against the opposite skin.
    cfg.diagnostics = true;
    target.mesh.vertices[1] = {50, 0, 0};
    target.mesh.vertices[4] = {50, 80, 0};
    target.mesh.vertices[2] = {0, 0, 1};
    target.mesh.vertices[5] = {0, 80, 1};
    CHECK(std::holds_alternative<PatternGeometry>(render()));
    CHECK(!report.problem_folds.empty());
    cfg.diagnostics = false;
    CHECK(report.corner_fallbacks > 0 && report.corner_samples == report.corner_fallbacks &&
          report.max_corner_error_mm > 9.9);
    target.mesh.vertices[1] = {30, 0, 22.5};
    target.mesh.vertices[4] = {30, 80, 22.5};
    target.mesh.vertices[2] = {100, 0, -30};
    target.mesh.vertices[5] = {100, 80, -30};
    auto cut = std::get<PatternGeometry>(render());
    CHECK(solid(cut) > 0 && cut.mesh.triangles.size() > 12);
    bool ridge = false;
    for (auto tri : cut.mesh.triangles) {
        double lo = 1e30, hi = -lo;
        for (auto id : tri) {
            auto v = cut.mesh.vertices[id];
            lo = std::min(lo, v.x);
            hi = std::max(hi, v.x);
            if (std::abs(v.x - 30) < 1e-6 && std::abs(v.z - 28.75) < 1e-6)
                ridge = true;
        }
        CHECK(lo >= 30 - 1e-6 || hi <= 30 + 1e-6);
    }
    CHECK(ridge);
    auto& data = cut.surfaces.front();
    CHECK(data.materials.size() == cut.mesh.triangles.size());
    bool interpolated = false;
    for (size_t i = 0; i < data.materials.size(); ++i) {
        CHECK(data.materials[i] == 3);
        for (int j = 0; j < 3; ++j) {
            auto v = cut.mesh.vertices.at(cut.mesh.triangles.at(i)[j]);
            auto uv = data.uv.vertices.at(data.uv.triangles.at(i)[j]);
            if (std::abs(v.x - 30) < 1e-6 && std::abs(v.z - 28.75) < 1e-6 &&
                std::abs(uv.x - .75) < 1e-8 && std::abs(uv.y - v.y / 20) < 1e-8)
                interpolated = true;
        }
    }
    CHECK(interpolated);
    for (int ch : {0, 3}) {
        auto& map = cut.surfaces.at(0).map(ch);
        CHECK(map.triangles.size() == cut.mesh.triangles.size());
        for (auto t : map.triangles)
            for (auto v : t)
                CHECK(v < map.vertices.size());
    }
    // A sloping second plane follows a diagonal line in the flat chart.
    // Rotate the horizontal seed by a 3:4 turn, then undo that turn when
    // measuring the raised ridge in the output.
    for (auto& v : target.mesh.vertices) {
        bool slope = v.x > 30;
        double x = slope ? 107.5 : (v.x > 0 ? 37.5 : 0);
        v = {.8 * x - .6 * v.y, .6 * x + .8 * v.y, slope ? -52.5 : 0};
    }
    auto diagonal = std::get<PatternGeometry>(render());
    CHECK(solid(diagonal) > 0);
    bool raised = false;
    for (auto v : diagonal.mesh.vertices)
        if (std::abs(.8 * v.x + .6 * v.y - (37.5 + 5. / 3)) < 1e-6 && std::abs(v.z - 5) < 1e-6)
            raised = true;
    CHECK(raised);
    CHECK(std::get<PatternGeometry>(render()).mesh == diagonal.mesh && report.reused);
    // Orthogonal planes meet at the origin, with distinct boundary rays.
    target = {{{{0, 0, 0}, {80, 0, 0}, {0, 80, 0}, {0, 0, 80}, {60, 0, 40}},
               {{0, 1, 2}, {0, 2, 3}, {0, 3, 4}}},
              {}};
    auto corner = std::get<PatternGeometry>(render());
    CHECK(report.corner_samples > 0 && report.corner_fallbacks == 0 &&
          report.max_corner_error_mm < 1e-6);
    CHECK(std::any_of(corner.mesh.vertices.begin(), corner.mesh.vertices.end(), [](auto v) {
        return std::abs(v.x - 5) < 1e-6 && std::abs(v.y - 5) < 1e-6 && std::abs(v.z - 5) < 1e-6;
    }));
    cfg.subdivisions = 0;
    target.mesh.vertices.push_back({60, -40, 40});
    target.mesh.triangles.push_back({0, 4, 5});
    auto four = std::get<PatternGeometry>(render());
    CHECK(solid(four) > 0);
    CHECK(report.corner_samples > 0 && report.corner_fallbacks == 0 &&
          report.max_corner_error_mm > 1);
    CHECK(std::any_of(four.mesh.vertices.begin(), four.mesh.vertices.end(), [](auto v) {
        double nx = 2 / std::sqrt(13.), nz = -3 / std::sqrt(13.), r = (1 - nx - nz) / 2;
        return std::abs(v.x - 5 * (1 + r * nx)) < 1e-6 && std::abs(v.y - 5) < 1e-6 &&
               std::abs(v.z - 5 * (1 + r * nz)) < 1e-6;
    }));
    // Two tabs on one sheet. Only the upper tab folds along X=40.
    // The extension of the fold across the lower tab must leave its topology alone.
    target = {
        {{{0, 0, 0},
          {40, 0, 0},
          {40, 20, 0},
          {40, 40, 0},
          {40, 80, 0},
          {0, 80, 0},
          {80, 0, 0},
          {80, 20, 0},
          {80, 40, 0},
          {80, 80, 0}},
         {{0, 1, 2}, {0, 2, 3}, {0, 3, 4}, {0, 4, 5}, {1, 6, 7}, {1, 7, 2}, {3, 8, 9}, {3, 9, 4}}},
        {}};
    auto lower = [](const PatternGeometry& geometryResult) {
        std::vector<std::array<int, 3>> result;
        for (auto v : geometryResult.mesh.vertices)
            if (v.y < 19.999)
                result.push_back({int(std::round(v.x * 100)), int(std::round(v.y * 100)),
                                  int(std::round(v.z * 100))});
        std::sort(result.begin(), result.end());
        return result;
    };
    auto reference = lower(std::get<PatternGeometry>(render()));
    target.mesh.vertices[8] = {40, 40, 40};
    target.mesh.vertices[9] = {40, 80, 40};
    auto tab = std::get<PatternGeometry>(render());
    CHECK(!reference.empty() && lower(tab) == reference && solid(tab) > 0);
    cfg.subdivisions = 2;
    target = original;
    // The same developed sheet with the fold removed must have exactly the
    // same UV vertices and triangle indices, even on the raised side faces.
    target = {{{{0, 0, 0}, {62.5, 0, 0}, {125, 0, 0}, {0, 80, 0}, {62.5, 80, 0}, {125, 80, 0}},
               {{0, 1, 4}, {0, 4, 3}, {1, 2, 5}, {1, 5, 4}}},
              {}};
    auto flat = std::get<PatternGeometry>(render());
    CHECK(flat.mesh != roof.mesh && flat.surfaces.size() == 1);
    for (int channel : {0, 3})
        CHECK(flat.surfaces.front().map(channel) == roof.surfaces.front().map(channel));
    auto saved = cache;
    target = {{{{0, 0, 0}, {100, 0, 0}, {0, 100, 0}, {10, 10, 10}, {20, 10, 10}, {10, 20, 10}},
               {{0, 1, 2}, {3, 4, 5}}},
              {}};
    CHECK(std::get<PatternError>(render()) == PatternError::invalid_target);
    CHECK(report.overlap_a == 1 && report.overlap_b == 2 && cache == saved);
    target.selected = {1, 0};
    cfg.selected = true;
    CHECK(std::holds_alternative<PatternGeometry>(render()) && !report.overlap_a);
}
void direct_tests() {
    TargetMesh t{{{{0, 0, 0}, {100, 0, 0}, {100, 80, 0}, {0, 80, 0}}, {{0, 1, 2}, {0, 2, 3}}},
                 {1, 0}};
    ConformSettings p;
    ProjectionReport r;
    std::shared_ptr<ProjectionCache> cache;
    auto g = single;
    g.width_mm = 150;
    g.depth_mm = 110;
    p.selected = true;
    p.deform = true;
    p.adaptive = true;
    p.diagnostics = true;
    p.subdivisions = 3;
    auto run = [&](Boundary domain = Boundary{}) {
        auto result = conform(domain, g, t, p, r, 64 * 1024 * 1024, nullptr, &cache);
        CHECK(std::holds_alternative<PatternGeometry>(result));
        return std::get<PatternGeometry>(std::move(result));
    };
    auto near = [](double a, double b) { return std::abs(a - b) < .001; };
    auto tri = run();
    CHECK(near(solid(tri), 20000) && r.placed == 1 && r.marks.size() == 1 && !r.reused &&
          !r.refined);
    CHECK(run().mesh == tri.mesh && r.reused);
    auto previous = cache;
    Execution exec;
    Inspection monitor;
    monitor.execution = &exec;
    int checks = 0;
    exec.poll = [&] { return ++checks == 2; };
    t.selected[1] = 1;
    CHECK(std::get<PatternError>(conform({}, g, t, p, r, 64000000, &monitor, &cache)) ==
          PatternError::cancelled);
    CHECK(cache == previous);
    t.selected[1] = 0;
    p.exact = true;
    CHECK(near(solid(run({rect(0, 0, 50, 80)})), 5000));
    t.selected[1] = 1;
    CHECK(near(solid(run()), 40000) && !r.reused);
    auto planarTarget = t;
    t.mesh.vertices.push_back({50, 40, 30});
    t.mesh.triangles = {{0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}};
    t.selected = {1, 1, 1, 1};
    p.align = false;
    p.tolerance = .05;
    CHECK(solid(run()) > 0 && r.refined == 1 && !r.reused);
    p.tolerance = 100;
    CHECK(solid(run()) > 0 && r.refined == 0 && r.reused);
    p.preserve = true;
    CHECK(std::get<PatternError>(conform({}, g, t, p, r)) == PatternError::invalid_target);
    t = planarTarget;
    t.mesh.vertices[1].z = t.mesh.vertices[2].z = 30;
    p.align = true;
    g.width_mm = 50;
    auto slope = run();
    CHECK(r.placed == 3);
    std::vector<double> stations;
    for (auto v : slope.mesh.vertices)
        stations.push_back((v.x + .3 * v.z) / std::sqrt(1.09));
    std::sort(stations.begin(), stations.end());
    stations.erase(std::unique(stations.begin(), stations.end(), near), stations.end());
    CHECK(stations.size() == 6 && near(stations[1], 50) && near(stations[2] - stations[1], 2));
    // Two 62.5 mm legs. The 2 mm developed joint straddles the crest.
    t = {{{{0, 0, 0}, {50, 0, 37.5}, {100, 0, 0}, {0, 80, 0}, {50, 80, 37.5}, {100, 80, 0}},
          {{0, 1, 4}, {0, 4, 3}, {1, 2, 5}, {1, 5, 4}}},
         {1, 1, 1, 1}};
    g.width_mm = 61.5;
    auto roof = run();
    CHECK(r.placed == 2 && near(solid(roof), 2 * 61.5 * 80 * 5));
    double left = 0, right = 100;
    for (auto v : roof.mesh.vertices) {
        if (!near(v.z, 36.9))
            continue;
        if (v.x < 50)
            left = std::max(left, v.x);
        else
            right = std::min(right, v.x);
    }
    CHECK(near((right - left) / .8, 2));
    p.preserve = false;
    p.align = false;
    t = {};
    for (double y : {0., 20., 60., 80.})
        for (double x : {0., 20., 80., 100.})
            t.mesh.vertices.push_back({x, y, 0});
    for (unsigned j = 0; j < 3; ++j)
        for (unsigned i = 0; i < 3; ++i) {
            unsigned a = 4 * j + i;
            t.mesh.triangles.insert(t.mesh.triangles.end(), {{a, a + 1, a + 5}, {a, a + 5, a + 4}});
            auto keep = std::uint8_t(i != 1 || j != 1);
            t.selected.insert(t.selected.end(), {keep, keep});
        }
    g.width_mm = 150;
    auto hole = run();
    CHECK(near(solid(hole), 28000));
    std::fill(t.selected.begin(), t.selected.end(), std::uint8_t(0));
    t.selected[0] = t.selected[1] = t.selected[16] = t.selected[17] = 1;
    CHECK(near(solid(run()), 4000));
    t.mesh.triangles.push_back(t.mesh.triangles[0]);
    t.selected.push_back(1);
    CHECK(std::get<PatternError>(conform({}, g, t, p, r)) == PatternError::invalid_target);
    t.mesh.triangles.pop_back();
    t.selected.pop_back();
    p.exact = false;
    CHECK(std::get<PatternError>(conform(room, g, t, p, r)) == PatternError::no_projection);
    CHECK(r.marks.size() == 1 && r.marks[0].state == Coverage::missed);
    auto badMask = single;
    badMask.clip_after = true;
    badMask.projection_mask.emplace_back();
    CHECK(std::get<PatternError>(generate_pattern(room, badMask)) == PatternError::invalid_target);
    badMask.projection_mask = {{{0, 0}, {1, 0}, {0, 1e30}}};
    CHECK(std::get<PatternError>(generate_pattern(room, badMask)) == PatternError::invalid_target);
    // Compare the intersection of two sloping edges with its integral.
    // The target rises from zero, the layout falls to zero. Their crossing
    // must create a sweep column even when neither input has a knot there.
    p.exact = true;
    for (int i = 1; i <= 64; ++i) {
        double width = 96;
        double rise = 15.125 + i;
        double fall = 90. - i;
        t = {{{{0, 0, 0}, {width, 0, 0}, {width, rise, 0}}, {{0, 1, 2}}}, {1}};
        if (i % 2)
            std::swap(t.mesh.triangles[0][0], t.mesh.triangles[0][1]);
        Boundary layout{{{0, 0}, {width, 0}, {0, fall}}};
        auto intersection = run(layout);
        double expected = width * rise * fall / (2 * (rise + fall));
        verify(intersection, expected);
    }
}
void projection_tests() {
    TargetMesh t{{{{0, 0, 10}, {100, 0, 60}, {100, 80, 60}, {0, 80, 10}}, {{0, 1, 2}, {0, 3, 2}}},
                 {1, 0}};
    ConformSettings p;
    ProjectionReport r;
    auto g = single;
    auto run = [&]() {
        auto result = conform(room, g, t, p, r);
        CHECK(std::holds_alternative<PatternGeometry>(result));
        return std::get<PatternGeometry>(std::move(result));
    };
    auto rigid = run();
    CHECK(r.placed == 1 && r.faces == 2 && r.multiple == 0);
    CHECK(std::abs(solid(rigid) - 40000) < 1e-5);
    for (auto v : rigid.mesh.vertices) {
        auto depth = (v.z - 10 - .5 * v.x) / std::sqrt(1.25);
        CHECK(std::abs(depth) < 1e-6 || std::abs(depth - 5) < 1e-6);
    }
    p.deform = true;
    p.offset = 2;
    g.surface.maps[3].mode = Mapping::continuous;
    g.surface.weighted = true;
    g.surface.palette[0] = {8, 1};
    g.edges.smooth = g.edges.explicit_normals = true;
    auto bent = run();
    CHECK(bent.mesh.triangles.size() == 48 && bent.normals.size() == 48 &&
          bent.visible.size() == 48);
    CHECK(bent.surfaces.size() == 1 && bent.surfaces[0].map(3).triangles.size() == 48);
    CHECK(bent.surfaces[0].materials == std::vector<std::uint16_t>(48, 7));
    CHECK(std::abs(solid(bent) - 40000 * std::sqrt(1.25)) < 1e-4);
    CHECK(bent.mesh == run().mesh);
    p.align = false;
    CHECK(std::abs(solid(run()) - 40000) < 1e-5);
    p.selected = true;
    CHECK(std::get<PatternError>(conform(room, g, t, p, r)) == PatternError::no_projection &&
          r.missed == 1);
    g.width_mm = 49;
    g.depth_mm = 39;
    p.deform = false;
    auto subset = run();
    CHECK(r.placed > 0 && r.missed > 0 && r.placed + r.missed == 4);
    CHECK(subset.surfaces.size() == r.placed);
    p.distance = 1;
    CHECK(std::get<PatternError>(conform(room, g, t, p, r)) == PatternError::no_projection &&
          r.distant > 0);
    p = {};
    t.mesh.vertices.insert(t.mesh.vertices.end(),
                           {{0, 0, -5}, {100, 0, -5}, {100, 80, -5}, {0, 80, -5}});
    t.mesh.triangles.insert(t.mesh.triangles.end(), {{4, 5, 6}, {4, 6, 7}, {0, 4, 5}});
    auto near = run();
    CHECK(r.ignored == 1 && r.multiple == 4);
    for (auto v : near.mesh.vertices)
        CHECK(v.z <= 1e-6 && v.z >= -5.00001);
    p.subdivisions = 4;
    CHECK(std::get<PatternError>(conform(room, g, t, p, r)) == PatternError::invalid_target);
    p = {};
    CHECK(std::get<PatternError>(conform(room, g, t, p, r, 1)) == PatternError::budget);
    t.mesh.triangles.front()[0] = 99;
    CHECK(std::get<PatternError>(conform(room, g, t, p, r)) == PatternError::invalid_target);

    // Curved strip with more than one BVH level, a crest inside a single panel,
    // a UV seam and multiple refinement levels.
    t = {};
    for (unsigned i = 0; i <= 16; ++i) {
        double x = i * 6.25, z = 10 - .004 * (x - 50) * (x - 50);
        t.mesh.vertices.push_back({x, 0, z});
        t.mesh.vertices.push_back({x, 80, z});
        if (i) {
            auto a = 2 * i - 2;
            t.mesh.triangles.push_back({a, a + 2, a + 3});
            t.mesh.triangles.push_back({a, a + 3, a + 1});
        }
    }
    g = single;
    g.surface.maps[0].mode = Mapping::panel;
    p.deform = true;
    p.subdivisions = 3;
    p.align = false;
    Inspection trace;
    auto projected = conform(room, g, t, p, r, 64 * 1024 * 1024, &trace);
    CHECK(std::holds_alternative<PatternGeometry>(projected));
    auto& arch = std::get<PatternGeometry>(projected);
    CHECK(r.faces == 32 && r.placed == 1 && r.multiple == 0);
    CHECK(trace.probes.size() == 1 && trace.probes[0].end == 768);
    CHECK(arch.surfaces.front().uv.triangles.size() == 768);
    CHECK(arch.mesh == run().mesh);
    CHECK(std::abs(solid(arch) - 40000) < 1e-4);
    double top = 0;
    for (auto v : arch.mesh.vertices)
        top = std::max(top, v.z);
    CHECK(std::abs(top - 15) < 1e-6);
    p.align = true;
    auto aligned = run();
    CHECK(aligned.mesh != arch.mesh && solid(aligned) > 0);
    p.smooth = false;
    CHECK(run().mesh != aligned.mesh);
    p.selected = true;
    t.selected.resize(32);
    CHECK(std::get<PatternError>(conform(room, g, t, p, r)) == PatternError::invalid_target &&
          r.faces == 0);
    g.path.enabled = true;
    p.selected = false;
    CHECK(std::get<PatternError>(conform(room, g, t, p, r)) == PatternError::invalid_target);
}
void bending() {
    Boundary elbow{{{0, 0}, {50, 0}, {50, 50}}};
    auto g = single;
    g.path.enabled = true;
    g.path.height = 80;
    auto run = [&](const Boundary& path) {
        auto result = generate_pattern(path, g);
        CHECK(std::holds_alternative<PatternGeometry>(result));
        auto output = std::get<PatternGeometry>(std::move(result));
        CHECK(solid(output) > 0);
        return output;
    };
    auto near = [](double a, double b) { return std::abs(a - b) < 1e-5; };
    Ring curve{{0, 0}};
    CHECK(append_cubic(curve, {0, 55.228}, {44.772, 100}, {100, 100}, .2));
    auto arc = run({curve});
    g.path.bend = Bend::rigid;
    auto flat = run({curve});
    CHECK(flat.mesh.triangles.size() < arc.mesh.triangles.size());
    CHECK(near(solid(flat), 80 * 5 * (std::round(arc.path_length * 10) / 10 - 2)));
    g.path.bend = Bend::chord;
    auto chord = run({curve});
    CHECK(solid(chord) < solid(flat) && near(solid(chord), solid(run({curve}))));
    g.path.bend = Bend::flexible;
    auto flex = run(elbow);
    CHECK(flex.mesh.triangles.size() > 12);
    g.path.bend = Bend::rigid;
    auto rigid = run(elbow);
    CHECK(rigid.mesh.triangles.size() == 12 && near(solid(rigid), 40000));
    g.path.bend = Bend::chord;
    auto fitted = run(elbow);
    CHECK(fitted.mesh.triangles.size() == 12 && near(solid(fitted), 40000 / std::sqrt(2.)));
    g.path.split_corners = true;
    g.path.corner_gap = 4;
    auto split = run(elbow);
    CHECK(split.mesh.triangles.size() == 24);
    double trim = 2.5 + 2 * std::sqrt(2.);
    CHECK(near(solid(split), 2 * (50 - trim) * 80 * 5));
    // Closest inside corners of the two square-ended pieces.
    double distance = 1e30;
    for (auto a : split.mesh.vertices)
        for (auto b : split.mesh.vertices)
            if (a.x < 47 && b.x >= 47)
                distance = std::min(distance, std::hypot(a.x - b.x, a.y - b.y));
    CHECK(near(distance, 4));
    // Both turn directions, acute and obtuse corners. Separate pieces by the
    // bisector plane and measure the closest vertices in the resulting mesh.
    for (auto mode : {Bend::rigid, Bend::chord})
        for (auto side : {Alignment::left, Alignment::center, Alignment::right})
            for (double dx : {-30., 30.})
                for (double dy : {-40., 40.}) {
                    g.path.bend = mode;
                    g.path.alignment = side;
                    g.path.offset = side == Alignment::left ? 1 : -1;
                    auto pieces = run({{{0, 0}, {50, 0}, {50 + dx, dy}}});
                    auto before = [&](Point p) { return (p.x - 50) * (50 + dx) + p.y * dy < 0; };
                    double gap = 1e30;
                    for (auto a : pieces.mesh.vertices)
                        for (auto b : pieces.mesh.vertices)
                            if (before(a) && !before(b))
                                gap = std::min(gap, std::hypot(a.x - b.x, a.y - b.y));
                    CHECK(near(gap, 4));
                }
    g.path.offset = 0;
    g.path.alignment = Alignment::center;
    g.path.bend = Bend::rigid;
    CHECK(near(solid(run(elbow)), solid(split)));
    g.path.reverse = true;
    CHECK(near(solid(run(elbow)), solid(split)));
    g.path.reverse = false;
    g.path.split_angle = 100;
    CHECK(run(elbow).mesh == rigid.mesh);
    g.path.split_angle = 35;
    g.path.bend = Bend::flexible;
    auto cut = run(elbow);
    CHECK(cut.mesh.triangles.size() == 24 && near(solid(cut), 96 * 80 * 5));
    g.path.corner_gap = 0;
    CHECK(near(solid(run(elbow)), 98 * 80 * 5));
    g.path.corner_gap = 4;
    g.openings.cuts = {{CutKind::window, 35, 20, 30, 30, {}}};
    g.path.bend = Bend::rigid;
    CHECK(near(solid(run(elbow)), solid(split) - (30 - 2 * trim) * 30 * 5));
    g.surface.maps[0].mode = Mapping::continuous;
    g.surface.weighted = true;
    g.surface.palette[0] = {5, 1};
    g.edges.smooth = g.edges.explicit_normals = true;
    auto detailed = run(elbow);
    CHECK(detailed.mesh == run(elbow).mesh);
    CHECK(detailed.normals.size() == detailed.mesh.triangles.size());
    CHECK(detailed.surfaces.size() == 1);
    CHECK(detailed.surfaces.front().uv.triangles.size() == detailed.mesh.triangles.size());
    for (auto id : detailed.surfaces.front().materials)
        CHECK(id == 4);
    g.openings = {};
    g.path.closed = true;
    Boundary loop{rect(0, 0, 50, 50)};
    g.width_mm = 220;
    for (double seam : {0., .5, 12.5, 50., 99.5, 100.}) {
        g.path.seam = seam;
        auto loopPattern = run(loop);
        CHECK(near(solid(loopPattern), (200 - 8 * trim - (seam == 12.5 ? 2 : 0)) * 80 * 5));
    }
    g.path.closed = false;
    g.path.split_angle = 0;
    CHECK(std::get<PatternError>(generate_pattern(elbow, g)) == PatternError::invalid_path);
    g.path.split_angle = 35;
    g.path.corner_gap = -1;
    CHECK(!g.path.valid());
    g.path.corner_gap = 0;
    g.path.bend = Bend(3);
    CHECK(!g.path.valid());
    g.path.bend = Bend::rigid;
    CHECK(std::get<PatternError>(generate_pattern(elbow, g, 1)) == PatternError::budget);
}
// Scrub a closed, non-circular wall through the seam in both directions. Keep
// the same execution object so stale swept pieces or UV charts are observable.
void seam_edits() {
    Boundary loop(1);
    for (int i = 0; i < 48; ++i) {
        double a = i * std::acos(-1.) / 24;
        loop.front().push_back({420 * std::cos(a), 285 * std::sin(a)});
    }
    auto g = single;
    g.path.enabled = g.path.closed = true;
    g.path.height = 160;
    g.edges.smooth = g.edges.explicit_normals = true;
    g.surface.maps[0].mode = Mapping::continuous;
    g.surface.maps[3].mode = Mapping::panel;
    g.openings.cuts = {{CutKind::window, 170, 30, 125, 95, {}}};
    Inspection trace;
    Execution run;
    trace.execution = &run;
    run.workers = 3;
    for (auto bend : {Bend::flexible, Bend::rigid, Bend::chord}) {
        g.path.bend = bend;
        for (bool reverse : {false, true}) {
            g.path.reverse = reverse;
            Mesh first;
            for (double seam : {0., .01, 24.999, 25., 25.001, 79.25, 99.99, 100., 0.}) {
                g.path.seam = seam;
                auto warm = generate_pattern(loop, g, 64u << 20, &trace);
                auto cold = generate_pattern(loop, g);
                CHECK(std::holds_alternative<PatternGeometry>(warm) &&
                      std::holds_alternative<PatternGeometry>(cold));
                auto& a = std::get<PatternGeometry>(warm);
                auto& b = std::get<PatternGeometry>(cold);
                CHECK(solid(a) > 0 && a.mesh == b.mesh && a.visible == b.visible &&
                      a.normals == b.normals && a.smoothing == b.smoothing &&
                      a.surfaces == b.surfaces && !a.surfaces.empty());
                for (size_t i = 0; i < a.surfaces.size(); ++i)
                    CHECK(a.surfaces[i].first_face == b.surfaces[i].first_face);
                if (first.vertices.empty())
                    first = a.mesh;
                else if (seam == 100 || seam == 0)
                    CHECK(first == a.mesh);
            }
        }
    }
    g.openings.cuts.front().u = -10;
    CHECK(std::holds_alternative<PatternError>(generate_pattern(loop, g, 64u << 20, &trace)));
    g.openings.cuts.front().u = 170;
    CHECK(std::get<PatternGeometry>(generate_pattern(loop, g, 64u << 20, &trace)).mesh ==
          std::get<PatternGeometry>(generate_pattern(loop, g)).mesh);
}
void paths() {
    auto g = single;
    g.path.enabled = true;
    g.path.height = 80;
    Boundary line{{{0, 0}, {100, 0}}};
    Inspection trace;
    trace.layer = 1;
    auto run = [&](const Boundary& path) {
        auto result = generate_pattern(path, g, 64 * 1024 * 1024, &trace);
        CHECK(std::holds_alternative<PatternGeometry>(result));
        auto output = std::get<PatternGeometry>(std::move(result));
        CHECK(solid(output) > 0);
        return output;
    };
    auto straight = run(line);
    CHECK(std::abs(solid(straight) - 40000) < 1e-6 && straight.path_length == 100);
    g.path.alignment = Alignment::left;
    for (auto v : run(line).mesh.vertices)
        CHECK(v.y >= 0 && v.y <= 5);
    g.path.reverse = true;
    auto reverse = run(line);
    for (auto v : reverse.mesh.vertices)
        CHECK(v.y >= -5 && v.y <= 0);
    g.path.alignment = Alignment::center;
    g.path.reverse = false;
    Boundary corner{{{0, 0}, {50, 0}, {50, 50}}};
    auto mitred = run(corner);
    CHECK(mitred.mesh.triangles.size() > 12 && mitred.occupied_tiles == 1);
    CHECK(std::abs(solid(mitred) - 40000) < 1e-6);
    g.path.radius = 20;
    g.path.join = Join::bevel;
    auto bevel = run(corner);
    g.path.join = Join::round;
    auto rounded = run(corner);
    CHECK(bevel.path_length < rounded.path_length && rounded.path_length < 100);
    CHECK(rounded.mesh == run(corner).mesh);
    Ring arc{{0, 0}};
    CHECK(append_cubic(arc, {0, 55.228}, {44.772, 100}, {100, 100}, .2));
    auto bent = run({arc});
    CHECK(bent.path_length > 156 && bent.path_length < 158);
    g.edges.profile = EdgeProfile::round;
    g.edges.width = 1;
    g.edges.smooth = g.edges.explicit_normals = true;
    g.surface.maps[0].mode = Mapping::continuous;
    g.surface.maps[3].mode = Mapping::panel;
    g.surface.weighted = true;
    g.surface.palette[0] = {8, 1};
    auto finished = run({arc});
    CHECK(finished.normals.size() == finished.mesh.triangles.size());
    std::size_t count = 0;
    for (auto& range : finished.surfaces) {
        CHECK(range.first_face == count);
        count += range.materials.size();
        CHECK(range.map(3).triangles.size() == range.materials.size());
        CHECK(range.uv.triangles.size() == range.materials.size());
        for (auto id : range.materials)
            CHECK(id == 7);
    }
    CHECK(count == finished.mesh.triangles.size());
    g.edges = {};
    g.surface = {};
    g.path.closed = true;
    g.path.join = Join::miter;
    g.width_mm = 18;
    g.depth_mm = 80;
    Boundary loop{rect(0, 0, 100, 100)};
    auto wall = run(loop);
    CHECK(wall.path_length == 400 && wall.occupied_tiles == 20);
    g.path.seam = 25;
    auto shifted = run(loop);
    CHECK(shifted.mesh != wall.mesh && std::abs(solid(shifted) - solid(wall)) < 1e-6);
    g.path.seam = 100;
    CHECK(run(loop).mesh == wall.mesh);
    g.path.seam = 0;
    auto& source = g.stack.rows.emplace_back();
    source.kind = SourceKind::pivot;
    source.guides = {{{0, 0, 40}, {0, 0, 40}}};
    source.radius = 20;
    run(loop);
    CHECK(std::abs(trace.probes.front().reading.weight - .5) < 1e-6);
    CHECK(std::abs(trace.probes.back().reading.weight - .5) < 1e-6);
    source.kind = SourceKind::spline;
    source.guides = {{{0, 10, 40}, {10, 0, 40}}};
    run(loop);
    CHECK(trace.probes.front().reading.weight > .999 && trace.probes.back().reading.weight > .999);
    CHECK(trace.probes[9].reading.weight == 0);
    source.selection = Selection::threshold;
    source.invert = true;
    source.low = 0;
    source.high = 80;
    run(loop);
    CHECK(trace.probes.front().reading.state == SampleState::rejected);
    source = {};
    source.kind = SourceKind::pivot;
    g.path.closed = false;
    source.radius = 150;
    source.guides = {{{0, 0, 40}, {0, 0, 40}}};
    run(corner);
    double developed = trace.probes.back().reading.weight;
    g.path.unwrapped = false;
    source.projection = Projection::xyz;
    run(corner);
    CHECK(trace.probes.back().reading.weight > developed);
    CHECK(std::get<PatternError>(generate_pattern(corner, g, 100)) == PatternError::budget);
    for (auto bad : {Ring{{0, 0}, {0, 0}}, Ring{{0, 0}, {80, 80}, {80, 0}, {0, 80}},
                     Ring{{0, 0}, {100, 0}, {1, 0}}, Ring{{0, 0}, {1, 0}, {1, 1}}})
        CHECK(std::get<PatternError>(generate_pattern({bad}, g)) == PatternError::invalid_path);
    g.stack.rows.clear();
    g.path.join = Join::miter;
    g.width_mm = 24;
    g.depth_mm = 12;
    g.angle_degrees = 19;
    g.surface.maps[0].mode = Mapping::continuous;
    for (int id = 0; id < 20; ++id) {
        g.distribution.pattern = PatternId(id);
        auto sample = run(corner);
        for (auto& range : sample.surfaces) {
            auto& uv = range.uv;
            for (auto t : uv.triangles) {
                auto a = uv.vertices.at(t[0]), b = uv.vertices.at(t[1]), c = uv.vertices.at(t[2]);
                CHECK((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0);
            }
        }
    }
    // A single panel spans the entire loop. Moving its joint must preserve the
    // volume of the centered strip, including joints inside a sampled fillet.
    g.distribution.pattern = PatternId::aligned;
    g.width_mm = 500;
    g.depth_mm = 80;
    g.angle_degrees = 0;
    g.path.closed = true;
    for (auto join : {Join::miter, Join::bevel, Join::round})
        for (bool reverseLoop : {false, true}) {
            g.path.join = join;
            g.path.reverse = reverseLoop;
            for (double seam : {0., .1, 13.25, 25., 48.731, 99.9, 100.}) {
                g.path.seam = seam;
                auto whole = run(loop);
                CHECK(whole.occupied_tiles == 1);
                CHECK(std::abs(solid(whole) - (whole.path_length - g.gap_mm) * 80 * 5) < 1e-5);
            }
        }
    g.path.seam = NAN;
    CHECK(!g.path.valid());
}
void procedural() {
    auto g = single;
    Repeat& repeat = g.repeat;
    repeat.count = 3;
    repeat.step = {10, 20, 30};
    repeat.extra[2] = {-3, 2, 1};
    CHECK(repeat.index({-1, 4}) == 2 && repeat.offset(2) == Point{17, 42, 61});
    repeat.by = RepeatBy::columns;
    CHECK(repeat.index({-1, 4}) == 1);
    repeat.by = RepeatBy::diagonal;
    CHECK(repeat.index({-1, 4}) == 0);
    repeat.by = RepeatBy::anti_diagonal;
    repeat.phase = -1;
    CHECK(repeat.index({-1, 4}) == 0);
    repeat.count = 17;
    CHECK(std::get<PatternError>(generate_pattern(room, g)) == PatternError::invalid_dimensions);
    repeat.count = 3;
    repeat.step.x = NAN;
    CHECK(!repeat.valid());
    repeat = {};
    repeat.count = 2;
    repeat.step = {2, 1, 7};
    g.width_mm = 18;
    g.depth_mm = 18;
    auto first = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(first.occupied_tiles == 20);
    CHECK(std::find(first.mesh.vertices.begin(), first.mesh.vertices.end(), Point{2, 21, 7}) !=
          first.mesh.vertices.end());
    repeat.phase = -2;
    CHECK(std::get<PatternGeometry>(generate_pattern(room, g)).mesh == first.mesh);
    repeat.omit[1] = true;
    verify(std::get<PatternGeometry>(generate_pattern(room, g)), 3240);
    repeat.omit[0] = true;
    CHECK(std::get<PatternError>(generate_pattern(room, g)) == PatternError::empty);
    repeat = {};
    repeat.count = 1;
    repeat.extra[0] = {400, -200, 0};
    verify(std::get<PatternGeometry>(generate_pattern(room, g)), 6480);
    g = single;
    g.gap_mm = 500;
    auto& l = g.stack.rows.emplace_back();
    l.move = {-30, 0, 0};
    CHECK(std::abs(solid(std::get<PatternGeometry>(generate_pattern(room, g))) - 40000) < 1e-6);
    g.clip_after = true;
    verify(std::get<PatternGeometry>(generate_pattern(room, g)), 5600);
    g.minimum_cut_mm = 71;
    CHECK(std::get<PatternError>(generate_pattern(room, g)) == PatternError::empty);
    g.minimum_cut_mm = 0;
    l.move = {600, 0, 0};
    verify(std::get<PatternGeometry>(generate_pattern(room, g)), 8000);
    l.move = {};
    l.turn = {30, 0, 0};
    auto tilt = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(std::abs(solid(tilt) - 40000) < 1e-5);
    l.move.y = -38.75;
    CHECK(std::abs(solid(std::get<PatternGeometry>(generate_pattern(room, g))) - 20000) < 1e-5);
    l.move = {};
    l.turn = {0, 90, 0};
    CHECK(std::abs(solid(std::get<PatternGeometry>(generate_pattern(room, g))) - 40000) < 1e-5);
    l.turn = {17, 23, 11};
    l.scale = {-30, -35, 20};
    CHECK(std::abs(solid(std::get<PatternGeometry>(generate_pattern(room, g))) - 21840) < 1e-5);
    CHECK(std::get<PatternGeometry>(generate_pattern(room, g)).mesh.triangles.size() == 12);
    // A plane through the center of a centrally symmetric prism halves its volume.
    // Aim the center at the bottom boundary even when the extrusion points down.
    l.scale = {-50, -50, 0};
    for (int i = 0; i < 60; ++i) {
        l.turn = {double(i * 15), double(i * 27), double(i * 31)};
        l.move = {};
        Frame f;
        CHECK(g.stack.evaluate({}, {50, 40, 0}, {0, 0}, {100, 80}, f));
        l.move.y = -40 - f.z.y * 2.5;
        auto half = generate_pattern(room, g);
        if (!std::holds_alternative<PatternGeometry>(half))
            std::cerr << "tilt " << i << " failed\n";
        CHECK(std::holds_alternative<PatternGeometry>(half));
        auto volume = solid(std::get<PatternGeometry>(half));
        CHECK(std::abs(volume - 5000) < 1e-5);
    }
    l.move = {};
    l.turn = {};
    l.scale = {50, 50, 0};
    Boundary opening{room.front(), rect(20, 25, 60, 30)};
    verify(std::get<PatternGeometry>(generate_pattern(opening, g)), 6200);
    CHECK(std::get<PatternError>(generate_pattern(room, g, 1)) == PatternError::budget);
    l.turn = {0, 0, 180};
    l.scale = {0, 0, 0};
    verify(std::get<PatternGeometry>(generate_pattern(opening, g)), 6200);
    l.turn = {0, 0, 0};
    g.distribution.pattern = PatternId::triangles;
    CHECK(std::get<PatternError>(generate_pattern(room, g)) == PatternError::invalid_dimensions);
    l.turn = {17, 23, 11};
    l.scale = {15, -10, 20};
    g.width_mm = 27;
    g.depth_mm = 13;
    g.gap_mm = 2;
    g.angle_degrees = 12;
    g.repeat.count = 3;
    g.repeat.step = {1, -2, 3};
    for (int id = 0; id < 20; ++id) {
        g.distribution.pattern = PatternId(id);
        auto result = generate_pattern(opening, g);
        if (!std::holds_alternative<PatternGeometry>(result))
            std::cerr << "post clip failed " << id << '\n';
        CHECK(std::holds_alternative<PatternGeometry>(result));
        const auto& f = std::get<PatternGeometry>(result);
        CHECK(solid(f) > 0);
        for (auto p : f.mesh.vertices) {
            CHECK(p.x >= -1e-6 && p.x <= 100.000001 && p.y >= -1e-6 && p.y <= 80.000001);
            CHECK(p.x <= 20.000001 || p.x >= 79.999999 || p.y <= 25.000001 || p.y >= 54.999999);
        }
        CHECK(f.mesh == std::get<PatternGeometry>(generate_pattern(opening, g)).mesh);
    }
}
// Opt-in benchmark. A timing result never decides whether the test passes.
void execution_tests(bool benchmark) {
    const Boundary domain{rect(0, 0, 3200, 2400)};
    PanelPattern g{98, 78, 8, 2};
    g.edges.profile = EdgeProfile::round;
    g.edges.segments = 3;
    g.edges.width = 1;
    g.edges.smooth = g.edges.explicit_normals = true;
    g.surface.maps[0].mode = Mapping::panel;
    g.surface.maps[1].mode = Mapping::continuous;
    g.surface.weighted = true;
    g.surface.palette[0] = {3, 1};
    Inspection trace;
    Execution execution;
    trace.execution = &execution;
    auto run = [&](Inspection* inspect) {
        auto result = generate_pattern(domain, g, 64 * 1024 * 1024, inspect);
        CHECK(std::holds_alternative<PatternGeometry>(result));
        return std::get<PatternGeometry>(std::move(result));
    };
    auto match = [](const PatternGeometry& a, const PatternGeometry& b) {
        CHECK(a.mesh == b.mesh && a.visible == b.visible && a.normals == b.normals &&
              a.smoothing == b.smoothing && a.rim_chart == b.rim_chart);
        CHECK(a.occupied_tiles == b.occupied_tiles && a.discarded_pieces == b.discarded_pieces &&
              a.surfaces.size() == b.surfaces.size());
        for (std::size_t i = 0; i < a.surfaces.size(); ++i)
            CHECK(a.surfaces[i].first_face == b.surfaces[i].first_face &&
                  a.surfaces[i] == b.surfaces[i]);
    };
    auto reference = run(nullptr);
    execution.workers = 4;
    execution.cache_limit = 64 * 1024 * 1024;
    auto parallel = run(&trace);
    match(reference, parallel);
    const auto logical = std::max(1u, std::thread::hardware_concurrency());
    CHECK(execution.stats.workers == worker_limit(logical, 4, false, 960) &&
          execution.stats.generated >= 960 && execution.stats.reused == 0);
    auto built = execution.stats.generated;
    match(reference, run(&trace));
    CHECK(execution.stats.merged_pages == 3);
    {
        PanelPattern curved = g;
        curved.path.enabled = true;
        curved.path.height = 1600;
        Boundary path{{{0, 0}, {3000, 0}, {5000, 600}, {6400, 1600}}};
        Layer& guide = curved.stack.rows.emplace_back();
        guide.kind = SourceKind::pivot;
        guide.radius = 150;
        guide.guides = {{{250, 0, 350}, {250, 0, 350}}};
        guide.move.z = 2;
        Execution task;
        task.cache_limit = 64u << 20;
        Inspection info;
        info.execution = &task;
        auto verifySweep = [&](bool reuse) {
            auto before = std::chrono::steady_clock::now();
            auto hot = std::get<PatternGeometry>(generate_pattern(path, curved, 64u << 20, &info));
            auto end = std::chrono::steady_clock::now();
            auto cold = std::get<PatternGeometry>(generate_pattern(path, curved));
            match(hot, cold);
            CHECK((task.stats.sweeps_reused > 0) == reuse &&
                  task.stats.retained <= task.cache_limit);
            if (benchmark)
                std::cout << "bend " << int(curved.path.bend) << " faces "
                          << hot.mesh.triangles.size() << " reused " << task.stats.sweeps_reused
                          << " pages " << task.stats.merged_pages << " ms "
                          << std::chrono::duration<double, std::milli>(end - before).count()
                          << std::endl;
        };
        for (auto bend : {Bend::flexible, Bend::rigid, Bend::chord}) {
            curved.path.bend = bend;
            verifySweep(false);
            verifySweep(true);
            guide.guides[0].a.x += 300;
            guide.guides[0].b.x += 300;
            verifySweep(true);
            CHECK(task.stats.generated > 0 && task.stats.field_reused > 400 &&
                  task.stats.merged_pages > 0);
        }
        // Cancel during the sweep after the flat cache has been assembled.
        using Clock = std::chrono::steady_clock;
        Clock::time_point requested;
        task.poll = [&] {
            if (task.stats.sweeps_reused < 100)
                return false;
            requested = Clock::now();
            return true;
        };
        CHECK(std::get<PatternError>(generate_pattern(path, curved, 64u << 20, &info)) ==
              PatternError::cancelled);
        const auto returned = Clock::now();
        CHECK(requested != Clock::time_point{} && task.stats.sweeps_reused == 100);
        if (benchmark)
            std::cout << "Sweep cancellation to return ms "
                      << std::chrono::duration<double, std::milli>(returned - requested).count()
                      << std::endl;
        task.poll = {};
        verifySweep(false);
        path[0].back().y += 50;
        verifySweep(false);
        curved.edges.explicit_normals = false;
        verifySweep(false);
        task.cache_limit = 0;
        verifySweep(false);
        CHECK(!task.sweeps);
    }
    CHECK(execution.stats.generated == 0 && execution.stats.reused == built &&
          execution.stats.retained <= execution.cache_limit);
    if (benchmark) {
        for (int mode = 0; mode < 7; ++mode) {
            execution.workers = mode == 1 ? 1 : mode == 4 ? 8 : mode >= 5 ? 0 : 4;
            execution.maximum = mode == 6;
            std::vector<double> times;
            for (int i = 0; i < 5; ++i) {
                if (mode != 3)
                    execution.cache.reset();
                auto before = std::chrono::steady_clock::now();
                auto f = run(mode == 0 ? nullptr : &trace);
                times.push_back(std::chrono::duration<double, std::milli>(
                                    std::chrono::steady_clock::now() - before)
                                    .count());
                match(reference, f);
            }
            std::sort(times.begin(), times.end());
            std::cout << "workers " << execution.stats.workers << " mode " << mode << " median ms "
                      << times[2] << " faces " << reference.mesh.triangles.size() << std::endl;
        }
        execution.maximum = false;
        std::vector<double> samples, finishes;
        for (int i = 0; i < 5; i++) {
            execution.cache.reset();
            execution.preview_limit = 96;
            auto before = std::chrono::steady_clock::now();
            auto sample = run(&trace);
            auto first = std::chrono::steady_clock::now();
            CHECK(execution.stats.sampled && sample.occupied_tiles <= 96);
            execution.preview_limit = 0;
            auto final = run(&trace);
            auto last = std::chrono::steady_clock::now();
            CHECK(execution.stats.reused > 0);
            match(reference, final);
            samples.push_back(std::chrono::duration<double, std::milli>(first - before).count());
            finishes.push_back(std::chrono::duration<double, std::milli>(last - first).count());
        }
        std::sort(samples.begin(), samples.end());
        std::sort(finishes.begin(), finishes.end());
        std::cout << "Sample median ms " << samples[2] << " refine median ms " << finishes[2]
                  << std::endl;
        return;
    }
    CHECK(worker_limit(32, 0, false, 960) == 31);
    CHECK(worker_limit(32, 99, false, 960) == 31);
    CHECK(worker_limit(32, 0, true, 960) == 32);
    CHECK(worker_limit(128, 0, false, 8192) == 127);
    CHECK(worker_limit(32, 0, false, 128) == 8);
    CHECK(worker_limit(32, 0, false, 960, 16u << 20) == 8);
    CHECK(worker_limit(1, 0, false, 960) == 1 && worker_limit(0, 0, false, 960) == 1);
    CHECK(worker_limit(32, 0, false, 0) == 0 && worker_limit(32, 0, true, 12) == 1);
    execution.workers = 0;
    execution.cache.reset();
    execution.preview_limit = 96;
    auto coarse = run(&trace);
    CHECK(execution.stats.sampled && coarse.occupied_tiles > 0 && coarse.occupied_tiles <= 96);
    CHECK(execution.stats.generated <= 96);
    execution.preview_limit = 0;
    match(reference, run(&trace));
    CHECK(execution.stats.reused > 0 && execution.stats.generated > 0);
    execution.preview_limit = 96;
    match(coarse, run(&trace));
    execution.preview_limit = 0;
    match(reference, run(&trace));
    CHECK(execution.stats.generated == 0);
    execution.maximum = true;
    execution.cache.reset();
    match(reference, run(&trace));
    CHECK(execution.stats.workers == worker_limit(logical, 0, true, built));
    auto pooled = pool_size();
    CHECK(pooled + 1 >= execution.stats.workers);
    execution.maximum = false;
    execution.cache.reset();
    match(reference, run(&trace));
    CHECK(execution.stats.workers == worker_limit(logical, 0, false, built));
    CHECK(pool_size() == pooled);
    {
        std::vector<std::jthread> callers;
        for (int i = 0; i < 4; i++)
            callers.emplace_back([&] {
                Execution local;
                local.workers = 6;
                Inspection view;
                view.execution = &local;
                match(reference, run(&view));
                match(reference, run(&view));
                CHECK(!local.stats.generated);
            });
    }
    auto cached = execution.cache;
    std::stop_source stop;
    execution.stop = stop.get_token();
    stop.request_stop();
    CHECK(std::get<PatternError>(generate_pattern(domain, g, 100000000, &trace)) ==
          PatternError::cancelled);
    execution.stop = {};
    auto owner = std::this_thread::get_id();
    int polls = 0;
    execution.poll = [&] {
        CHECK(std::this_thread::get_id() == owner);
        return ++polls >= 22;
    };
    g.edges.width = 1.5;
    CHECK(std::get<PatternError>(generate_pattern(domain, g, 100000000, &trace)) ==
          PatternError::cancelled);
    CHECK(cached == execution.cache);
    execution.poll = {};
    g.edges.width = 1;
    CHECK(std::get<PatternError>(generate_pattern(domain, g, 500, &trace)) == PatternError::budget);
    g.repeat.count = 4;
    g.repeat.extra[1].z = 4;
    auto changed = run(&trace);
    match(run(nullptr), changed);
    CHECK(execution.stats.reused > 0 && execution.stats.generated > 0);
    g.surface.maps[0].size.x = 83;
    match(run(nullptr), run(&trace));
    CHECK(!execution.stats.reused);
    // Retaining a strict subset must still reconstruct the entire result in order.
    execution.cache_limit = 1024 * 1024;
    match(run(nullptr), run(&trace));
    CHECK(execution.stats.retained <= execution.cache_limit);
    match(run(nullptr), run(&trace));
    CHECK(execution.stats.generated > 0 && execution.stats.reused > 0);
    CHECK(execution.stats.retained <= execution.cache_limit);
    CHECK(execution.stats.last_retained_slot > built / 2);
    auto last = execution.stats.last_retained_slot;
    match(run(nullptr), run(&trace));
    CHECK(execution.stats.last_retained_slot == last);
    execution.cache_limit = 1;
    match(run(nullptr), run(&trace));
    CHECK(!execution.cache && execution.stats.retained == 0);
    execution.cache_limit = 0;
    g = PanelPattern{98, 78, 8, 2};
    g.repeat.count = 1;
    auto identical = run(&trace);
    CHECK(!execution.cache);
    auto batch = std::get<Instances>(instances(identical, trace));
    CHECK(batch.prototypes.size() == 1 && batch.placements.size() == 960);
    for (auto& instance : batch.placements)
        CHECK(instance.prototype == 0);
    auto boxes = std::get<PatternGeometry>(proxies(identical, trace, 32));
    CHECK(boxes.occupied_tiles == 32 && boxes.mesh.triangles.size() == 384 && solid(boxes) > 0);
    CHECK(std::get<PatternError>(instances(identical, trace, 20)) == PatternError::work_limit);
    CHECK(std::get<PatternError>(proxies(identical, trace, 0)) == PatternError::invalid_dimensions);
    auto malformed = trace;
    malformed.probes.front().first = 1;
    CHECK(std::get<PatternError>(instances(identical, malformed)) == PatternError::invalid_mesh);
    CHECK(std::get<PatternError>(proxies(identical, malformed, 32)) == PatternError::invalid_mesh);
    auto plan = plan_detail(identical, trace, 1 << 20);
    CHECK(plan.groups.size() == 1 && plan.count == 960 && plan.bytes > 0);
    CHECK(plan.groups.front().first_faces.back() == 959 * 12);
    CHECK(plan_detail(identical, trace, plan.bytes - 1).groups.empty());
    CHECK(plan_detail(identical, trace, 128 * plan.count - 1).groups.empty());
    auto sparse = trace;
    sparse.probes.resize(trace.probes.size() + 2000);
    CHECK(plan_detail(identical, sparse, plan.bytes).count == plan.count);
    CHECK(plan_detail(identical, malformed, 1 << 20).groups.empty());
    {
        auto mapped = identical;
        mapped.surfaces.resize(960);
        for (size_t k = 0; k < mapped.surfaces.size(); ++k) {
            auto& range = mapped.surfaces[k];
            range.first_face = k * 12;
            range.materials.assign(12, 0);
            range.map(3).vertices = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
            range.map(3).triangles.assign(12, {0, 1, 2});
        }
        CHECK(plan_detail(mapped, trace, 1 << 20).groups.size() == 1);
        mapped.surfaces[0].materials[1] = 4;
        CHECK(plan_detail(mapped, trace, 1 << 20).groups.size() == 2);
        mapped.surfaces[1].map(3).vertices[1].x = 2;
        CHECK(plan_detail(mapped, trace, 1 << 20).groups.size() == 3);
        for (size_t i = 0; i < 960; ++i) {
            mapped.surfaces[i].materials.assign(12, std::uint16_t(i % 2));
            mapped.surfaces[i].map(3).vertices[0].x = double(i) / 960;
        }
        auto packed = plan_detail(mapped, trace, 8 << 20);
        CHECK(packed.groups.size() == 2 && packed.count == 960);
        std::vector<int> seen(960 * 12);
        for (auto& group : packed.groups) {
            CHECK(group.first_faces.size() == 1 && group.packed_faces.size() == 480 * 12);
            for (auto face : group.packed_faces) {
                CHECK(face < seen.size() && !seen[face] && int(face / 12 % 2) == group.material);
                ++seen[face];
            }
        }
        CHECK(plan_detail(mapped, trace, packed.bytes - 1).groups.empty());
        for (size_t i = 0; i < 129; ++i)
            mapped.surfaces[i].materials.assign(12, std::uint16_t(i));
        CHECK(plan_detail(mapped, trace, 1 << 20).groups.empty());
    }
    identical.visible[0] ^= 1;
    CHECK(plan_detail(identical, trace, 1 << 20).groups.size() == 2);
    CHECK(std::get<PatternError>(instances(identical, trace, 960, 1)) == PatternError::work_limit);
    CHECK(std::get<Instances>(instances(identical, trace)).prototypes.size() == 2);
    g.repeat = {};
    execution.preview_limit = 24;
    auto gridPreview = run(&trace);
    CHECK(execution.stats.sampled && gridPreview.occupied_tiles == 24);
    execution.preview_limit = 2000;
    match(run(nullptr), run(&trace));
    CHECK(!execution.stats.sampled);
    execution.preview_limit = 0;
    match(run(nullptr), run(&trace));
    for (int i = 0; i <= 19; ++i) {
        g.distribution.pattern = PatternId(i);
        g.angle_degrees = 23;
        g.repeat = {};
        match(run(nullptr), run(&trace));
    }
    {
        std::jthread a(shutdown_workers), b(shutdown_workers);
    }
    shutdown_workers();
    CHECK(pool_size() == 0);
    match(run(nullptr), run(&trace));
    CHECK(execution.stats.workers == 1);
}
// Alternate half the rows, then reverse the hot set and change the budget.
void sustained_edits(bool benchmark) {
    const Boundary domain{rect(0, 0, 3200, 2400)};
    PanelPattern g{98, 78, 8, 2};
    g.repeat.count = 2;
    Execution run;
    Inspection trace;
    trace.execution = &run;
    const int rounds = benchmark ? 120 : 12;
    for (int phase = 0; phase < 2; ++phase) {
        run.cache_limit = phase ? 192u << 10 : 128u << 10;
        size_t first = 0;
        for (int step = 0; step < rounds; ++step) {
            g.repeat.extra[phase].z = step % 2 ? 10 : 1;
            const auto result = generate_pattern(domain, g, 64u << 20, &trace);
            const auto cold = generate_pattern(domain, g);
            CHECK(std::get<PatternGeometry>(result).mesh == std::get<PatternGeometry>(cold).mesh);
            CHECK(run.stats.retained <= run.cache_limit);
            if (step == (phase ? 0 : 1))
                first = run.stats.reused;
        }
        if (benchmark)
            std::cout << "alternating rows phase " << phase << " first hits " << first
                      << " final hits " << run.stats.reused << " bytes " << run.stats.retained
                      << std::endl;
        CHECK(run.stats.reused > first && run.stats.generated > 0);
    }
    run.cache_limit = 0;
    CHECK(std::holds_alternative<PatternGeometry>(generate_pattern(domain, g, 64u << 20, &trace)));
    CHECK(!run.cache && !run.stats.retained && !run.stats.reused);
}
// A small custom tetrahedron alternates with a much larger mapped panel.
void pressure_tests(int steps) {
    PanelPattern g;
    g.distribution.pattern = PatternId::motif;
    auto& m = g.motif;
    m.width = 100;
    m.depth = 80;
    Element heavy;
    heavy.center = {25, 40, 0};
    heavy.size = {44, 74, 10};
    auto light = heavy;
    light.id = 1;
    light.center.x = 75;
    light.size = {20, 36, 5};
    light.mesh.vertices = {{-1, 0, 0}, {1, 0, 0}, {-1, 2, 0}, {-1, 0, 3}};
    light.mesh.triangles = {{0, 2, 1}, {0, 1, 3}, {1, 2, 3}, {2, 0, 3}};
    light.visible = {7, 7, 7, 7};
    CHECK(normalize_element(light.mesh));
    m.elements = {heavy, light};
    g.edges.profile = EdgeProfile::round;
    g.edges.width = 1;
    g.edges.segments = 3;
    g.edges.smooth = g.edges.explicit_normals = true;
    g.surface.maps[0].mode = Mapping::panel;
    g.surface.maps[3].mode = Mapping::continuous;
    auto& field = g.stack.rows.emplace_back();
    field.kind = SourceKind::pivot;
    field.radius = 140;
    field.move.z = 3;
    const Boundary domain{rect(0, 0, 1600, 800)};
    Execution run;
    Inspection trace;
    trace.execution = &run;
    size_t hits = 0;
    for (int step = 0; step < steps; ++step) {
        const auto phase = step % 24;
        run.cache_limit = phase < 8    ? 256u << 10
                          : phase < 16 ? 512u << 10
                          : phase < 23 ? 128u << 10
                                       : 0;
        const Point p{double(50 + step * 97 % 1500), double(20 + step * 43 % 760), 0};
        field.guides = {{p, p}};
        auto result = generate_pattern(domain, g, 64u << 20, &trace);
        auto reference = generate_pattern(domain, g);
        CHECK(std::holds_alternative<PatternGeometry>(result) &&
              std::holds_alternative<PatternGeometry>(reference));
        auto& hot = std::get<PatternGeometry>(result);
        auto& cold = std::get<PatternGeometry>(reference);
        CHECK(hot.mesh == cold.mesh && hot.normals == cold.normals && hot.visible == cold.visible &&
              hot.smoothing == cold.smoothing && hot.surfaces.size() == cold.surfaces.size());
        for (size_t i = 0; i < hot.surfaces.size(); ++i)
            CHECK(hot.surfaces[i].first_face == cold.surfaces[i].first_face &&
                  hot.surfaces[i] == cold.surfaces[i]);
        CHECK(run.stats.retained <= run.cache_limit);
        if (!run.cache_limit)
            CHECK(!run.cache && !run.stats.reused && !run.stats.retained);
        hits += run.stats.reused;
        if (steps > 24 && phase == 23)
            std::cout << "edits " << step + 1 << " total hits " << hits << std::endl;
    }
    // A history-only regional cache reuses about 43 pieces per edit here.
    CHECK(hits > size_t(steps) * 60);
}
void single_benchmark() {
    using Clock = std::chrono::steady_clock;
    PanelPattern g{95, 95, 12, 5};
    const Boundary domain{rect(0, 0, 40000, 25000)};
    CHECK(std::get<PatternError>(generate_pattern(domain, g, 1u << 20)) == PatternError::budget);
    CHECK(std::get<PatternError>(generate_pattern({rect(0, 0, 40000, 40000)}, g)) ==
          PatternError::work_limit);
    g.repeat.count = 1;
    Execution run;
    run.cache_limit = 128u << 20;
    Mesh baseline;
    std::vector<double> builds, plans;
    for (int pass = 0; pass <= 30; ++pass) {
        Inspection trace;
        trace.execution = &run;
        auto start = Clock::now();
        auto result = generate_pattern(domain, g, 64u << 20, &trace);
        auto built = Clock::now();
        CHECK(std::holds_alternative<PatternGeometry>(result));
        auto& geometryResult = std::get<PatternGeometry>(result);
        auto plan = plan_detail(geometryResult, trace, 32u << 20);
        auto end = Clock::now();
        CHECK(plan.count == 100000 && plan.groups.size() == 1 &&
              geometryResult.mesh.triangles.size() == 1200000);
        CHECK(plan_detail(geometryResult, trace, 1u << 20).groups.empty());
        if (pass) {
            CHECK(run.stats.reused == 100000 && baseline == geometryResult.mesh);
            builds.push_back(std::chrono::duration<double, std::milli>(built - start).count());
            plans.push_back(std::chrono::duration<double, std::milli>(end - built).count());
            continue;
        } else
            baseline = std::move(geometryResult.mesh);
        std::cout << "100000 panels pass " << pass << ", build ms "
                  << std::chrono::duration<double, std::milli>(built - start).count()
                  << ", plan ms " << std::chrono::duration<double, std::milli>(end - built).count()
                  << ", cached bytes " << run.stats.retained << ", reused " << run.stats.reused
                  << std::endl;
    }
    auto report = [](const char* label, std::vector<double>& values) {
        std::sort(values.begin(), values.end());
        std::cout << label << " warm ms median " << (values[14] + values[15]) * 0.5 << " p95 "
                  << values[28] << std::endl;
    };
    report("build", builds);
    report("plan", plans);
    baseline = {};
    auto& layer = g.stack.rows.emplace_back();
    layer.kind = SourceKind::pivot;
    layer.radius = 175;
    layer.move.z = 60;
    std::array<Mesh, 2> references;
    std::vector<double> moves;
    for (int pass = 0; pass < 31; ++pass) {
        const auto index = pass % 2;
        const Point p = index ? Point{21000, 13700, 0} : Point{18700, 11300, 0};
        layer.guides = {{p, p}};
        if (pass < 2)
            references[index] = std::get<PatternGeometry>(generate_pattern(domain, g)).mesh;
        Inspection trace;
        trace.execution = &run;
        auto begin = Clock::now();
        auto hot = generate_pattern(domain, g, 64u << 20, &trace);
        auto end = Clock::now();
        CHECK(std::get<PatternGeometry>(hot).mesh == references[index]);
        if (pass) {
            CHECK(run.stats.field_reused == 99968 && run.stats.reused == 99976 &&
                  run.stats.merged_pages > 350 && run.stats.retained <= run.cache_limit);
            moves.push_back(std::chrono::duration<double, std::milli>(end - begin).count());
        }
    }
    report("helper edit", moves);
    run.cache_limit = 16u << 20;
    moves.clear();
    for (int pass = 0; pass <= 30; ++pass) {
        const auto index = pass % 2;
        const Point p = index ? Point{21000, 13700, 0} : Point{18700, 11300, 0};
        layer.guides = {{p, p}};
        Inspection trace;
        trace.execution = &run;
        auto begin = Clock::now();
        auto hot = generate_pattern(domain, g, 64u << 20, &trace);
        auto end = Clock::now();
        CHECK(std::get<PatternGeometry>(hot).mesh == references[index] &&
              run.stats.retained <= run.cache_limit);
        if (pass) {
            CHECK(run.stats.field_reused > 10000 && run.stats.generated > 50000);
            moves.push_back(std::chrono::duration<double, std::milli>(end - begin).count());
        }
    }
    report("partial helper edit", moves);
    CHECK(run.stats.last_retained_slot > 98000);
    std::cout << "partial last slot " << run.stats.last_retained_slot << std::endl;
    std::cout << "partial reused fields " << run.stats.field_reused << " retained bytes "
              << run.stats.retained << std::endl;
}
void scale_benchmark() {
    using Clock = std::chrono::steady_clock;
    PanelPattern g{95, 95, 12, 5};
    g.repeat.count = 1;
    const Boundary domain{rect(0, 0, 10000, 10000)};
    std::vector<PatternGeometry> layouts;
    std::vector<double> build, planning;
    std::size_t triangles = 0, estimate = 0;
    for (int i = 0; i < 10; ++i) {
        Inspection trace;
        Execution execution;
        execution.cache_limit = 0;
        trace.execution = &execution;
        auto begin = Clock::now();
        auto result = generate_pattern(domain, g, 64u << 20, &trace);
        auto generated = Clock::now();
        CHECK(std::holds_alternative<PatternGeometry>(result));
        auto& geometryResult = layouts.emplace_back(std::get<PatternGeometry>(std::move(result)));
        auto plan = plan_detail(geometryResult, trace, 32u << 20);
        auto end = Clock::now();
        CHECK(plan.count == 10000 && plan.groups.size() == 1 &&
              geometryResult.mesh.triangles.size() == 120000);
        if (i)
            CHECK(geometryResult.mesh == layouts.front().mesh);
        triangles += geometryResult.mesh.triangles.size();
        estimate += plan.bytes;
        build.push_back(std::chrono::duration<double, std::milli>(generated - begin).count());
        planning.push_back(std::chrono::duration<double, std::milli>(end - generated).count());
    }
    auto median = [](auto v) {
        std::sort(v.begin(), v.end());
        return (v[4] + v[5]) * .5;
    };
    std::cout << "10 x 10000 panels, " << triangles << " triangles, median build ms "
              << median(build) << ", median plan ms " << median(planning)
              << ", total detail estimate bytes " << estimate << std::endl;
}
void spatial_tests() {
    const Boundary area{rect(0, 0, 4000, 2500)};
    PanelPattern g{95, 95, 12, 5};
    auto& l = g.stack.rows.emplace_back();
    l.kind = SourceKind::pivot;
    l.guides = {{{250, 250, 0}, {250, 250, 0}}};
    l.radius = 175;
    l.move.z = 60;
    Inspection trace;
    Execution run;
    trace.execution = &run;
    auto verify = [&](bool fast) {
        auto hot = std::get<PatternGeometry>(generate_pattern(area, g, 64u << 20, &trace));
        auto cold = std::get<PatternGeometry>(generate_pattern(area, g));
        CHECK(hot.mesh == cold.mesh && hot.visible == cold.visible);
        CHECK((run.stats.field_reused > 0) == fast);
        CHECK(trace.probes.size() == 1000 && trace.probes.back().end == hot.mesh.triangles.size());
    };
    verify(false);
    l.guides = {{{1250, 850, 0}, {1250, 850, 0}}};
    verify(true);
    CHECK(run.stats.field_reused == 982 && run.stats.generated == 18);
    l.radius = 225;
    verify(true);
    l.kind = SourceKind::spline;
    l.world = true;
    l.invert = true;
    g.stack.surface.origin = {50, 50, 20};
    verify(false);
    l.guides[0].a.x += 800;
    verify(true);
    l.projection = Projection::yz;
    verify(false);
    l.guides[0].b.y += 400;
    verify(true);
    g.origin_u_mm = 1;
    l.radius = 240;
    CHECK(std::holds_alternative<PatternGeometry>(generate_pattern(area, g, 64u << 20, &trace)));
    CHECK(!run.stats.field_reused);
    g.origin_u_mm = 0;
    run.cache_limit = 4096;
    verify(false);
    l.radius = 150;
    verify(false);
    CHECK(run.stats.retained <= run.cache_limit);
    trace.cache.prepare({});
    CHECK(trace.cache.entries[0].distances.empty());

    // Cache a prefix only. A missing candidate must still run the full sampler.
    run.cache_limit = 256u << 10;
    l.projection = Projection::xy;
    verify(false);
    l.guides[0].a.y += 100;
    verify(true);
    CHECK(run.stats.generated > 0 && run.stats.reused > 0 && run.stats.retained <= run.cache_limit);
    l = {};
    l.kind = SourceKind::image;
    l.image = {17, 13, std::vector<std::uint8_t>(221, 0)};
    l.move.z = 50;
    verify(false);
    l.image.pixels.back() = 255;
    verify(true);
    CHECK(run.stats.generated > 0 && run.stats.retained <= run.cache_limit);
    run.cache_limit = 4u << 20;
    l.image.pixels.front() = 255;
    verify(true);
    for (size_t i = 0; i < 32; ++i) {
        l.image.pixels[(i * 37) % 221] ^= 255;
        verify(true);
        CHECK(run.stats.merged_pages >= 1 && run.stats.retained <= run.cache_limit);
        for (size_t j = 0; j < trace.probes.size(); ++j) {
            CHECK(trace.probes[j].first == 12 * j && trace.probes[j].end == 12 * (j + 1));
        }
    }
    l.image = {1, 13, std::vector<std::uint8_t>(13, 0)};
    verify(false);
    l.image.pixels[6] = 255;
    verify(true);
    l.world = true;
    l.projection = Projection::zx;
    verify(false);
    l.image.pixels[2] = 255;
    verify(true);
    // Inserting or dropping a panel changes later offsets, even on otherwise clean pages.
    l.world = false;
    l.projection = Projection::xy;
    l.selection = Selection::threshold;
    l.image = {17, 13, std::vector<std::uint8_t>(221, 255)};
    verify(false);
    l.image.pixels[12 * 17] = 0;
    verify(true);
    CHECK(run.stats.merged_pages == 0);
    l.image.pixels[12 * 17] = 255;
    verify(true);
    run.cache_limit = 0;
    l.image.pixels[0] = 0;
    verify(false);
    CHECK(!run.cache && !run.stats.retained);
}
void viewport_tests() {
    spatial_tests();
    CHECK(use_bounds(100, 1000, 1920, 320));
    CHECK(use_bounds(100, 1000, 3500, 320, true));
    CHECK(!use_bounds(100, 1000, 3900, 320, true));
    Cluster points;
    for (int i = 0; i < 128; ++i) {
        double x = (i * 31) % 128;
        points.push_back({{x, 0, 0}, {x + 1, 1, 1}});
    }
    auto chunks = partition_preview(points);
    CHECK(chunks.size() == 2 && chunks == partition_preview(points));
    CHECK(chunks[0].size() == 64 && chunks[1].front().low.x == 64);
    std::array<ClipPlane, 4> planes{};
    planes[0] = {{-1, 0, 0}, 63};
    CHECK(outside(chunks[1].front(), planes));
    CHECK(!outside(chunks[0].back(), planes));
    CHECK(partition_preview(Cluster(20000, points.front())).size() == 32);
    CHECK(partition_preview(Cluster(20001, points.front())).empty());
    points.front().low.y = NAN;
    CHECK(partition_preview(points).empty());
    CHECK(!use_bounds(100, 500, 1920, 320));
    CHECK(!use_bounds(200, 1000, 1920, 320));
    CHECK(!use_bounds(100, 1000, 3200, 320));
    CHECK(!use_bounds(0, 1000, 3200, 320));
    CHECK(!use_bounds(100, 0, 3200, 320));
    CHECK(!use_bounds(100, INFINITY, 3200, 320));
    CHECK(!use_bounds(NAN, 1000, 3200, 320));
    CHECK(!use_bounds(100, 1000, 0, 320));
    auto owner = std::this_thread::get_id();
    Execution exec;
    exec.poll = [owner] {
        CHECK(owner == std::this_thread::get_id());
        return false;
    };
    PanelPattern g{98, 78, 8, 2};
    g.edges.profile = EdgeProfile::round;
    g.edges.width = 1;
    g.edges.explicit_normals = true;
    g.surface.maps[0].mode = Mapping::panel;
    auto domain = Boundary{rect(0, 0, 3200, 2400)};
    auto ref = std::get<PatternGeometry>(generate_pattern(domain, g));
    auto wait = [](auto& task) {
        CHECK(task != nullptr);
        auto until = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (!task->ready() && std::chrono::steady_clock::now() < until)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        CHECK(task->ready());
    };
    PreviewStamp stamp{12, 34, 56};
    CollisionFrame frame;
    frame.geometryResult = std::get<PatternGeometry>(
        generate_pattern(room, PanelPattern{23, 18, 5, 2}, 64u << 20, &frame.trace));
    auto firstScan = start_scan(stamp, CollisionFrame(frame));
    wait(firstScan);
    CHECK(!firstScan->take_scan({13, 34, 56}));
    auto prior = firstScan->take_scan(stamp);
    CHECK(prior && prior->complete && !prior->trace.pairs && !firstScan->take_scan(stamp));
    for (auto& v : frame.geometryResult.mesh.vertices)
        if (v.x < 24)
            v.x += 4;
    auto edited = start_scan(stamp, CollisionFrame(frame), prior);
    wait(edited);
    auto current = edited->take_scan(stamp);
    Execution localRun;
    frame.scan(localRun);
    CHECK(current && current->complete && current->trace.pairs == frame.trace.pairs &&
          frame.trace.pairs > 0);
    CHECK(current->trace.reused_panels > 0 &&
          current->trace.reused_panels < frame.trace.probes.size());
    CHECK(!frame.trace.conflict_edges.empty() &&
          current->trace.conflict_edges.size() == frame.trace.conflict_edges.size());
    frame.gap = 3;
    frame.scan(localRun, prior.get());
    CHECK(!frame.trace.reused_panels);
    auto cancelScan = start_scan(stamp, std::move(frame));
    cancelScan->cancel();
    wait(cancelScan);
    CHECK(!cancelScan->take_scan(stamp));
    Inspection trace;
    trace.execution = &exec;
    exec.preview_limit = 96;
    CHECK(std::holds_alternative<PatternGeometry>(generate_pattern(domain, g, 64000000, &trace)));
    auto ticket = start_refinement(stamp, domain, g, exec);
    g.thickness_mm = 40;
    wait(ticket);
    PatternResult result = PatternError::cancelled;
    CHECK(!ticket->take({13, 34, 56}, domain, exec, result));
    CHECK(!ticket->take({12, 35, 56}, domain, exec, result));
    CHECK(!ticket->take({12, 34, 57}, domain, exec, result));
    CHECK(!ticket->take(stamp, room, exec, result));
    CHECK(ticket->take(stamp, domain, exec, result));
    CHECK(!ticket->take(stamp, domain, exec, result));
    auto& actual = std::get<PatternGeometry>(result);
    CHECK(actual.mesh == ref.mesh && actual.normals == ref.normals &&
          actual.visible == ref.visible);
    CHECK(actual.surfaces.size() == ref.surfaces.size() && exec.stats.reused > 0);
    for (std::size_t i = 0; i < ref.surfaces.size(); i++)
        CHECK(actual.surfaces[i] == ref.surfaces[i]);
    auto stopped = start_refinement(stamp, domain, g, exec);
    CHECK(stopped != nullptr);
    stopped->cancel();
    wait(stopped);
    CHECK(!stopped->take(stamp, domain, exec, result));
    g.stack.rows.emplace_back().move.z = 33;
    auto layered = start_refinement(stamp, domain, g, exec);
    CHECK(layered && layered->matches(g));
    g.stack.rows.front().move.z = 0;
    CHECK(!layered->matches(g));
    wait(layered);
    CHECK(layered->take(stamp, domain, exec, result));
    CHECK(std::get<PatternGeometry>(result).mesh.vertices.front().z >= 33);
    g.stack.rows.clear();
    TargetMesh target{
        {{{0, 0, 0}, {3200, 0, 0}, {3200, 2400, 50}, {0, 2400, 50}}, {{0, 1, 2}, {0, 2, 3}}},
        {1, 1}};
    ConformSettings cfg;
    cfg.deform = true;
    cfg.selected = true;
    PanelPattern projected{195, 195, 10, 5};
    ProjectionReport expected, report;
    std::shared_ptr<ProjectionCache> index;
    auto cold = std::get<PatternGeometry>(
        conform(domain, projected, target, cfg, expected, 64u << 20, nullptr, &index));
    auto stale = target;
    stale.mesh.vertices[0].z += 15;
    auto miss = start_refinement(stamp, domain, projected, exec, &stale, cfg, index);
    wait(miss);
    Execution trimmed;
    trimmed.cache_limit = 0;
    CHECK(miss->take(stamp, domain, trimmed, result, &report) && !report.reused);
    CHECK(!trimmed.cache && !trimmed.stats.retained);
    auto async = start_refinement(stamp, domain, projected, exec, &target, cfg, index);
    CHECK(async && async->matches(projected, &target, cfg) && !async->matches(projected));
    target.selected[1] = 0;
    CHECK(!async->matches(projected, &target, cfg));
    target.selected[1] = 1;
    cfg.offset = 10;
    CHECK(!async->matches(projected, &target, cfg));
    target.mesh.vertices.clear();
    wait(async);
    CHECK(!async->take(stamp, domain, exec, result));
    CHECK(async->take(stamp, domain, exec, result, &report));
    CHECK(report.reused && report.placed == expected.placed && report.faces == expected.faces &&
          std::get<PatternGeometry>(result).mesh == cold.mesh);
    auto invalid = start_refinement(stamp, {}, g, exec);
    wait(invalid);
    CHECK(!invalid->take(stamp, {}, exec, result));
    auto draining = start_refinement(stamp, domain, g, exec);
    CHECK(draining != nullptr);
    shutdown_refinements();
    CHECK(draining->ready());
    CHECK(!start_refinement(stamp, domain, g, exec));
    {
        std::jthread a(shutdown_workers), b(shutdown_workers);
    }
    shutdown_workers();
}
void projection_benchmark() {
    TargetMesh t;
    constexpr unsigned size = 320;
    for (unsigned y = 0; y <= size; y++)
        for (unsigned x = 0; x <= size; x++) {
            t.mesh.vertices.push_back(
                {x * 12.5, y * 12.5, 50 * std::sin(x * .06) * std::cos(y * .06)});
            if (x && y) {
                auto i = y * (size + 1) + x;
                t.mesh.triangles.push_back({i - size - 2, i - size - 1, i});
                t.mesh.triangles.push_back({i - size - 2, i, i - 1});
            }
        }
    PanelPattern p{98, 98, 5, 2};
    for (int mode = 0; mode < 3; ++mode) {
        ConformSettings s;
        s.deform = mode != 0;
        s.adaptive = mode == 2;
        std::shared_ptr<ProjectionCache> cache;
        ProjectionReport report;
        auto measure = [&](bool cached) {
            auto start = std::chrono::steady_clock::now();
            auto result =
                conform({}, p, t, s, report, 64 * 1024 * 1024, nullptr, cached ? &cache : nullptr);
            auto duration =
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
                    .count();
            auto* data = std::get_if<PatternGeometry>(&result);
            CHECK(data && report.faces == 204800 && report.placed == 1600 && !report.missed &&
                  !report.multiple && valid_triangles(data->mesh));
            return std::pair{duration, std::move(data->mesh)};
        };
        auto warm = measure(true);
        CHECK(!report.reused);
        std::vector<double> cold, hot;
        for (int i = 0; i < 5; ++i) {
            p.thickness_mm = 6 + i;
            auto [a, m] = measure(false);
            auto [b, n] = measure(true);
            CHECK(report.reused && m == n);
            cold.push_back(a);
            hot.push_back(b);
        }
        std::sort(cold.begin(), cold.end());
        std::sort(hot.begin(), hot.end());
        std::cout << (mode == 0   ? "Rigid"
                      : mode == 1 ? "Deform"
                                  : "Adaptive")
                  << " faces=" << warm.second.triangles.size() << " cold_ms=" << cold[2]
                  << " cached_ms=" << hot[2] << std::endl;
    }
}
void inspection_benchmark() {
    const Boundary square{rect(0, 0, 3200, 3200)};
    PanelPattern pattern{48, 48, 8, 2};
    auto& row = pattern.stack.rows.emplace_back();
    row.kind = SourceKind::spline;
    row.move.z = 20;
    auto sample = [](double i) { return Point{12.5 * i, 1600 + 900 * std::sin(i * .1), 0}; };
    for (int i = 0; i < 256; ++i)
        row.guides.push_back({sample(i), sample(i + 1)});
    Inspection cached;
    cached.capture = false;
    std::vector<double> direct, warm;
    auto measure = [&](Inspection* trace, std::vector<double>& times) {
        auto start = std::chrono::steady_clock::now();
        auto result = generate_pattern(square, pattern, 64 * 1024 * 1024, trace);
        times.push_back(
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
                .count());
        return std::get<PatternGeometry>(std::move(result));
    };
    for (int i = 0; i <= 7; ++i) {
        row.radius = 300 + i * 100;
        auto a = measure(nullptr, direct);
        auto b = measure(&cached, warm);
        CHECK(a.mesh == b.mesh && a.occupied_tiles == 4096);
        if (i == 0) {
            warm.clear();
            direct.clear();
        } else
            CHECK(cached.cache.hits == 4096);
    }
    auto median = [](auto& times) {
        std::sort(times.begin(), times.end());
        return times[times.size() / 2];
    };
    std::cout << "4096 panels, 256 segments, median of 7 radius edits (ms): direct "
              << median(direct) << ", reused " << median(warm) << '\n';
}
PatternGeometry strips(size_t count) {
    PatternGeometry out;
    for (size_t i = 0; i < count; ++i) {
        double x = double(i) * 3;
        auto n = unsigned(out.mesh.vertices.size());
        out.mesh.vertices.insert(out.mesh.vertices.end(), {{x, 0, 0}, {x + 1, 0, 0}, {x, 1, 0}});
        out.mesh.triangles.push_back({n, n + 1, n + 2});
    }
    return out;
}
void collision_benchmark() {
    using Clock = std::chrono::steady_clock;
    Inspection trace;
    auto dense = strips(8192);
    trace.probes.emplace_back().end = dense.mesh.triangles.size();
    for (size_t budget : {0u, 16u << 20}) {
        auto start = Clock::now();
        trace.analyze(dense, 64000000, 0, 0, false, true, budget);
        CHECK(!trace.incomplete && !trace.self_intersections);
        std::cout << "8192 isolated triangles: "
                  << std::chrono::duration<double, std::milli>(Clock::now() - start).count()
                  << " ms, indexed " << trace.indexed_faces << ", scratch " << trace.scratch_bytes
                  << " bytes\n";
    }
    trace.reset();
    auto result = generate_pattern({rect(0, 0, 40000, 25000)}, PanelPattern{95, 95, 12, 5},
                                   64u << 20, &trace);
    auto& panels = std::get<PatternGeometry>(result);
    CHECK(panels.occupied_tiles == 100000);
    auto start = Clock::now();
    trace.analyze(panels, 32000000, 2, 0, false, true);
    CHECK(!trace.incomplete && !trace.self_intersections && !trace.pairs);
    std::cout << "100000 panels, 2 mm clearance: "
              << std::chrono::duration<double, std::milli>(Clock::now() - start).count()
              << " ms, tests " << trace.triangle_tests << "\n";
    CHECK(trace.box_panels == 100000);
    CollisionFrame prior;
    prior.geometryResult.mesh = panels.mesh;
    prior.trace.probes = trace.probes;
    prior.complete = true;
    prior.gap = 2;
    // Move four complete columns across a 5 mm joint. Every row should
    // contribute four distinct penetrating pairs and no self-intersections.
    for (auto& v : panels.mesh.vertices)
        if (std::fmod(v.x, 10000.) < 96.)
            v.x += 6;
    start = Clock::now();
    trace.analyze(panels, 32000000, 0, 0, false, true);
    CHECK(!trace.incomplete && !trace.self_intersections && trace.pairs == 1000);
    std::cout << "100000 panels, " << trace.pairs << " penetrating pairs: "
              << std::chrono::duration<double, std::milli>(Clock::now() - start).count() << " ms\n";
    start = Clock::now();
    trace.analyze(panels, 32000000, 2, 0, false, true, 16u << 20, &prior);
    CHECK(!trace.incomplete && trace.pairs == 1000 && trace.reused_panels == 99000);
    std::cout << "Incremental 2 mm " << trace.reused_panels << " unchanged: "
              << std::chrono::duration<double, std::milli>(Clock::now() - start).count() << " ms\n";
    // Tuck every tenth box inside its left neighbor. The skins never cross.
    for (auto& v : panels.mesh.vertices) {
        auto moved = std::fmod(v.x, 10000.);
        if (moved == 6 || moved == 101)
            v.x -= 6;
        auto u = std::fmod(v.x, 1000.);
        if (u >= 100 && u <= 195) {
            v.x = v.x - u + 20 + (u - 100) / 2;
            v.y = v.y - std::fmod(v.y, 100.) / 2 + 20;
            v.z = v.z / 2 + 2;
        }
    }
    start = Clock::now();
    trace.analyze(panels, 32000000, 0, 0, false, true);
    CHECK(!trace.incomplete && trace.box_panels == 100000 && trace.pairs == 10000 &&
          !trace.self_intersections);
    std::cout << "10000 nested boxes: "
              << std::chrono::duration<double, std::milli>(Clock::now() - start).count() << " ms\n";
}
void indexed_checks() {
    auto f = strips(512);
    Inspection trace;
    trace.probes.emplace_back().end = 512;
    auto compare = [&](size_t expected) {
        for (size_t budget : {0u, 16u << 20}) {
            trace.analyze(f, 1000000, 0, 0, false, true, budget);
            CHECK(!trace.incomplete && trace.self_intersections == expected);
            CHECK(trace.indexed_faces == (budget ? 512 : 0) && trace.scratch_bytes <= budget);
        }
    };
    compare(0);
    f.mesh.triangles.back() = {0, 2, 1};
    compare(1);
    f.mesh.triangles.back() = {0, 1, 1533};
    f.mesh.vertices[1533] = {0, -1, 0};
    compare(0);
    f.mesh.vertices[1533] = {.1, .3, 0};
    compare(1);
    Execution task;
    int polls = 0;
    task.poll = [&] { return ++polls == 4; };
    trace.execution = &task;
    trace.analyze(f, 1000000, 0, 0, true, true);
    CHECK(trace.incomplete && !trace.compact(f));
    trace.execution = nullptr;
    trace.analyze(f, 513, 0, 0, false, true);
    CHECK(trace.incomplete);
    auto pair = strips(96);
    trace.probes[0].end = 32;
    auto& other = trace.probes.emplace_back();
    other.first = 32;
    other.end = 64;
    auto& third = trace.probes.emplace_back();
    third.first = 64;
    third.end = 96;
    for (size_t i = 96; i < pair.mesh.vertices.size(); ++i) {
        pair.mesh.vertices[i].x -= i < 192 ? 96 : 192;
        pair.mesh.vertices[i].z = i < 192 ? 2 : -2;
    }
    for (size_t budget : {0u, 16u << 20}) {
        trace.analyze(pair, 1000000, 2.01, 0, false, true, budget);
        CHECK(!trace.incomplete && trace.pairs == 2);
        CHECK(!trace.conflict_edges.empty());
        CHECK(trace.index_hits == (budget ? 1 : 0));
    }
}
void precise_checks() {
    indexed_checks();
    auto box = std::get<PatternGeometry>(generate_pattern(room, single));
    CHECK(box.mesh.triangles.size() == 12);
    PatternGeometry test;
    Inspection trace;
    auto append = [&](Point p, Point size, bool separate = true) {
        if (separate) {
            auto& probe = trace.probes.emplace_back();
            probe.first = test.mesh.triangles.size();
        }
        auto base = unsigned(test.mesh.vertices.size());
        for (auto v : box.mesh.vertices)
            test.mesh.vertices.push_back(
                {p.x + v.x * size.x / 100, p.y + v.y * size.y / 80, p.z + v.z * size.z / 5});
        for (auto t : box.mesh.triangles) {
            for (auto& i : t)
                i += base;
            test.mesh.triangles.push_back(t);
        }
        trace.probes.back().end = test.mesh.triangles.size();
    };
    auto scan = [&](double mm = 0) {
        trace.analyze(test, 8000000, mm, 0, false, true);
        CHECK(!trace.incomplete);
        return trace.pairs;
    };
    append({0, 0, 0}, {10, 10, 10});
    append({13, 14, 0}, {10, 10, 10});
    CHECK(scan(4.9) == 0 && scan(5) == 0 && scan(5.1) == 1);
    test = {};
    trace.reset();
    // Real cutout with an inner wall. The insert is 3 mm from the nearest rim.
    test = std::get<PatternGeometry>(generate_pattern({room[0], rect(20, 10, 60, 60)}, single));
    trace.probes.emplace_back().end = test.mesh.triangles.size();
    append({23, 20, 1}, {30, 20, 3});
    CHECK(scan() == 0 && trace.self_intersections == 0);
    CHECK(scan(3) == 0 && scan(3.01) == 1);
    test = {};
    trace.reset();
    // Matching intersection chords have no strictly interior edge piercings.
    test.mesh.vertices = {{-2, -1, 0}, {2, -1, 0}, {0, 1, 0}, {-2, 0, -1}, {2, 0, -1}, {0, 0, 1}};
    test.mesh.triangles = {{0, 1, 2}, {3, 4, 5}};
    trace.probes.emplace_back().end = 2;
    CHECK(scan() == 0 && trace.self_intersections == 1);
    test = {};
    trace.reset();
    // Skew closest edges. No vertex projects into the opposite triangle.
    test.mesh.vertices = {{-4, 0, 0}, {4, 0, 0}, {0, 0, -4}, {0, -4, 2}, {0, 4, 2}, {0, 0, 6}};
    test.mesh.triangles = {{0, 1, 2}, {3, 4, 5}};
    trace.probes.emplace_back().end = 1;
    trace.probes.emplace_back().first = 1;
    trace.probes.back().end = 2;
    CHECK(scan(2) == 0 && scan(2.1) == 1);
    test = {};
    trace.reset();
    // A panel split around a void and an insert wholly inside the void.
    append({0, 0, 0}, {10, 10, 10});
    append({20, 0, 0}, {10, 10, 10}, false);
    append({12, 2, 2}, {6, 6, 6});
    trace.analyze(test);
    CHECK(trace.pairs == 1);
    CHECK(scan() == 0 && scan(2) == 0 && scan(2.1) == 1);
    append({2, 2, 2}, {2, 2, 2});
    CHECK(scan() == 1);
    test = {};
    trace.reset();
    append({0, 0, 0}, {10, 10, 10});
    append({10, 0, 0}, {10, 10, 10});
    CHECK(scan() == 0 && scan(.1) == 1);
    test = {};
    trace.reset();
    append({0, 0, 0}, {10, 10, 10});
    append({0, 0, 0}, {10, 10, 10});
    CHECK(scan() == 1);
    test = {};
    trace.reset();
    append({0, 0, 0}, {10, 10, 10});
    append({5, 2, 1}, {10, 10, 10}, false);
    CHECK(scan() == 0 && trace.self_intersections == 1 && trace.probes.front().conflict);
    CHECK(trace.conflict_edges.size() == 6);
    trace.analyze(test, 1, 0, 0, true, true);
    CHECK(trace.incomplete && !trace.compact(test));
}
void inspection() {
    precise_checks();
    Inspection trace;
    trace.layer = 1;
    auto g = single;
    g.width_mm = 24;
    g.depth_mm = 19;
    g.repeat.fit = true;
    g.repeat.gap_v_mm = 4;
    auto run = [&] {
        return std::get<PatternGeometry>(generate_pattern(room, g, 64 * 1024 * 1024, &trace));
    };
    auto fit = run();
    CHECK(fit.occupied_tiles == 16);
    CHECK(std::abs(solid(fit) - 94 * 68 * 5) < 1e-6);
    trace.analyze(fit);
    CHECK(!trace.pairs && !trace.incomplete);
    CHECK(trace.probes.size() == 16);
    g.repeat.row_percent = 50;
    auto shifted = run();
    CHECK(shifted.occupied_tiles == 18);
    CHECK(std::abs(trace.probes[4].center.x + 1) < 1e-7);
    g.repeat.row_percent = 0;
    auto& layer = g.stack.rows.emplace_back();
    layer.kind = SourceKind::spline;
    layer.guides.push_back({{0, 0, 0}, {0, 80, 0}});
    layer.radius = 100;
    layer.move.z = 5;
    auto weighted = run();
    CHECK(trace.cache.misses == 16 && trace.cache.hits == 0 && trace.guides.size() == 97);
    CHECK(trace.probes[0].reading.state == SampleState::applied);
    CHECK(std::abs(trace.probes[0].reading.weight - .8825) < 1e-9);
    layer.radius = 50;
    auto changed = run();
    CHECK(changed.mesh != weighted.mesh && trace.cache.hits == 16 && !trace.cache.misses);
    CHECK(changed.mesh == std::get<PatternGeometry>(generate_pattern(room, g)).mesh);
    layer.guides[0].a.x = 15;
    auto moved = run();
    CHECK(trace.cache.misses == 16 && changed.mesh != moved.mesh);
    layer.selection = Selection::threshold;
    run();
    CHECK(trace.probes[3].reading.state == SampleState::rejected);
    layer.selection = Selection::transform_only;
    layer.chance = 1;
    run();
    CHECK(std::any_of(trace.probes.begin(), trace.probes.end(),
                      [](auto& p) { return p.reading.state == SampleState::skipped; }));
    layer = {};
    layer.scale.x = 20;
    g.edges.smooth = g.edges.explicit_normals = true;
    g.surface.maps[0].mode = Mapping::continuous;
    auto collisions = run();
    trace.analyze(collisions);
    CHECK(trace.pairs == 12 && !trace.incomplete && trace.probes[0].conflict);
    auto filtered = collisions;
    trace.analyze(filtered, 8000000, 0, 0, true);
    CHECK(trace.compact(filtered) && filtered.occupied_tiles == 8 && solid(filtered) > 0);
    CHECK(filtered.mesh.triangles.size() == 96 && filtered.mesh.vertices.size() == 64);
    CHECK(filtered.normals.size() == 96 && filtered.smoothing.size() == 96 &&
          filtered.surfaces.size() == 8);
    for (size_t i = 0; i < 8; ++i)
        CHECK(filtered.surfaces[i].first_face == i * 12);
    g.edges = {};
    g.surface = {};
    trace.analyze(filtered);
    CHECK(!trace.incomplete && !trace.pairs);
    auto unchanged = collisions.mesh;
    run();
    trace.analyze(collisions, 0, 0, 0, true);
    CHECK(!trace.compact(collisions) && collisions.mesh == unchanged);
    CHECK(trace.incomplete);
    layer.scale = {};
    layer.turn.z = 45;
    layer.scale.x = -60;
    layer.scale.y = -60;
    auto apart = run();
    trace.analyze(apart);
    CHECK(trace.pairs == 0);
    // AABB overlap without solid contact. Long parallel slats separate on their short axis.
    layer.scale = {50, -70, 0};
    auto slats = std::get<PatternGeometry>(
        generate_pattern({rect(0, 0, 100, 17)}, g, 64 * 1024 * 1024, &trace));
    trace.analyze(slats);
    CHECK(slats.occupied_tiles == 4 && trace.pairs == 0 && !trace.incomplete);
    layer = {};
    g.repeat.count = 2;
    g.repeat.by = RepeatBy::columns;
    g.repeat.step = {-25.5, 0, 5};
    auto touching = run();
    trace.analyze(touching);
    CHECK(!trace.pairs);
    trace.analyze(touching, 8000000, .1);
    CHECK(trace.pairs == 8);
    trace.analyze(touching, 8000000, -1);
    CHECK(trace.incomplete && !trace.compact(touching));
    trace.analyze(touching, 8000000, 0, 1e6, true);
    CHECK(trace.compact(touching) && touching.mesh.vertices.empty() &&
          touching.mesh.triangles.empty());
    g.repeat.step.z = 4.5;
    auto stacked = run();
    trace.analyze(stacked);
    CHECK(trace.pairs == 8);
    g.repeat.count = 0;
    layer.kind = SourceKind::camera;
    layer.eye = {0, 0, 50};
    layer.forward = {0, 0, -1};
    layer.radius = 100;
    run();
    CHECK(trace.guides.size() == 1 && trace.guides[0].b.z == -50 &&
          trace.probes[0].reading.weight == .5);
    layer.muted = true;
    run();
    CHECK(trace.probes[0].reading.state == SampleState::inactive);
    layer = {};
    layer.kind = SourceKind::pivot;
    layer.guides.push_back({{0, 0, 0}, {0, 0, 0}});
    run();
    run();
    CHECK(trace.cache.hits == 16);
    layer.world = true;
    run();
    CHECK(trace.cache.hits == 0);
    g.stack.surface.origin.x = 12;
    run();
    CHECK(trace.cache.hits == 0);
    layer.projection = Projection::xyz;
    run();
    CHECK(trace.cache.hits == 0 && trace.guides.size() == 145);
    g.repeat.gap_v_mm = -1;
    CHECK(!g.repeat.valid());
    g.repeat.gap_v_mm = 0;
    g.repeat.row_percent = NAN;
    CHECK(!g.repeat.valid());
}
void edges() {
    auto g = single;
    auto& e = g.edges;
    e.profile = EdgeProfile::chamfer;
    e.width = 1;
    g.surface.maps[0].mode = Mapping::panel;
    g.surface.weighted = true;
    g.surface.palette[0] = {8, 1};
    auto out = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(out.mesh.triangles.size() == 20 && out.mesh.vertices.size() == 12);
    CHECK(std::abs(solid(out) - (40000 - 180 + 4. / 3)) < 1e-6);
    CHECK(out.surfaces[0].uv.triangles.size() == 20);
    for (auto id : out.surfaces[0].materials)
        CHECK(id == 7);
    e.profile = EdgeProfile::bevel;
    e.depth = 2;
    e.bottom = true;
    auto bevel = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(std::abs(solid(bevel) - (40000 - 4 * (180 - 4. / 3))) < 1e-6);
    e.profile = EdgeProfile::round;
    e.segments = 6;
    e.smooth = e.explicit_normals = true;
    auto round = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(solid(round) > solid(out) && solid(round) < 40000);
    CHECK(round.mesh.triangles.size() == 108 && round.normals.size() == 108);
    CHECK(round.smoothing.size() == 108 && round.reduced_edges == 0);
    bool blended = false;
    for (auto& tri : round.normals)
        for (auto n : tri) {
            CHECK(std::abs(n.x * n.x + n.y * n.y + n.z * n.z - 1) < 1e-8);
            blended |= n.z > .1 && n.z < .9;
        }
    CHECK(blended);
    std::map<std::pair<int, unsigned>, unsigned> shared;
    for (std::size_t i = 0; i < round.mesh.triangles.size(); ++i) {
        auto chart = round.rim_chart.at(i);
        if (!chart)
            continue;
        for (int j = 0; j < 3; ++j) {
            auto v = round.mesh.triangles[i][j], uv = round.surfaces[0].uv.triangles[i][j];
            auto [it, created] = shared.emplace(std::pair{int(chart), v}, uv);
            CHECK(created || it->second == uv);
        }
    }
    CHECK(shared.size() == 56);
    e.bias = 100;
    auto flat = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(flat.mesh == round.mesh && flat.smoothing == round.smoothing &&
          flat.normals != round.normals);
    for (auto& n : flat.normals)
        CHECK(n[0] == n[1] && n[1] == n[2]);
    e.bias = 0;
    auto hole = room;
    hole.push_back(rect(20, 15, 60, 30));
    auto cut = std::get<PatternGeometry>(generate_pattern(hole, g));
    CHECK(cut.hard_edges == 0 && solid(cut) > 0);
    CHECK(cut.mesh == std::get<PatternGeometry>(generate_pattern(hole, g)).mesh);
    e.width = 100;
    CHECK(std::get<PatternGeometry>(generate_pattern(room, g)).reduced_edges == 1);
    CHECK(std::get<PatternError>(generate_pattern(room, g, 200)) == PatternError::budget);
    e.width = 1;
    g.stack.rows.emplace_back().turn = {5, 10, 20};
    g.clip_after = true;
    auto tilt = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(solid(tilt) > 0 && tilt.hard_edges > 0 && tilt.hard_edges == tilt.occupied_tiles);
    g.clip_after = false;
    g.width_mm = 24;
    g.depth_mm = 12;
    g.angle_degrees = 19;
    g.surface.maps[1].mode = Mapping::continuous;
    for (int id = 0; id < 20; ++id) {
        g.distribution.pattern = PatternId(id);
        auto sample = std::get<PatternGeometry>(generate_pattern(hole, g));
        CHECK(solid(sample) > 0);
        for (auto& range : sample.surfaces)
            for (int ch : {0, 1}) {
                auto& uv = range.map(ch);
                for (auto t : uv.triangles) {
                    auto a = uv.vertices.at(t[0]), b = uv.vertices.at(t[1]),
                         c = uv.vertices.at(t[2]);
                    CHECK((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0);
                }
            }
    }
    e.width = NAN;
    CHECK(!e.valid());
    e.width = 1;
    e.segments = 17;
    CHECK(!e.valid());
    e.segments = 4;
    e.bias = -1;
    CHECK(std::get<PatternError>(generate_pattern(room, g)) == PatternError::invalid_dimensions);
}
void surfaces() {
    auto g = single;
    auto& s = g.surface;
    auto original = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(original.surfaces.empty());
    s.maps[0] = {Mapping::continuous, {50, 20, 0}};
    s.maps[1] = {Mapping::panel, {100, 80, 0}};
    s.maps[3] = {Mapping::continuous, {40, 80, 90}, {2, 3, 0}};
    s.weighted = true;
    CHECK(!s.valid());
    s.palette[0] = {4, 1};
    auto mapped = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(mapped.mesh == original.mesh && mapped.surfaces.size() == 1);
    auto& r = mapped.surfaces.front();
    CHECK(r.map(2).vertices.empty() && r.uv.vertices.size() == 24 && r.materials.size() == 12);
    CHECK(r.uv.triangles.size() == 12 && r.map(3).triangles.size() == 12);
    for (std::size_t i = 0; i < 12; ++i) {
        CHECK(r.materials[i] == 3);
        auto f = mapped.mesh.triangles[i];
        if (mapped.mesh.vertices[f[0]].z != 5 || mapped.mesh.vertices[f[1]].z != 5 ||
            mapped.mesh.vertices[f[2]].z != 5)
            continue;
        for (int j = 0; j < 3; ++j) {
            auto p = mapped.mesh.vertices[f[j]];
            auto uv = [&](int ch) {
                auto& map = r.map(ch);
                return map.vertices.at(map.triangles.at(i)[j]);
            };
            CHECK(uv(0).x == p.x / 50 && uv(0).y == p.y / 20);
            CHECK(uv(1).x == (p.x - 50) / 100 && uv(1).y == (p.y - 40) / 80);
            CHECK(std::abs(uv(3).x - (2 - p.y / 40)) < 1e-10 &&
                  std::abs(uv(3).y - (3 + p.x / 80)) < 1e-10);
        }
    }
    CHECK(std::get<PatternError>(generate_pattern(room, g, 750)) == PatternError::budget);
    s.maps[0].jitter = {1, 2, 20};
    s.maps[0].offset.z = 45;
    auto random = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(random.surfaces[0].uv != r.uv && random.surfaces[0].map(1) == r.map(1));
    CHECK(random.surfaces[0].uv ==
          std::get<PatternGeometry>(generate_pattern(room, g)).surfaces[0].uv);
    ++s.seed;
    CHECK(random.surfaces[0].uv !=
          std::get<PatternGeometry>(generate_pattern(room, g)).surfaces[0].uv);
    s.palette[1] = {10, 3};
    auto cut = room;
    cut.push_back(rect(20, 25, 60, 30));
    g.clip_after = true;
    g.stack.rows.emplace_back().turn = {7, -12, 16};
    for (int id = 0; id < 20; ++id) {
        g.distribution.pattern = PatternId(id);
        g.width_mm = 24;
        g.depth_mm = 12;
        g.angle_degrees = 19;
        auto f = std::get<PatternGeometry>(generate_pattern(cut, g));
        std::size_t first = 0;
        for (auto& range : f.surfaces) {
            CHECK(range.first_face == first);
            for (auto mat : range.materials)
                CHECK(mat == range.materials[0]);
            first += range.materials.size();
            for (auto ch : {0, 1, 3}) {
                const auto& uv = range.map(ch);
                CHECK(uv.triangles.size() == range.materials.size());
                for (auto t : uv.triangles) {
                    auto a = uv.vertices.at(t[0]), b = uv.vertices.at(t[1]),
                         c = uv.vertices.at(t[2]);
                    CHECK((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0);
                }
            }
        }
        CHECK(first == f.mesh.triangles.size());
    }
    g = single;
    g.width_mm = 2;
    g.depth_mm = 2;
    g.gap_mm = 1;
    s.weighted = true;
    s.palette[0] = {4, 1};
    s.palette[1] = {10, 3};
    auto mixed = std::get<PatternGeometry>(generate_pattern(room, g));
    int hit = 0;
    for (auto& row : mixed.surfaces)
        hit += row.materials[0] == 3;
    CHECK(hit > 160 && hit < 300);
    // A hole cuts the middle panel into two islands. They keep the same panel frame.
    g.width_mm = 32;
    g.depth_mm = 80;
    g.gap_mm = 2;
    s.maps[0] = {Mapping::panel, {32, 80, 0}};
    auto split = std::get<PatternGeometry>(generate_pattern({room[0], rect(20, 5, 60, 30)}, g));
    CHECK(split.surfaces.size() == 3);
    auto& center = split.surfaces[1];
    bool below = false, above = false;
    for (std::size_t i = 0; i < center.materials.size(); ++i) {
        CHECK(center.materials[i] == center.materials.front());
        auto tri = split.mesh.triangles[center.first_face + i];
        auto top = [&](unsigned j) { return split.mesh.vertices[tri[j]].z == 5; };
        if (!top(0) || !top(1) || !top(2))
            continue;
        auto p = split.mesh.vertices[tri[0]];
        below |= p.y <= 5;
        above |= p.y >= 35;
        auto v = center.uv.vertices[center.uv.triangles[i][0]];
        CHECK(std::abs(v.x - (p.x - 50) / 32) < 1e-10 && std::abs(v.y - (p.y - 40) / 80) < 1e-10);
    }
    CHECK(above && below);
    s.palette[0].id = 0;
    CHECK(!s.valid());
    s.palette[0].id = 1;
    s.maps[0].size.x = NAN;
    CHECK(!s.valid());
    s.maps[0].size.x = 25;
    s.maps[3].jitter.z = 100;
    CHECK(!s.valid());
    CHECK(std::get<PatternError>(generate_pattern(room, g)) == PatternError::invalid_dimensions);
}
void variants() {
    PanelPattern g;
    g.distribution.pattern = PatternId::motif;
    auto& m = g.motif;
    m.width = 50;
    m.depth = 40;
    auto& e = m.elements.emplace_back();
    e.center = {25, 20, 0};
    e.size = {40, 30, 1};
    e.mesh.vertices = {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}};
    e.mesh.triangles = {{0, 1, 2}, {0, 2, 3}};
    e.visible = {3, 6};
    e.weight = 3;
    e.materials = {6, 9};
    e.uv.vertices = {{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}, {-1, 2, 0}};
    e.uv.triangles = {{0, 1, 2}, {4, 2, 3}};
    // A bend across the captured diagonal must interpolate each of its two UV charts separately.
    auto swept = g;
    swept.path.enabled = true;
    swept.path.height = 40;
    swept.thickness_mm = 2;
    auto captured =
        std::get<PatternGeometry>(generate_pattern({{{0, 0}, {25, 0}, {25, 25}}}, swept));
    CHECK(captured.surfaces.size() == 1 && captured.mesh.triangles.size() == 6);
    auto& skin = captured.surfaces.front();
    CHECK(skin.materials == std::vector<std::uint16_t>({6, 6, 6, 9, 9, 9}));
    CHECK(skin.uv.triangles.size() == 6);
    bool seamA = false, seamB = false;
    for (std::size_t i = 0; i < 6; ++i)
        for (int j = 0; j < 3; ++j) {
            auto v = captured.mesh.vertices.at(captured.mesh.triangles[i][j]);
            auto uv = skin.uv.vertices.at(skin.uv.triangles[i][j]);
            if (v == Point{24, 1, 20}) {
                seamA |= uv == Point{.5, .5, 0};
                seamB |= uv == Point{0, 1.5, 0};
            }
        }
    CHECK(seamA && seamB);
    swept.path.bend = Bend::rigid;
    auto rigidCapture =
        std::get<PatternGeometry>(generate_pattern({{{0, 0}, {25, 0}, {25, 25}}}, swept));
    CHECK(rigidCapture.mesh.triangles.size() == 2 &&
          rigidCapture.surfaces.front().materials == e.materials);
    auto a = rigidCapture.mesh.vertices[0], b = rigidCapture.mesh.vertices[1];
    CHECK(std::abs(std::hypot(a.x - b.x, a.y - b.y) - 40) < 1e-6);
    swept.path.split_corners = true;
    CHECK(std::get<PatternError>(generate_pattern({{{0, 0}, {25, 0}, {25, 25}}}, swept)) ==
          PatternError::empty);
    auto& other = e.alternatives.emplace_back(e);
    other.weight = 1;
    other.materials = {16, 19};
    other.mesh.vertices[0].z = 1;
    CHECK(m.valid());
    int hits = 0, changed = 0;
    for (int i = -5000; i < 5000; ++i) {
        PanelKey key{-11, i};
        auto& choice = e.choose(key, 8);
        hits += &choice == &other;
        changed += &choice != &e.choose(key, 9);
        CHECK(&choice == &e.choose(key, 8));
    }
    CHECK(hits > 2300 && hits < 2700 && changed > 3000);
    e.weight = 0;
    auto result = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(result.surfaces.size() == 4);
    for (std::size_t i = 0; i < 4; ++i) {
        auto& range = result.surfaces[i];
        CHECK(range.first_face == 2 * i && range.materials == other.materials && range.uv == e.uv);
    }
    CHECK(std::get<PatternError>(generate_pattern(room, g, 900)) == PatternError::budget);
    g.surface.maps[0].mode = Mapping::panel;
    g.surface.maps[2].mode = Mapping::continuous;
    g.surface.weighted = true;
    g.surface.palette[0] = {45, 1};
    auto preserved = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(preserved.surfaces[0].uv == e.uv && preserved.surfaces[0].materials == other.materials);
    CHECK(!preserved.surfaces[0].map(2).vertices.empty());
    g.surface.replace_ids = true;
    auto idsOnly = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(idsOnly.surfaces[0].uv == e.uv && idsOnly.surfaces[0].materials[1] == 44);
    g.surface.replace_ids = false;
    g.surface.replace_uv = true;
    auto mapOnly = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(mapOnly.surfaces[0].materials == other.materials && mapOnly.surfaces[0].uv != e.uv);
    g.surface.replace_ids = true;
    auto replaced = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(replaced.surfaces[0].uv != e.uv && replaced.surfaces[0].materials[1] == 44);
    other.weight = 0;
    CHECK(!m.valid());
    e.weight = 1;
    CHECK(&e.choose({0, 0}, 0) == &e);
    other.weight = -1;
    CHECK(!m.valid());
    other.weight = 1;
    other.uv.triangles[0][1] = 100;
    CHECK(!m.valid());
    other.uv = e.uv;
    other.uv.vertices[1].x = NAN;
    CHECK(!m.valid());
    other.uv = e.uv;
    other.materials.clear();
    other.materials.push_back(3);
    CHECK(!m.valid());
    other.materials.clear();
    auto copy = other;
    e.alternatives.resize(7, copy);
    CHECK(m.valid());
    e.alternatives.push_back(copy);
    CHECK(!m.valid());
}
void motifs() {
    PanelPattern g;
    g.distribution.pattern = PatternId::motif;
    CHECK(std::get<PatternError>(generate_pattern(room, g)) == PatternError::invalid_dimensions);
    auto& m = g.motif;
    m.width = 50;
    m.depth = 40;
    Element a;
    a.center = {12, 20, 0};
    a.size = {20, 36, 5};
    Element b = a;
    b.id = 1;
    b.center = {36, 20, 0};
    b.size = {30, 18, 5};
    b.angle = 90;
    m.elements = {a, b};
    auto panels = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(panels.occupied_tiles == 8);
    verify(panels, 4 * (20 * 36 + 30 * 18));
    m.elements[0].variation = {25, 40, 50};
    auto variant = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(variant.mesh != panels.mesh && solid(variant) > 0);
    CHECK(variant.mesh == std::get<PatternGeometry>(generate_pattern(room, g)).mesh);
    g.distribution.seed = 17;
    CHECK(variant.mesh != std::get<PatternGeometry>(generate_pattern(room, g)).mesh);
    auto dims = m.elements[0].dimensions({-3, 6}, 17);
    CHECK(dims.x >= 15 && dims.x <= 20 && dims.y >= 21.6 && dims.y <= 36 && dims.z >= 2.5 &&
          dims.z <= 5);
    m.elements[0].id = 1;
    CHECK(!m.valid());
    m.elements = {a};
    auto& e = m.elements[0];
    e.center = {25, 20, 0};
    e.size = {50, 40, 10};
    e.mesh.vertices = {{-1, 0, 0}, {1, 0, 0}, {-1, 2, 0}, {-1, 0, 3}};
    e.mesh.triangles = {{0, 2, 1}, {0, 1, 3}, {1, 2, 3}, {2, 0, 3}};
    e.visible = {7, 7, 7, 7};
    CHECK(!m.valid() && normalize_element(e.mesh) && m.valid());
    auto tiles = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(tiles.occupied_tiles == 4 && tiles.mesh.triangles.size() == 16);
    CHECK(std::abs(solid(tiles) - 4 * 50 * 40 * 10 / 6.) < 1e-5);
    auto holed = room;
    holed.push_back(rect(10, 10, 5, 5));
    CHECK(std::get<PatternGeometry>(generate_pattern(holed, g)).occupied_tiles == 3);
    auto notched =
        Boundary{{{0, 0}, {100, 0}, {100, 80}, {0, 80}, {0, 30}, {15, 30}, {15, 20}, {0, 20}}};
    CHECK(std::get<PatternGeometry>(generate_pattern(notched, g)).occupied_tiles == 3);
    CHECK(std::get<PatternError>(generate_pattern(room, g, 50)) == PatternError::budget);
    auto& l = g.stack.rows.emplace_back();
    l.move = {10, 0, 0};
    CHECK(std::get<PatternGeometry>(generate_pattern(room, g)).occupied_tiles == 4);
    g.clip_after = true;
    CHECK(std::get<PatternGeometry>(generate_pattern(room, g)).occupied_tiles == 2);
    l.move = {50, 0, 0};
    CHECK(std::get<PatternGeometry>(generate_pattern(room, g)).occupied_tiles == 4);
    l.move = {};
    l.turn = {10, 20, 25};
    e.size = {20, 15, 10};
    auto posed = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(std::abs(solid(posed) - 2000) < 1e-6);
    g.repeat.count = 2;
    g.repeat.omit[1] = true;
    CHECK(std::get<PatternGeometry>(generate_pattern(room, g)).occupied_tiles == 2);
    g.angle_degrees = 18;
    CHECK(std::holds_alternative<PatternGeometry>(generate_pattern(room, g)));
    e.visible[0] = 8;
    CHECK(!m.valid());
    e.visible[0] = 7;
    e.mesh.triangles[0][0] = 42;
    CHECK(!m.valid() && !normalize_element(e.mesh));
    e = a;
    m.width = 0.1;
    m.depth = 0.1;
    CHECK(std::get<PatternError>(generate_pattern(room, g)) == PatternError::work_limit);
    e.variation.z = 100;
    CHECK(!m.valid());
    e = a;
    e.angle = NAN;
    CHECK(!m.valid());
    m.elements.resize(33);
    CHECK(!m.valid());
}
void layers() {
    PanelPattern g = single;
    auto original = std::get<PatternGeometry>(generate_pattern(room, g)).mesh;
    auto& stack = g.stack;
    stack.rows.emplace_back();
    auto& l = stack.rows.front();
    l.kind = SourceKind::spline;
    l.muted = true;
    CHECK(std::get<PatternGeometry>(generate_pattern(room, g)).mesh == original);
    l.muted = false;
    l.chance = 0;
    CHECK(std::get<PatternGeometry>(generate_pattern(room, g)).mesh == original);
    l.chance = 100;
    CHECK(!stack.valid());
    l.guides = {{{0, 0, 15}, {0, 100, 15}}};
    l.radius = 100;
    l.scale = {0, 0, -50};
    verify(std::get<PatternGeometry>(generate_pattern(room, g)), 8000, 3.75);
    Frame pose;
    auto sample = [&](Point p, PanelKey k = {0, 0}) {
        return stack.evaluate(k, p, {0, 0}, {100, 80}, pose);
    };
    l.projection = Projection::xyz;
    CHECK(sample({0, 20, 0}) && std::abs(pose.z.z - 0.575) < 1e-10);
    l.kind = SourceKind::pivot;
    l.guides[0].b = l.guides[0].a;
    l.projection = Projection::xy;
    l.curve = Curve::smooth;
    CHECK(sample({25, 0, 0}) && pose.z.z == 1 - 0.5 * 0.84375);
    l.invert = true;
    l.high = 50;
    CHECK(sample({25, 0, 0}) && pose.z.z == 1);
    l.low = 50;
    CHECK(!stack.valid());
    l = Layer{};
    l.kind = SourceKind::grid;
    l.radius = 50;
    l.selection = Selection::threshold;
    CHECK(sample({50, 0, 0}) && !sample({25, 0, 0}));
    l.kind = SourceKind::image;
    l.image = {2, 1, {0, 255}};
    CHECK(!sample({0, 0, 0}) && sample({100, 80, 0}));
    l.kind = SourceKind::camera;
    l.eye = {0, 0, 20};
    l.forward = {0, 0, -2};
    CHECK(sample({0, 0, 0}) && !sample({0, 0, 21}) && !sample({0, 0, -10}));
    l = Layer{};
    l.level = 50;
    l.selection = Selection::ordered;
    int count = 0;
    for (int i = -2; i < 2; i++)
        for (int j = -2; j < 2; j++)
            count += sample({}, {i, j});
    CHECK(count == 8);
    l.kind = SourceKind::random;
    l.selection = Selection::probability;
    l.chance = 50;
    count = 0;
    for (int i = 0; i < 1000; i++) {
        bool selected = sample({}, {i, 0});
        CHECK(selected == sample({}, {i, 0}));
        count += selected;
    }
    CHECK(count > 670 && count < 830);
    l = Layer{};
    l.world = true;
    l.move = {4, 6, 0};
    stack.surface = {{0, 2, 0}, {3, 0, 0}, {0, 0, 1}, {10, 0, 0}};
    CHECK(stack.valid() && sample({}) && pose.origin.x == 3 &&
          std::abs(pose.origin.y - 4. / 3) < 1e-10);
    l.move = {};
    l.turn = {0, 0, 90};
    CHECK(sample({}) && std::abs(pose.x.y + 2. / 3) < 1e-10);
    stack.surface.z = {};
    CHECK(!stack.valid());
    stack.surface = {};
    l = Layer{};
    l.turn.x = 90;
    auto tilted = std::get<PatternGeometry>(generate_pattern(room, g));
    CHECK(valid_triangles(tilted.mesh));
    CHECK(std::abs(std::max_element(tilted.mesh.vertices.begin(), tilted.mesh.vertices.end(),
                                    [](Point a, Point b) { return a.z < b.z; })
                       ->z -
                   40) < 1e-8);
    l.turn.x = 0;
    l.scale.x = -100;
    CHECK(!stack.valid());
    l = Layer{};
    l.move.z = 10;
    stack.rows.emplace_back();
    CHECK(!stack.valid());
    stack.rows[1].id = 2;
    stack.rows[1].scale.z = -50;
    CHECK(stack.valid() && sample({}) && pose.origin.z == 5);
    std::swap(stack.rows[0], stack.rows[1]);
    CHECK(sample({}) && pose.origin.z == 10);
    stack.rows.resize(17);
    CHECK(!stack.valid());
}
void shading_pressure(bool benchmark) {
    PatternGeometry panel;
    auto& mesh = panel.mesh;
    constexpr unsigned side = 160;
    for (unsigned y = 0; y <= side; ++y)
        for (unsigned x = 0; x <= side; ++x)
            mesh.vertices.push_back({double(x), double(y), x % 2 ? .2 : 0.});
    for (unsigned y = 0; y < side; ++y)
        for (unsigned x = 0; x < side; ++x) {
            auto a = y * (side + 1) + x, b = a + side + 1;
            mesh.triangles.push_back({a, a + 1, b});
            mesh.triangles.push_back({b, a + 1, b + 1});
        }
    EdgeSettings opts;
    opts.smooth = opts.explicit_normals = true;
    PatternError reason{};
    std::vector<double> times;
    for (int iteration = 0; iteration < (benchmark ? 21 : 1); ++iteration) {
        panel.smoothing.clear();
        panel.normals.clear();
        size_t budget = 16000000, work = 16000000;
        auto start = std::chrono::steady_clock::now();
        CHECK(detail::shade(panel, 0, 0, opts, budget, work, reason));
        times.push_back(
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
                .count());
        CHECK(panel.normals.size() == mesh.triangles.size());
        for (size_t i = 0; i < panel.normals.size(); ++i)
            for (int k = 0; k < 3; ++k) {
                auto x = mesh.triangles[i][k] % (side + 1);
                auto n = panel.normals[i][k];
                CHECK(panel.smoothing[i] && std::abs(n.y) < 1e-10 && n.z > .98);
                CHECK(std::abs(n.x / n.z - (x == 0 ? -.2 : x == side ? .2 : 0.)) < 1e-10);
            }
    }
    // A fan can fill every slot in the local corner buffer. Reject the next face.
    for (unsigned spokes : {128u, 129u}) {
        PatternGeometry fan;
        fan.mesh.vertices.push_back({0, 0, 0});
        for (unsigned i = 0; i < spokes; ++i) {
            auto theta = 2 * std::acos(-1.) * i / spokes;
            fan.mesh.vertices.push_back({std::cos(theta), std::sin(theta), 0});
            fan.mesh.triangles.push_back({0, i + 1, (i + 1) % spokes + 1});
        }
        size_t budget = 16000000, work = 16000000;
        auto ok = detail::shade(fan, 0, 0, opts, budget, work, reason);
        if (spokes == 128) {
            CHECK(ok && fan.normals.size() == spokes);
            for (auto& face : fan.normals)
                CHECK(face[0].z > .999999);
        } else
            CHECK(!ok && reason == PatternError::work_limit);
    }
    // Stop independently during adjacency, smoothing and weighted normal construction.
    for (int cutoff : {1, 210, 410}) {
        panel.smoothing.clear();
        panel.normals.clear();
        size_t work = 16000000, budget = 16000000;
        int polls = 0;
        CHECK(!detail::shade(panel, 0, 0, opts, budget, work, reason,
                             [&] { return ++polls == cutoff; }));
        CHECK(reason == PatternError::cancelled && polls == cutoff);
    }
    std::sort(times.begin(), times.end());
    std::cout << "Shading 51200 faces median ms " << times[times.size() / 2] << std::endl;
}
void limits() {
    CHECK(std::get<PatternError>(generate_pattern(room, single, 1)) == PatternError::budget);
    CHECK(std::get<PatternError>(generate_pattern(room, {0.1, 0.1, 1, 0.1})) ==
          PatternError::work_limit);
    CHECK(std::get<Error>(generate_pattern({Ring(129)})) == Error::limit);
    CHECK(std::get<Error>(generate_pattern({rect(100000, 0, 1, 2)})) == Error::limit);
    CHECK(
        std::get<PatternError>(generate_pattern({{{0, 5}, {5, 5}, {5, 0}, {6, 0}, {6, 6}, {0, 6}}},
                                                {1, 1, 5, 10})) == PatternError::empty);
}
} // namespace
int main(int argc, char** argv) {
    CHECK(argc == 2);
    std::string_view suite(argv[1]);
    if (suite == "shading" || suite == "shading_benchmark")
        shading_pressure(suite == "shading_benchmark");
    else if (suite == "clipping")
        clipping();
    else if (suite == "invalid")
        invalid();
    else if (suite == "pattern")
        pattern();
    else if (suite == "distribution")
        distribution();
    else if (suite == "expanded")
        expanded();
    else if (suite == "polygon")
        polygon();
    else if (suite == "openings")
        openings();
    else if (suite == "continuity")
        continuity_tests();
    else if (suite == "direct")
        direct_tests();
    else if (suite == "conform")
        projection_tests();
    else if (suite == "seam_edits")
        seam_edits();
    else if (suite == "bending")
        bending();
    else if (suite == "path")
        paths();
    else if (suite == "procedural")
        procedural();
    else if (suite == "pressure" || suite == "pressure_benchmark" || suite == "pressure_soak")
        pressure_tests(suite == "pressure" ? 24 : suite == "pressure_benchmark" ? 1200 : 12000);
    else if (suite == "sustained" || suite == "sustained_benchmark")
        sustained_edits(suite == "sustained_benchmark");
    else if (suite == "single_benchmark")
        single_benchmark();
    else if (suite == "scale_benchmark")
        scale_benchmark();
    else if (suite == "execution" || suite == "execution_benchmark")
        execution_tests(suite == "execution_benchmark");
    else if (suite == "viewport")
        viewport_tests();
    else if (suite == "projection_benchmark")
        projection_benchmark();
    else if (suite == "collision_benchmark")
        collision_benchmark();
    else if (suite == "inspection_benchmark")
        inspection_benchmark();
    else if (suite == "inspection")
        inspection();
    else if (suite == "edges")
        edges();
    else if (suite == "surfaces")
        surfaces();
    else if (suite == "variants")
        variants();
    else if (suite == "motifs")
        motifs();
    else if (suite == "layers")
        layers();
    else if (suite == "limits")
        limits();
    else
        return 1;
}

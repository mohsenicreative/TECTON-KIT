// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <map>
#include <string_view>
#include <tectonkit/generators/panel_grid.hpp>
#include <utility>

using namespace tectonkit;
namespace {
void check(bool passed, int line) {
    if (!passed) {
        std::cerr << "Check failed at line " << line << '\n';
        std::exit(EXIT_FAILURE);
    }
}
#define CHECK(...) check((__VA_ARGS__), __LINE__)

void geometry() {
    const auto m = std::get<Mesh>(generate_panel_grid({3, 2, 10, 20, 5, 2}));
    CHECK(m.vertices.size() == 48 && m.triangles.size() == 72);
    CHECK(m.vertices[0] == Point{0, 0, 0});
    CHECK(m.vertices[8] == Point{12, 0, 0});
    CHECK(m.vertices[24] == Point{0, 22, 0});
    CHECK(m.vertices[46] == Point{34, 42, 5});
    std::map<std::pair<unsigned, unsigned>, int> edges;
    for (auto [i, j, k] : m.triangles) {
        CHECK(i / 8 == j / 8 && i / 8 == k / 8);
        ++edges[{i, j}];
        ++edges[{j, k}];
        ++edges[{k, i}];
        const auto a = m.vertices[i], b = m.vertices[j], c = m.vertices[k];
        const auto origin = m.vertices[i / 8 * 8];
        const Point u{b.x - a.x, b.y - a.y, b.z - a.z}, v{c.x - a.x, c.y - a.y, c.z - a.z};
        const Point n{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
        CHECK(n.x * (a.x - origin.x - 5) + n.y * (a.y - origin.y - 10) + n.z * (a.z - 2.5) > 0);
    }
    CHECK(edges.size() == 216);
    for (auto [edge, count] : edges)
        CHECK(count == 1 && edges.contains({edge.second, edge.first}));
}

void validation() {
    constexpr auto inf = std::numeric_limits<double>::infinity();
    for (auto value : {0., -1., 0.0001, 1e9, inf, -inf, std::numeric_limits<double>::quiet_NaN()}) {
        for (auto field : {&PanelGrid::width_mm, &PanelGrid::depth_mm, &PanelGrid::thickness_mm,
                           &PanelGrid::gap_mm}) {
            PanelGrid g;
            g.*field = value;
            CHECK(std::get<PanelGridError>(generate_panel_grid(g)) ==
                  PanelGridError::invalid_input);
        }
    }
    for (auto g : {PanelGrid{0, 1}, PanelGrid{1, 0}})
        CHECK(std::get<PanelGridError>(generate_panel_grid(g)) == PanelGridError::invalid_input);
    CHECK(!valid_triangles({}));
    auto m = std::get<Mesh>(generate_panel_grid({}));
    m.triangles[0] = {0, 1, 8};
    CHECK(!valid_triangles(m));
    m.triangles[0] = {0, 1, 1};
    CHECK(!valid_triangles(m));
    m.triangles[0] = {0, 1, 2};
    m.vertices[2] = {1, 0, 0};
    CHECK(!valid_triangles(m));
    m.vertices[2] = {1, inf, 0};
    CHECK(!valid_triangles(m));
}

void limits() {
    constexpr auto big = std::numeric_limits<std::uint32_t>::max();
    CHECK(std::get<PanelGridError>(generate_panel_grid({big, big})) == PanelGridError::index_limit);
    CHECK(std::get<PanelGridError>(generate_panel_grid({2, 1, 1e8})) ==
          PanelGridError::extent_limit);
    CHECK(std::get<PanelGridError>(generate_panel_grid({2, 1}, 2 * panel_bytes - 1)) ==
          PanelGridError::budget);
    CHECK(std::holds_alternative<Mesh>(generate_panel_grid({2, 1}, 2 * panel_bytes)));
    CHECK(std::holds_alternative<Mesh>(generate_panel_grid({1, 1, 1e8, 0.001, 0.001, 0.001})));
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2)
        return EXIT_FAILURE;
    const std::string_view suite(argv[1]);
    if (suite == "geometry")
        geometry();
    else if (suite == "validation")
        validation();
    else if (suite == "limits")
        limits();
    else if (suite == "determinism") {
        const PanelGrid g{100, 100, 12.3, 5.1, 0.01, 0.2};
        const auto first = std::get<Mesh>(generate_panel_grid(g));
        CHECK(first == std::get<Mesh>(generate_panel_grid(g)));
    } else
        return EXIT_FAILURE;
}

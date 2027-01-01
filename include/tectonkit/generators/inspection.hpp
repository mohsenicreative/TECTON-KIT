// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/generators/pattern.hpp>
namespace tectonkit {
struct Probe {
    Point center;
    Reading reading;
    std::size_t first = 0, end = 0;
    bool conflict = false, excluded = false;
};
struct GuideLine {
    Point a, b;
};
class Execution;
struct CollisionFrame;
struct Inspection {
    Execution* execution = nullptr;
    int layer = 0;
    bool capture = true;
    DistanceCache cache;
    std::vector<Probe> probes;
    std::vector<GuideLine> guides;
    std::size_t pairs = 0, self_intersections = 0;
    std::size_t triangle_tests = 0, indexed_faces = 0, scratch_bytes = 0;
    std::size_t reused_panels = 0, index_hits = 0, box_panels = 0;
    std::vector<GuideLine> conflict_edges;
    bool incomplete = false;
    void reset();
    void prepare(const LayerStack&);
    // Inspect complete generated panels. Resolve in increasing minimum X order.
    void analyze(const PatternGeometry&, std::size_t work = 8000000, double clearance = 0,
                 double minimum_mm3 = 0, bool resolve = false, bool precise = false,
                 std::size_t index_budget = 16u << 20, const CollisionFrame* previous = nullptr);
    // Requires the matching generated geometry and ordered probes. No edits on incomplete scans.
    bool compact(PatternGeometry&);
};
// Only a complete non-removing inspection can serve as a negative-result cache.
struct CollisionFrame {
    PatternGeometry geometryResult;
    Inspection trace;
    double gap = 0, minimum = 0;
    bool complete = false;
    void scan(Execution&, const CollisionFrame* previous = nullptr);
};
} // namespace tectonkit

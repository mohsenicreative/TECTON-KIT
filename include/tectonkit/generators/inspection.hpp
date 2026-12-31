// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/generators/floor.hpp>
namespace tectonkit {
struct Probe {
    Point center;
    Reading reading;
    std::size_t first = 0, end = 0;
    bool conflict = false;
};
struct GuideLine {
    Point a, b;
};
class Execution;
struct Inspection {
    Execution* execution = nullptr;
    int layer = 0;
    bool capture = true;
    DistanceCache cache;
    std::vector<Probe> probes;
    std::vector<GuideLine> guides;
    std::size_t pairs = 0;
    bool incomplete = false;
    void reset();
    void prepare(const LayerStack&);
    void analyze(const Floor&, std::size_t work = 8000000);
};
} // namespace tectonkit

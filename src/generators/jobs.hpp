// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/generators/execution.hpp>
namespace tectonkit::detail {
struct Job {
    planar::Ring ring;
    PanelKey key;
    Frame pose;
    Point anchor;
    double height;
    int element;
    bool active;
    bool operator==(const Job&) const = default;
};
using Build = std::function<bool(const Job&, Floor&, std::size_t&, std::size_t&, FloorError&)>;
FloorResult run_jobs(const PanelPattern&, const planar::Boundary&, std::vector<Job>&, std::size_t,
                     Inspection&, const Build&);
} // namespace tectonkit::detail

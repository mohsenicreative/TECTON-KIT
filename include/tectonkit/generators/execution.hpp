// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <functional>
#include <stop_token>
#include <tectonkit/generators/inspection.hpp>

namespace tectonkit {
class PanelCache;
struct RunStats {
    std::size_t generated = 0, reused = 0, retained = 0, workers = 0;
};
class Execution {
  public:
    // Per evaluation. Only the coordinating thread calls the optional host poll.
    unsigned workers = 0; // Auto, at most eight including the caller.
    std::size_t cache_limit = 16 * 1024 * 1024;
    std::shared_ptr<const PanelCache> cache;
    std::stop_token stop;
    std::function<bool()> poll;
    RunStats stats;
    bool cancelled() const { return stop.stop_requested() || (poll && poll()); }
};
inline bool cancelled(Inspection* inspect) {
    return inspect && inspect->execution && inspect->execution->cancelled();
}
struct Instance {
    std::size_t prototype;
    Point translation;
};
struct Instances {
    std::vector<Floor> prototypes;
    std::vector<Instance> placements;
};
// Group identical translated panels, retaining UV, shading and face attributes.
std::variant<Instances, FloorError> instances(const Floor&, const Inspection&,
                                              std::size_t limit = 65536);
std::variant<Floor, FloorError> proxies(const Floor&, const Inspection&, std::size_t max_boxes);
} // namespace tectonkit

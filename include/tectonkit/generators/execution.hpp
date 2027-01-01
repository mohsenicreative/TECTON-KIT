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
class SweepCache;
// Limits include the calling thread. Only explicit Maximum may use the last logical CPU.
unsigned worker_limit(unsigned logical, unsigned requested, bool maximum, std::size_t pending,
                      std::size_t scratch = 0) noexcept;
unsigned pool_size();
void shutdown_workers();
struct RunStats {
    std::size_t generated = 0, reused = 0, retained = 0, workers = 0;
    bool sampled = false;
    std::size_t last_retained_slot = 0; // One-based, zero if no panels fit.
    std::size_t field_reused = 0, merged_pages = 0, sweeps_reused = 0;
};
class Execution {
  public:
    // Per evaluation. Only the coordinating thread calls the optional host poll.
    unsigned workers = 0; // Auto when zero, otherwise an upper bound.
    bool maximum = false;
    // Zero for complete output. Positive values request an evenly sampled preview.
    std::size_t preview_limit = 0;
    std::size_t cache_limit = 16 * 1024 * 1024;
    std::shared_ptr<const PanelCache> cache;
    std::shared_ptr<const SweepCache> sweeps;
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
    std::vector<PatternGeometry> prototypes;
    std::vector<Instance> placements;
};
// Group identical translated panels, retaining UV, shading and face attributes.
std::variant<Instances, PatternError>
instances(const PatternGeometry&, const Inspection&, std::size_t limit = panel_candidate_limit,
          std::size_t prototype_limit = panel_candidate_limit);
std::variant<PatternGeometry, PatternError> proxies(const PatternGeometry&, const Inspection&,
                                                    std::size_t max_boxes);
} // namespace tectonkit

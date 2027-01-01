// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <atomic>
#include <chrono>
#include <max.h>
#include <memory>
#include <tectonkit/generators/inspection.hpp>
#include <triobj.h>

namespace tectonkit::nitrous {
struct Cache;
std::shared_ptr<Cache> make_cache();
using Clock = std::chrono::steady_clock;
inline int micros(Clock::time_point start) {
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - start).count();
    return int(us > 2147483647 ? 2147483647 : us);
}
struct QueryStats {
    std::atomic<bool> enabled{false};
    std::atomic<int> ticks{0}, samples{0};
};
struct Counters {
    bool profile = false;
    std::shared_ptr<QueryStats> queries;
    std::atomic<int> planUS{0}, wireUS{0}, detailUS{0}, viewUS{0}, streamHits{0}, streamWrites{0},
        streamKB{0}, items{0}, packed{0}, materials{0};
    std::atomic<int> detailKB{0}, detailGroups{0}, detailBufferInstances{0}, detailUploads{0},
        uvMask{0};
    std::atomic<int> span{0};
    std::atomic<int> chunks{0}, reused{0}, culled{0}, instances{0};
    std::shared_ptr<std::atomic<int>> calls;
    std::atomic<int> segments{0}, uploaded{0}, lod{0}, uploads{0};
};
TriObject* make_preview(const PatternGeometry& source, const Inspection& trace, int budgetMB,
                        const PatternGeometry& boxes, double scale, double z, int axis,
                        int threshold, std::shared_ptr<Counters> counters,
                        std::shared_ptr<Cache> cache);
} // namespace tectonkit::nitrous

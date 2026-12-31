// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <atomic>
#include <max.h>
#include <memory>
#include <tectonkit/generators/inspection.hpp>
#include <triobj.h>

namespace tectonkit::nitrous {
struct Cache;
std::shared_ptr<Cache> make_cache();
struct Counters {
    std::atomic<int> detailKB{0}, detailGroups{0}, detailBufferInstances{0}, detailUploads{0},
        uvMask{0};
    std::atomic<int> span{0};
    std::atomic<int> chunks{0}, reused{0}, culled{0}, instances{0};
    std::shared_ptr<std::atomic<int>> calls;
    std::atomic<int> segments{0}, uploaded{0}, lod{0}, uploads{0};
};
TriObject* make_preview(const Floor& source, const Inspection& trace, int budgetMB,
                        const Floor& boxes, double scale, double z, int axis, int threshold,
                        std::shared_ptr<Counters> counters, std::shared_ptr<Cache> cache);
} // namespace tectonkit::nitrous

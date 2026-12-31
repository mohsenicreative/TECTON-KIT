// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <array>
#include <tectonkit/generators/distribution.hpp>

namespace tectonkit {
enum class Mapping : int { off, continuous, panel };
struct UVSettings {
    bool operator==(const UVSettings&) const = default;
    Mapping mode{};
    Point size{1000, 1000, 0}; // physical repeat U/V in mm, rotation in degrees
    Point offset{};            // U/V in repeats, random rotation +/- degrees
    Point jitter{};            // random U/V in repeats, uniform zoom +/- percent
};
struct MaterialSlot {
    bool operator==(const MaterialSlot&) const = default;
    int id = 1, weight = 0;
}; // one-based Max UI
struct SurfaceSettings {
    bool operator==(const SurfaceSettings&) const = default;
    static constexpr int channels = 4, slot_count = 16;
    std::array<UVSettings, channels> maps{};
    std::array<MaterialSlot, slot_count> palette{};
    bool weighted = false, replace_ids = false, replace_uv = false;
    int seed = 0;
    bool valid() const noexcept;
    bool active() const noexcept;
};
} // namespace tectonkit

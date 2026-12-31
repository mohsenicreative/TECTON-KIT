// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "nitrous.hpp"
#include <Graphics/InstanceDisplayGeometry.h>
#include <Graphics/Matrix44.h>
#include <cmath>
#include <map>
#include <mutex>
#include <tectonkit/generators/viewport.hpp>

namespace tectonkit::nitrous {
namespace ng = MaxSDK::Graphics;
namespace vi = ng::ViewportInstancing;
namespace {
Point3 as_max(Point p) { return {float(p.x), float(p.y), float(p.z)}; }
Point as_cpu(Point3 p) { return {p.x, p.y, p.z}; }

// One immutable unit mesh serves all visible and newly rebuilt chunks.
struct UnitBox {
    ng::IndexBufferHandle indices;
    ng::VertexBufferHandle buffers[2];
    ng::MaterialRequiredStreams streams;
    bool initialize() {
        Point3 corners[8], normals[8];
        unsigned edges[24];
        size_t j = 0;
        for (unsigned i = 0; i < 8; ++i) {
            corners[i] = Point3(float(i & 1), float((i >> 1) & 1), float(i >> 2));
            normals[i] = Normalize(corners[i] - Point3(.5f, .5f, .5f));
            for (auto bit : {1u, 2u, 4u})
                if (!(i & bit)) {
                    edges[j++] = i;
                    edges[j++] = i + bit;
                }
        }

        for (int i = 0; i < 2; ++i) {
            auto& buffer = buffers[i];
            if (!buffer.Initialize(sizeof(Point3), 8, i ? normals : corners) ||
                !buffer.RealizeToHWMemory(true))
                return false;

            ng::MaterialRequiredStreamElement field;
            field.SetChannelCategory(i ? ng::MeshChannelVertexNormal : ng::MeshChannelPosition);
            field.SetType(ng::VertexFieldFloat3);
            field.SetStreamIndex(BYTE(i));
            streams.AddStream(field);
        }

        if (!indices.Initialize(ng::IndexTypeInt, 24, edges) || !indices.RealizeToHWMemory(true))
            return false;
        return true;
    }
};
// Keep instance matrices alive for the lifetime of the SDK geometry.
class Wires final : public vi::InstanceDisplayGeometry {
    std::vector<Matrix3> transforms;
    std::shared_ptr<std::atomic<int>> calls;

  public:
    explicit Wires(std::shared_ptr<std::atomic<int>> counter) : calls(std::move(counter)) {}
    bool create(const Cluster& boxes, UnitBox& unit) {
        for (auto& buffer : unit.buffers)
            AddVertexBuffer(buffer);
        SetIndexBuffer(unit.indices);
        SetStreamRequirement(unit.streams);
        SetPrimitiveType(ng::PrimitiveLineList);
        SetPrimitiveCount(12);
        transforms.reserve(boxes.size());
        for (auto b : boxes) {
            Matrix3 tm;
            tm.SetScale(as_max(b.high) - as_max(b.low));
            tm.SetTrans(as_max(b.low));
            transforms.push_back(tm);
        }
        AColor cyan(.26f, .72f, .88f, 1.f);
        vi::InstanceData data;
        data.numInstances = boxes.size();
        data.pMatrices = transforms.data();
        data.numColors = 1;
        data.pColors = &cyan;
        return CreateInstanceData(data);
    }
    void Display(ng::DrawContext& ctx, int start, int count, int lod) override try {
        InstanceDisplayGeometry::Display(ctx, start, count, lod);
        ++*calls;
    } catch (...) {
    }
};
struct Batch {
    Cluster boxes;
    Box3 bounds;
    Wires* geometry;
    ng::IRenderGeometryPtr retained;
    Batch(const Cluster& input, std::shared_ptr<std::atomic<int>> calls)
        : boxes(input), geometry(new Wires(calls)), retained(geometry) {
        bounds.Init();
        for (auto b : boxes) {
            bounds += as_max(b.low);
            bounds += as_max(b.high);
        }
    }
};
using Batches = std::vector<std::shared_ptr<Batch>>;

// Derive side planes from actual viewport rays, including shifted cameras.
// Ignore near/far clipping here, leaving depth rejection to Nitrous.
std::array<ClipPlane, 4> sides(ViewExp& view) {
    auto* gw = view.getGW();
    float w = float(gw->getWinSizeX()), h = float(gw->getWinSizeY());
    if (w <= 1 || h <= 1)
        return {};
    Ray center, r[4];
    view.MapScreenToWorldRay(w / 2, h / 2, center);
    view.MapScreenToWorldRay(0, 0, r[0]);
    view.MapScreenToWorldRay(w, 0, r[1]);
    view.MapScreenToWorldRay(w, h, r[2]);
    view.MapScreenToWorldRay(0, h, r[3]);
    std::array<ClipPlane, 4> result{};
    for (int i = 0; i < 4; i++) {
        auto a = r[i], b = r[(i + 1) % 4];
        auto n = CrossProd(a.dir, view.IsPerspView() ? b.dir : b.p - a.p);
        if (!(Length(n) > 1e-8f))
            return {};
        n = Normalize(n);
        auto inward = view.IsPerspView() ? center.dir : center.p - a.p;
        if (DotProd(n, inward) < 0)
            n = -n;
        result[i] = {as_cpu(n), -DotProd(n, a.p)};
    }
    return result;
}
} // namespace
struct Cache {
    std::mutex mutex;
    std::unique_ptr<UnitBox> unit;
    Batches last;
    std::shared_ptr<std::atomic<int>> calls = std::make_shared<std::atomic<int>>(0);
};
std::shared_ptr<Cache> make_cache() { return std::make_shared<Cache>(); }

namespace {
using Items = std::vector<ng::RenderItemHandle>;
class Preview final : public TriObject {
    std::shared_ptr<const std::vector<Cluster>> layout;
    std::shared_ptr<Cache> cache;
    Batches batches;
    std::map<unsigned, Items> nodes;
    // Max can clear per-view items between redraws. Keep direction independently.
    std::map<std::pair<unsigned, int>, bool> history;
    std::shared_ptr<Counters> stats;
    int threshold;
    bool usable = true;
    Box3 bounds;
    void discard() { usable = false; }

  public:
    Preview(const Floor& boxes, double scale, double z, int axis, int limit,
            std::shared_ptr<Counters> counters, std::shared_ptr<Cache> buffers)
        : cache(buffers), stats(counters), threshold(limit) {
        stats->calls = cache->calls;
        bounds.Init();
        Cluster input;
        auto point = [&](Point p) {
            Point3 v(float(p.x / scale), float(p.y / scale), float((p.z + z) / scale));
            Point3 q(v[(3 - axis) % 3], v[(4 - axis) % 3], v[(5 - axis) % 3]);
            bounds += q;
            return as_cpu(q);
        };
        auto& vs = boxes.mesh.vertices;
        for (size_t i = 0; i < vs.size(); i += 8)
            input.push_back({point(vs[i]), point(vs[i + 7])});
        layout = std::make_shared<const std::vector<Cluster>>(partition_preview(std::move(input)));
        usable = !layout->empty();
        stats->chunks = int(layout->size());
        stats->segments = int(vs.size() / 8 * 12);
    }
    Preview(Preview& from, ChannelMask channels)
        : layout(from.layout), cache(from.cache), stats(from.stats), threshold(from.threshold),
          bounds(from.bounds) {
        TriObject::ShallowCopy(&from, channels);
        CopyValidity(&from, channels);
    }
    Object* MakeShallowCopy(ChannelMask channels) override try {
        if (usable)
            return new Preview(*this, channels);
        return TriObject::MakeShallowCopy(channels);
    } catch (...) {
        return TriObject::MakeShallowCopy(channels);
    }
    void PointsWereChanged() override {
        discard();
        TriObject::PointsWereChanged();
    }
    void InvalidateChannels(ChannelMask mask) override {
        if (mask & (GEOM_CHANNEL | TOPO_CHANNEL))
            discard();
        TriObject::InvalidateChannels(mask);
    }
    unsigned long GetObjectDisplayRequirement() const override {
        return TriObject::GetObjectDisplayRequirement() |
               ng::ObjectDisplayRequireUpdatePerViewItems;
    }
    bool PrepareDisplay(const ng::UpdateDisplayContext& context) override try {
        if (!TriObject::PrepareDisplay(context))
            return false;
        if (!usable || !batches.empty())
            return true;
        std::lock_guard lock(cache->mutex);
        if (!cache->unit) {
            auto unit = std::make_unique<UnitBox>();
            if (!unit->initialize()) {
                discard();
                return true;
            }
            cache->unit = std::move(unit);
        }
        Batches next;
        int reused = 0, changed = 0;
        for (auto& group : *layout) {
            size_t i = next.size();
            if (i < cache->last.size() && cache->last[i]->boxes == group) {
                next.push_back(cache->last[i]);
                ++reused;
            } else {
                auto batch = std::make_shared<Batch>(group, cache->calls);
                if (!batch->geometry->create(group, *cache->unit)) {
                    discard();
                    return true;
                }
                next.push_back(batch);
                ++changed;
            }
        }
        cache->last = next;
        batches = std::move(next);
        stats->uploaded = stats->segments.load();
        stats->uploads += changed;
        stats->reused = reused;
        return true;
    } catch (...) {
        discard();
        return true;
    }
    bool UpdatePerNodeItems(const ng::UpdateDisplayContext& ctx, ng::UpdateNodeContext& node,
                            ng::IRenderItemContainer& items) override try {
        if (!usable || batches.empty())
            return TriObject::UpdatePerNodeItems(ctx, node, items);
        if (auto* owner = node.GetRenderNode().GetMaxNode())
            nodes.erase(owner->GetHandle());
        return true;
    } catch (...) {
        return false;
    }
    bool UpdatePerViewItems(const ng::UpdateDisplayContext& ctx, ng::UpdateNodeContext& node,
                            ng::UpdateViewContext& view, ng::IRenderItemContainer& items) override
        try {
        if (!usable || batches.empty() || !node.GetRenderNode().IsValid())
            return false;
        auto* owner = node.GetRenderNode().GetMaxNode();
        auto& wires = nodes[owner ? owner->GetHandle() : 0];
        if (wires.empty()) {
            Items next;
            for (auto& batch : batches) {
                ng::RenderItemHandleArray target;
                batch->geometry->GenerateInstances(true, ctx, node, target);
                if (!target.GetNumberOfRenderItems() || !target.GetRenderItem(0).IsValid()) {
                    items.ClearAllRenderItems();
                    return TriObject::UpdatePerNodeItems(ctx, node, items);
                }
                auto item = target.GetRenderItem(0);
                item.SetVisibilityGroup(ng::RenderItemVisible_Gizmo);
                next.push_back(item);
            }
            wires = std::move(next);
        }
        auto* vp = view.GetView();
        auto count = items.GetNumberOfRenderItems();
        bool previous =
            count && std::find(wires.begin(), wires.end(), items.GetRenderItem(0)) != wires.end();
        bool low = false;
        Matrix3 world;
        if (vp && vp->IsAlive() && vp->getGW()) {
            ng::Matrix44ToMaxWorldMatrix(world, node.GetRenderNode().GetWorldMatrix());
            auto box = bounds * world;
            double width = vp->GetVPWorldWidth(box.Center());
            if (vp->IsPerspView()) {
                Matrix3 camera;
                vp->GetAffineTM(camera);
                double depth = -(box.Center() * camera).z;
                width = 2. * depth * std::tan(vp->GetFOV() * .5);
            }
            if (history.size() >= 128)
                history.clear();
            auto& distant = history[{owner ? owner->GetHandle() : 0, vp->GetViewID()}];
            double pixels = Length(box.Width()) * vp->getGW()->getWinSizeX() / width;
            stats->span = pixels > 0 && pixels < 1.e9 ? int(pixels) : 0;
            low = use_bounds(Length(box.Width()), width, vp->getGW()->getWinSizeX(), threshold,
                             distant);
            distant = low;
        }
        stats->lod = low ? 2 : 1;
        if (low) {
            auto planes = sides(*vp);
            Items visible;
            int instances = 0;
            for (size_t i = 0; i < wires.size(); ++i) {
                auto box = batches[i]->bounds * world;
                if (outside({as_cpu(box.Min()), as_cpu(box.Max())}, planes))
                    continue;
                visible.push_back(wires[i]);
                instances += int(batches[i]->boxes.size());
            }
            stats->culled = int(wires.size() - visible.size());
            stats->instances = instances;
            size_t i = 0;
            while (i < count && i < visible.size() && items.GetRenderItem(i) == visible[i])
                ++i;
            if (i == count && i == visible.size())
                return false;
            items.ClearAllRenderItems();
            for (auto& item : visible)
                items.AddRenderItem(item);
            return true;
        }
        stats->culled = stats->instances = 0;
        if (count && !previous)
            return false;
        ng::RenderItemHandleArray full;
        if (!TriObject::UpdatePerNodeItems(ctx, node, full))
            return false;
        items.ClearAllRenderItems();
        items.AddRenderItems(full);
        return true;
    } catch (...) {
        return false;
    }
};
} // namespace
TriObject* make_preview(const Floor& boxes, double scale, double z, int axis, int threshold,
                        std::shared_ptr<Counters> counters, std::shared_ptr<Cache> cache) {
    if (boxes.mesh.vertices.empty() || boxes.mesh.vertices.size() % 8 ||
        boxes.mesh.vertices.size() > 160000 || !counters || !cache || !(scale > 0) || axis < 0 ||
        axis > 2)
        return nullptr;
    return new Preview(boxes, scale, z, axis, threshold, std::move(counters), cache);
}
} // namespace tectonkit::nitrous

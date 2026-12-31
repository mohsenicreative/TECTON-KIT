// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "nitrous.hpp"
#include <Graphics/InstanceDisplayGeometry.h>
#include <Graphics/Matrix44.h>
#include <MeshNormalSpec.h>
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
// Use the final Max mesh as the source of face corners. Splitting at every corner
// preserves UV seams and per-corner normals independently of position indices.
class Panels final : public vi::InstanceDisplayGeometry {
  public:
    bool create(::Mesh& mesh, const DetailGroup& group, const ng::MaterialRequiredStreams& required,
                int& mask, INode& owner) {
        auto first = int(group.first_faces.front());
        auto anchor = [&](int face) { return mesh.verts[mesh.faces[face].v[0]]; };
        auto origin = anchor(first);
        auto* spec = mesh.GetSpecifiedNormals();
        std::vector<Point3> positions, normals;
        std::vector<unsigned> indices;
        std::array<std::vector<Point3>, 4> uv;
        for (size_t i = 0; i < group.triangles; ++i) {
            auto face = first + int(i);
            for (int j = 0; j < 3; ++j) {
                positions.push_back(mesh.verts[mesh.faces[face].v[j]] - origin);
                normals.push_back(spec ? spec->GetNormal(face, j)
                                       : mesh.ComputeRenderNormal(face, j));
                indices.push_back(unsigned(indices.size()));
                for (int ch = 1; ch <= 4; ++ch)
                    if (mesh.mapSupport(ch) && mesh.getNumMapFaces(ch) == mesh.numFaces) {
                        auto id = mesh.mapFaces(ch)[face].t[j];
                        if (id >= unsigned(mesh.getNumMapVerts(ch)))
                            return false;
                        auto uvw = mesh.mapVerts(ch)[id];
                        // Nitrous vertex streams use the opposite V origin from TVerts.
                        uvw.y = 1.f - uvw.y;
                        uv[ch - 1].push_back(uvw);
                    }
            }
        }
        ng::MaterialRequiredStreams streams;
        auto add = [&](std::vector<Point3>& values, ng::MeshChannelCategory kind, int channel = 0,
                       int usage = 0) {
            ng::VertexBufferHandle buffer;
            if (values.size() != indices.size() ||
                !buffer.Initialize(sizeof(Point3), values.size(), values.data()) ||
                !buffer.RealizeToHWMemory(true))
                return false;
            AddVertexBuffer(buffer);
            ng::MaterialRequiredStreamElement field;
            field.SetChannelCategory(kind);
            field.SetType(ng::VertexFieldFloat3);
            field.SetStreamIndex(BYTE(streams.GetNumberOfStreams()));
            if (channel) {
                field.SetChannelID(channel);
                field.SetUsageIndex(USHORT(usage));
            }
            streams.AddStream(field);
            return true;
        };
        if (!add(positions, ng::MeshChannelPosition) || !add(normals, ng::MeshChannelVertexNormal))
            return false;
        int usage = 0;
        for (size_t i = 0; i < required.GetNumberOfStreams(); ++i) {
            auto& e = required.GetStreamElement(i);
            auto kind = e.GetChannelCategory();
            if (kind == ng::MeshChannelPosition || kind == ng::MeshChannelVertexNormal)
                continue;
            int ch = e.GetChannelID();
            if (kind != ng::MeshChannelTexcoord || ch < 1 || ch > 4 || mask & (1 << (ch - 1)))
                return false;
            if (!add(uv[ch - 1], kind, ch, usage++))
                return false;
            mask |= 1 << (ch - 1);
        }
        for (int ch = 1; ch <= 4; ++ch)
            if (!uv[ch - 1].empty() && !(mask & (1 << (ch - 1)))) {
                if (!add(uv[ch - 1], ng::MeshChannelTexcoord, ch, usage++))
                    return false;
                mask |= 1 << (ch - 1);
            }
        ng::IndexBufferHandle ib;
        if (!ib.Initialize(ng::IndexTypeInt, indices.size(), indices.data()) ||
            !ib.RealizeToHWMemory(true))
            return false;
        SetIndexBuffer(ib);
        SetStreamRequirement(streams);
        SetPrimitiveType(ng::PrimitiveTriangleList);
        SetPrimitiveCount(group.triangles);
        std::vector<Matrix3> transforms(group.first_faces.size());
        for (size_t i = 0; i < transforms.size(); ++i)
            transforms[i].SetTrans(anchor(int(group.first_faces[i])));
        vi::InstanceData data;
        data.numInstances = transforms.size();
        data.pMatrices = transforms.data();
        auto wire = owner.GetWireColor();
        AColor color(GetRValue(wire) / 255.f, GetGValue(wire) / 255.f, GetBValue(wire) / 255.f,
                     1.f);
        if (!owner.GetMtl()) {
            data.pColors = &color;
            data.numColors = 1;
        }
        if (!CreateInstanceData(data))
            return false;
        auto buffer = GetInstanceVertexBuffer();
        return buffer.IsValid() && buffer.GetNumberOfVertices() == transforms.size();
    }
};
struct Detailed {
    Items items;
    std::vector<ng::IRenderGeometryPtr> geometry;
    ng::MaterialRequiredStreams streams;
    unsigned owner = 0;
    AnimHandle material = 0;
    DWORD wire = 0;
};
class Preview final : public TriObject {
    std::shared_ptr<const std::vector<Cluster>> layout;
    std::shared_ptr<Cache> cache;
    Batches batches;
    std::map<unsigned, Items> nodes;
    // Max can clear per-view items between redraws. Keep direction independently.
    std::map<std::pair<unsigned, int>, int> history;
    std::shared_ptr<Counters> stats;
    int threshold;
    bool usable = true;
    Box3 bounds;
    std::shared_ptr<const DetailPlan> plan;
    std::unique_ptr<Detailed> shaded;
    bool detailed(const ng::UpdateDisplayContext& ctx, ng::UpdateNodeContext& node,
                  INode* owner) try {
        if (!plan || !plan->count || !owner || (owner->GetMtl() && owner->GetMtl()->IsMultiMtl()))
            return false;
        auto material = owner->GetMtl() ? Animatable::GetHandleByAnim(owner->GetMtl()) : 0;
        if (shaded && shaded->owner == owner->GetHandle() && shaded->material == material &&
            shaded->wire == owner->GetWireColor() && shaded->streams == ctx.GetRequiredStreams())
            return !shaded->items.empty();
        shaded = std::make_unique<Detailed>();
        shaded->owner = owner->GetHandle();
        shaded->material = material;
        shaded->wire = owner->GetWireColor();
        shaded->streams = ctx.GetRequiredStreams();
        stats->detailKB = stats->detailGroups = stats->detailBufferInstances = stats->uvMask = 0;
        std::vector<ng::IRenderGeometryPtr> handles;
        Items generated;
        int active = 0;
        for (auto& group : plan->groups) {
            auto* geo = new Panels();
            ng::IRenderGeometryPtr keep(geo);
            int mask = 0;
            if (!geo->create(GetMesh(), group, shaded->streams, mask, *owner))
                return false;
            active |= mask;
            ng::RenderItemHandleArray target;
            geo->GenerateInstances(false, ctx, node, target);
            if (!target.GetNumberOfRenderItems())
                return false;
            for (size_t i = 0; i < target.GetNumberOfRenderItems(); ++i) {
                auto item = target.GetRenderItem(i);
                if (!item.IsValid())
                    return false;
                generated.push_back(item);
            }
            handles.push_back(keep);
        }
        // Keep the native edge overlay and wireframe views intact.
        ng::RenderItemHandleArray full;
        if (!TriObject::UpdatePerNodeItems(ctx, node, full))
            return false;
        for (size_t i = 0; i < full.GetNumberOfRenderItems(); ++i) {
            auto item = full.GetRenderItem(i);
            if (item.GetVisibilityGroup() == ng::RenderItemVisible_Wireframe)
                generated.push_back(item);
        }
        shaded->items = std::move(generated);
        shaded->geometry = std::move(handles);
        stats->detailGroups = int(plan->groups.size());
        stats->detailBufferInstances = int(plan->count);
        stats->detailKB = int((plan->bytes + 1023) / 1024);
        stats->detailUploads += int(plan->groups.size());
        stats->uvMask = active;
        return true;
    } catch (...) {
        return false;
    }
    void discard() { usable = false; }

  public:
    Preview(const Floor& source, const Inspection& trace, int budgetMB, const Floor& boxes,
            double scale, double z, int axis, int limit, std::shared_ptr<Counters> counters,
            std::shared_ptr<Cache> buffers)
        : cache(buffers), stats(counters), threshold(limit) {
        if (budgetMB > 0 && budgetMB <= 256)
            plan = std::make_shared<DetailPlan>(plan_detail(source, trace, size_t(budgetMB) << 20));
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
          bounds(from.bounds), plan(from.plan) {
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
        if (mask & (TEXMAP_CHANNEL | MTL_CHANNEL)) {
            plan.reset();
            shaded.reset();
        }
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
        shaded.reset();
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
        bool low = false, medium = false;
        bool wasDetail = false;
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
                             distant == 2);
            wasDetail = distant == 3;
            medium = !low &&
                     use_bounds(Length(box.Width()), width, vp->getGW()->getWinSizeX(),
                                threshold * 3, wasDetail || distant == 2) &&
                     detailed(ctx, node, owner);
            distant = low ? 2 : medium ? 3 : 1;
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
        if (medium) {
            stats->lod = 3;
            stats->instances = int(plan->count);
            auto& target = shaded->items;
            size_t i = 0;
            while (i < count && i < target.size() && items.GetRenderItem(i) == target[i])
                ++i;
            if (i == count && i == target.size())
                return false;
            items.ClearAllRenderItems();
            for (auto& item : target)
                items.AddRenderItem(item);
            return true;
        }
        if (count && !previous && !wasDetail)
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
TriObject* make_preview(const Floor& source, const Inspection& trace, int budgetMB,
                        const Floor& boxes, double scale, double z, int axis, int threshold,
                        std::shared_ptr<Counters> counters, std::shared_ptr<Cache> cache) {
    if (boxes.mesh.vertices.empty() || boxes.mesh.vertices.size() % 8 ||
        boxes.mesh.vertices.size() > 160000 || !counters || !cache || !(scale > 0) || axis < 0 ||
        axis > 2)
        return nullptr;
    return new Preview(source, trace, budgetMB, boxes, scale, z, axis, threshold,
                       std::move(counters), cache);
}
} // namespace tectonkit::nitrous

// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "nitrous.hpp"
#include <Graphics/InstanceDisplayGeometry.h>
#include <Graphics/MaterialConversionHelper.h>
#include <Graphics/Matrix44.h>
#include <Graphics/QueryHandle.h>
#include <MeshNormalSpec.h>
#include <cmath>
#include <cstring>
#include <map>
#include <mutex>
#include <numeric>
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
// One outstanding sample. Never flush or wait for the hardware on a redraw.
// The public device API exposes timestamps without a calibrated frequency.
class WireTimer {
    ng::QueryHandle start, finish;
    bool initialized = false, pending = false, failed = false;

  public:
    bool begin(QueryStats& stats) noexcept try {
        if (failed)
            return false;
        if (!initialized) {
            if (!start.Initialize(ng::QueryType_TimeStamp) ||
                !finish.Initialize(ng::QueryType_TimeStamp) ||
                start.GetDataSize() != sizeof(UINT64) || finish.GetDataSize() != sizeof(UINT64)) {
                failed = true;
                return false;
            }
            initialized = true;
        }
        if (pending) {
            UINT64 a = 0, b = 0;
            if (!finish.GetData(&b, sizeof(b), false) || !start.GetData(&a, sizeof(a), false))
                return false;
            if (b >= a && b - a <= INT_MAX) {
                stats.ticks = int(b - a);
                ++stats.samples;
            }
            pending = false;
        }
        start.End();
        return true;
    } catch (...) {
        failed = true;
        return false;
    }
    void end() noexcept try {
        finish.End();
        pending = true;
    } catch (...) {
        failed = true;
    }
};
// Keep instance matrices alive for the lifetime of the SDK geometry.
class Wires final : public vi::InstanceDisplayGeometry {
    std::vector<Matrix3> transforms;
    std::shared_ptr<std::atomic<int>> calls;

  public:
    std::shared_ptr<QueryStats> queries;
    WireTimer timer;
    Wires(std::shared_ptr<std::atomic<int>> counter, std::shared_ptr<QueryStats> query)
        : calls(std::move(counter)), queries(std::move(query)) {}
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
        bool sampling = queries->enabled && timer.begin(*queries);
        InstanceDisplayGeometry::Display(ctx, start, count, lod);
        if (sampling)
            timer.end();
        ++*calls;
    } catch (...) {
    }
};
struct Batch {
    Cluster boxes;
    Box3 bounds;
    Wires* geometry;
    ng::IRenderGeometryPtr retained;
    Batch(const Cluster& input, std::shared_ptr<std::atomic<int>> calls,
          std::shared_ptr<QueryStats> query)
        : boxes(input), geometry(new Wires(calls, query)), retained(geometry) {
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
struct Timed {
    std::atomic<int>& output;
    Clock::time_point start = Clock::now();
    ~Timed() { output = micros(start); }
};
// Retain one generation of immutable corner streams, keyed by batch and semantic.
// Index order is sequential, so an unchanged count suffices for the index buffer.
struct Stream {
    std::vector<Point3> values;
    ng::VertexBufferHandle handle;
};
struct Streams {
    std::array<Stream, 6> attributes;
    ng::IndexBufferHandle indices;
    size_t count = 0;
};
using IndexPool = std::map<size_t, ng::IndexBufferHandle>;
struct Cache {
    std::shared_ptr<QueryStats> queries = std::make_shared<QueryStats>();
    size_t estimate = 0;
    std::vector<Streams> streams;
    std::shared_ptr<Batch> aggregate;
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
                int& mask, INode& owner, Streams& dest, const Streams* previous, Counters& counters,
                ng::BaseMaterialHandle* material, IndexPool& pool) {
        auto first = int(group.first_faces.front());
        auto anchor = [&](int face) { return mesh.verts[mesh.faces[face].v[0]]; };
        auto origin = anchor(first);
        auto* spec = mesh.GetSpecifiedNormals();
        std::vector<Point3> positions, normals;
        const auto corners = 3 * group.triangles;
        positions.reserve(corners);
        normals.reserve(corners);
        std::array<std::vector<Point3>, 4> uv;
        std::array<bool, 4> mapped{};
        for (int ch = 1; ch <= 4; ++ch) {
            mapped[ch - 1] = mesh.mapSupport(ch) && mesh.getNumMapFaces(ch) == mesh.numFaces;
            if (mapped[ch - 1])
                uv[ch - 1].reserve(corners);
        }
        for (size_t i = 0; i < group.triangles; ++i) {
            auto face = group.packed_faces.empty() ? first + int(i) : int(group.packed_faces[i]);
            for (int j = 0; j < 3; ++j) {
                positions.push_back(mesh.verts[mesh.faces[face].v[j]] - origin);
                normals.push_back(spec ? spec->GetNormal(face, j)
                                       : mesh.ComputeRenderNormal(face, j));
                for (int ch = 1; ch <= 4; ++ch)
                    if (mapped[ch - 1]) {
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
            if (values.size() != corners)
                return false;
            auto slot = channel ? channel + 1 : kind == ng::MeshChannelPosition ? 0 : 1;
            auto& stream = dest.attributes[slot];
            size_t bytes = values.size() * sizeof(Point3);
            if (previous && previous->attributes[slot].values.size() == values.size() &&
                std::memcmp(values.data(), previous->attributes[slot].values.data(), bytes) == 0) {
                stream.handle = previous->attributes[slot].handle;
                ++counters.streamHits;
            } else {
                if (!stream.handle.Initialize(sizeof(Point3), values.size(), values.data()) ||
                    !stream.handle.RealizeToHWMemory(true))
                    return false;
                ++counters.streamWrites;
            }
            stream.values = std::move(values);
            AddVertexBuffer(stream.handle);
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
        dest.count = corners;
        if (auto match = pool.find(corners); match != pool.end()) {
            dest.indices = match->second;
            ++counters.streamHits;
        } else if (previous && previous->count == dest.count) {
            dest.indices = previous->indices;
            ++counters.streamHits;
        } else {
            std::vector<unsigned> indices(corners);
            std::iota(indices.begin(), indices.end(), 0u);
            if (!dest.indices.Initialize(ng::IndexTypeInt, indices.size(), indices.data()) ||
                !dest.indices.RealizeToHWMemory(true))
                return false;
            ++counters.streamWrites;
        }
        pool.try_emplace(corners, dest.indices);
        SetIndexBuffer(dest.indices);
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
        if (material) {
            data.pViewportMaterials = material;
            data.numViewportMaterials = 1;
        } else if (!owner.GetMtl()) {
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
    std::shared_ptr<Batch> aggregate;
    std::map<unsigned, Items> nodes;
    std::map<unsigned, ng::RenderItemHandle> combinedItems;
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
        if (!plan || !plan->count || !owner)
            return false;
        auto material = owner->GetMtl() ? Animatable::GetHandleByAnim(owner->GetMtl()) : 0;
        if (shaded && shaded->owner == owner->GetHandle() && shaded->material == material &&
            shaded->wire == owner->GetWireColor() && shaded->streams == ctx.GetRequiredStreams())
            return !shaded->items.empty();
        Timed timer{stats->detailUS};
        shaded = std::make_unique<Detailed>();
        shaded->owner = owner->GetHandle();
        shaded->material = material;
        shaded->wire = owner->GetWireColor();
        shaded->streams = ctx.GetRequiredStreams();
        stats->detailKB = stats->detailGroups = stats->detailBufferInstances = stats->uvMask = 0;
        std::vector<ng::IRenderGeometryPtr> handles;
        Items generated;
        stats->streamKB = stats->packed = stats->materials = 0;
        auto* mtl = owner->GetMtl();
        bool multi = mtl && mtl->IsMultiMtl();
        if (multi && mtl->ClassID() != MULTI_MATERIAL_CLASS_ID)
            return false;
        std::map<int, ng::BaseMaterialHandle> submaterials;
        int active = 0, packed = 0, placements = 0;
        stats->streamHits = stats->streamWrites = 0;
        std::vector<Streams> next(plan->groups.size());
        std::vector<Streams> old;
        IndexPool pool;
        {
            std::lock_guard lock(cache->mutex);
            old.swap(cache->streams);
        }
        for (auto& group : plan->groups) {
            auto index = handles.size();
            ng::BaseMaterialHandle* sub = nullptr;
            auto* requirements = &shaded->streams;
            if (multi) {
                if (group.material < 0)
                    return false;
                auto* child = mtl->GetSubMtl(group.material);
                if (!child || child->IsMultiMtl())
                    return false;
                auto [it, added] = submaterials.try_emplace(group.material);
                if (added)
                    it->second = ng::MaterialConversionHelper::ConvertMaxToNitrousMaterial(
                        *child, ctx.GetDisplayTime(), true);
                sub = &it->second;
                if (!sub->IsValid())
                    return false;
            }
            placements += int(group.first_faces.size());
            if (!group.packed_faces.empty())
                ++packed;
            auto* geo = new Panels();
            ng::IRenderGeometryPtr keep(geo);
            int mask = 0;
            if (!geo->create(GetMesh(), group, *requirements, mask, *owner, next[index],
                             index < old.size() ? &old[index] : nullptr, *stats, sub, pool))
                return false;
            if (index < old.size())
                old[index] = {};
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
        stats->detailBufferInstances = placements;
        stats->packed = packed ? int(plan->count) : 0;
        stats->materials = int(submaterials.size());
        size_t retained = 0;
        for (const auto& entry : pool)
            retained += entry.first * sizeof(unsigned);
        for (auto& buffers : next) {
            for (auto& attr : buffers.attributes)
                retained += attr.values.size() * sizeof(Point3);
        }
        stats->streamKB = int((retained + 1023) / 1024);
        {
            std::lock_guard lock(cache->mutex);
            cache->streams = std::move(next);
        }
        stats->detailKB = int((plan->bytes + 1023) / 1024);
        stats->detailUploads += int(plan->groups.size());
        stats->uvMask = active;
        return true;
    } catch (...) {
        return false;
    }
    void discard() { usable = false; }

  public:
    Preview(const PatternGeometry& source, const Inspection& trace, int budgetMB,
            const PatternGeometry& boxes, double scale, double z, int axis, int limit,
            std::shared_ptr<Counters> counters, std::shared_ptr<Cache> buffers)
        : cache(buffers), stats(counters), threshold(limit) {
        if (budgetMB > 0 && budgetMB <= 256)
            plan = std::make_shared<DetailPlan>(plan_detail(source, trace, size_t(budgetMB) << 20));
        stats->calls = cache->calls;
        stats->queries = cache->queries;
        stats->queries->enabled = stats->profile;
        bounds.Init();
        Cluster input;
        auto point = [&](Point p) {
            Point3 v(float(p.x / scale), float(p.y / scale), float((p.z + z) / scale));
            Point3 q(v[(3 - axis) % 3], v[(4 - axis) % 3], v[(5 - axis) % 3]);
            bounds += q;
            return as_cpu(q);
        };
        auto& vs = boxes.mesh.vertices;
        input.reserve(vs.size() / 8);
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
        Timed timer{stats->wireUS};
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
                auto batch = std::make_shared<Batch>(group, cache->calls, cache->queries);
                if (!batch->geometry->create(group, *cache->unit)) {
                    discard();
                    return true;
                }
                next.push_back(batch);
                ++changed;
            }
        }
        if (changed || cache->last.size() != next.size())
            cache->aggregate.reset();
        if (!plan || !plan->count || plan->bytes < cache->estimate)
            std::vector<Streams>{}.swap(cache->streams);
        cache->estimate = plan ? plan->bytes : 0;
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
        combinedItems.clear();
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
        Timed timer{stats->viewUS};
        auto* owner = node.GetRenderNode().GetMaxNode();
        auto& wires = nodes[owner ? owner->GetHandle() : 0];
        auto* vp = view.GetView();
        auto count = items.GetNumberOfRenderItems();
        stats->items = 0;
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
            // Generate wire handles only for visible chunks that need their own draw.
            // Detail, native and combined views can skip all per-chunk handles.
            Items visible;
            int instances = 0;
            std::vector<size_t> indices;
            indices.reserve(batches.size());
            for (size_t i = 0; i < batches.size(); ++i) {
                auto box = batches[i]->bounds * world;
                if (outside({as_cpu(box.Min()), as_cpu(box.Max())}, planes))
                    continue;
                indices.push_back(i);
                instances += int(batches[i]->boxes.size());
            }
            stats->culled = int(batches.size() - indices.size());
            // Keep the incremental path for localized edits. Avoid repacking unchanged chunks.
            if (indices.size() == batches.size() && indices.size() > 1 &&
                (!stats->uploads || !stats->reused)) {
                if (!aggregate) {
                    std::lock_guard lock(cache->mutex);
                    if (cache->last == batches)
                        aggregate = cache->aggregate;
                    if (!aggregate) {
                        Cluster all;
                        all.reserve(instances);
                        for (auto& batch : batches)
                            all.insert(all.end(), batch->boxes.begin(), batch->boxes.end());
                        auto combined = std::make_shared<Batch>(all, cache->calls, cache->queries);
                        if (combined->geometry->create(all, *cache->unit)) {
                            aggregate = combined;
                            if (cache->last == batches)
                                cache->aggregate = combined;
                        }
                    }
                }
                if (aggregate) {
                    auto& compact = combinedItems[owner ? owner->GetHandle() : 0];
                    if (!compact.IsValid()) {
                        ng::RenderItemHandleArray target;
                        aggregate->geometry->GenerateInstances(true, ctx, node, target);
                        if (target.GetNumberOfRenderItems()) {
                            compact = target.GetRenderItem(0);
                            compact.SetVisibilityGroup(ng::RenderItemVisible_Gizmo);
                        }
                    }
                    if (compact.IsValid())
                        visible.assign(1, compact);
                }
            }
            if (visible.empty() && !indices.empty()) {
                wires.resize(batches.size());
                visible.reserve(indices.size());
                for (auto i : indices) {
                    auto& item = wires[i];
                    if (!item.IsValid()) {
                        ng::RenderItemHandleArray target;
                        batches[i]->geometry->GenerateInstances(true, ctx, node, target);
                        if (!target.GetNumberOfRenderItems() ||
                            !target.GetRenderItem(0).IsValid()) {
                            items.ClearAllRenderItems();
                            return TriObject::UpdatePerNodeItems(ctx, node, items);
                        }
                        item = target.GetRenderItem(0);
                        item.SetVisibilityGroup(ng::RenderItemVisible_Gizmo);
                    }
                    visible.push_back(item);
                }
            }
            stats->items = int(visible.size());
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
            stats->items = int(shaded->items.size());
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
        bool previous =
            count && std::find(wires.begin(), wires.end(), items.GetRenderItem(0)) != wires.end();
        auto existing = combinedItems.find(owner ? owner->GetHandle() : 0);
        previous = previous || (count && existing != combinedItems.end() &&
                                items.GetRenderItem(0) == existing->second);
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
TriObject* make_preview(const PatternGeometry& source, const Inspection& trace, int budgetMB,
                        const PatternGeometry& boxes, double scale, double z, int axis,
                        int threshold, std::shared_ptr<Counters> counters,
                        std::shared_ptr<Cache> cache) {
    if (boxes.mesh.vertices.empty() || boxes.mesh.vertices.size() % 8 ||
        boxes.mesh.vertices.size() > 160000 || !counters || !cache || !(scale > 0) || axis < 0 ||
        axis > 2)
        return nullptr;
    return new Preview(source, trace, budgetMB, boxes, scale, z, axis, threshold,
                       std::move(counters), cache);
}
} // namespace tectonkit::nitrous

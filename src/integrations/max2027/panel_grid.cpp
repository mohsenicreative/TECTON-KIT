// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "resource.h"
#include <cmath>
#include <iparamb2.h>
#include <max.h>
#include <simpobj.h>
#include <tectonkit/generators/panel_grid.hpp>
#include <units.h>

static_assert(MAX_VERSION_MAJOR == 29 && _ITERATOR_DEBUG_LEVEL == 0);

namespace {
HINSTANCE module;
const Class_ID gridId(165398483, 1636630749);
constexpr auto name = L"TectonPanelGrid";
enum Field { columns = 0, rows = 1, width = 2, depth = 3, thickness = 4, gap = 5 };

class Descriptor final : public ClassDesc2 {
  public:
    int IsPublic() override { return TRUE; }
    void* Create(BOOL loading) override;
    const MCHAR* ClassName() override { return L"Tecton Panel Grid"; }
    const MCHAR* NonLocalizedClassName() override { return ClassName(); }
    const MCHAR* InternalName() override { return name; }
    SClass_ID SuperClassID() override { return GEOMOBJECT_CLASS_ID; }
    Class_ID ClassID() override { return gridId; }
    const MCHAR* Category() override { return L"TECTON KIT"; }
    HINSTANCE HInstance() override { return module; }
};
Descriptor descriptor;

// Persisted IDs are independent of the order of controls in the resource.
// clang-format off
ParamBlockDesc2 params(0, L"gridParameters", IDS_TITLE, &descriptor,
    P_AUTO_CONSTRUCT | P_AUTO_UI | P_VERSION, 1, 0,
    ID_PANEL, IDS_TITLE, 0, 0, nullptr,
    columns, L"columns", TYPE_INT, P_ANIMATABLE, IDS_COLS,
        p_default, 3, p_range, 1, 128,
        p_ui, TYPE_SPINNER, EDITTYPE_INT, COL_EDIT, COL_SPIN, 1.0f, p_end,
    rows, L"rows", TYPE_INT, P_ANIMATABLE, IDS_ROWS,
        p_default, 2, p_range, 1, 128,
        p_ui, TYPE_SPINNER, EDITTYPE_INT, ROW_EDIT, ROW_SPIN, 1.0f, p_end,
    width, L"widthMM", TYPE_FLOAT, P_ANIMATABLE, IDS_WIDTH,
        p_default, 600.0f, p_range, 1.0f, 10000.0f,
        p_ui, TYPE_SPINNER, EDITTYPE_FLOAT, WIDTH_EDIT, WIDTH_SPIN, SPIN_AUTOSCALE, p_end,
    depth, L"depthMM", TYPE_FLOAT, P_ANIMATABLE, IDS_DEPTH,
        p_default, 300.0f, p_range, 1.0f, 10000.0f,
        p_ui, TYPE_SPINNER, EDITTYPE_FLOAT, DEPTH_EDIT, DEPTH_SPIN, SPIN_AUTOSCALE, p_end,
    thickness, L"thicknessMM", TYPE_FLOAT, P_ANIMATABLE, IDS_THICK,
        p_default, 20.0f, p_range, 1.0f, 10000.0f,
        p_ui, TYPE_SPINNER, EDITTYPE_FLOAT, THICK_EDIT, THICK_SPIN, SPIN_AUTOSCALE, p_end,
    gap, L"gapMM", TYPE_FLOAT, P_ANIMATABLE, IDS_GAP,
        p_default, 3.0f, p_range, 1.0f, 1000.0f,
        p_ui, TYPE_SPINNER, EDITTYPE_FLOAT, GAP_EDIT, GAP_SPIN, SPIN_AUTOSCALE, p_end,
    p_end);
// clang-format on

class Placement final : public CreateMouseCallBack {
  public:
    int proc(ViewExp* view, int msg, int, int, IPoint2 mouse, Matrix3& tm) override {
        if (!view || !view->IsAlive() || msg == MOUSE_ABORT)
            return CREATE_ABORT;
        if (msg == MOUSE_POINT) {
            IPoint2 snapped;
            tm.SetTrans(view->SnapPoint(mouse, snapped, nullptr, SNAP_IN_3D));
            return CREATE_STOP;
        }
        return CREATE_CONTINUE;
    }
};

class PanelGridObject final : public SimpleObject2 {
    Placement placement;
    bool rebuild(TimeValue t, Interval& valid) {
        int nx{}, ny{};
        float w{}, d{}, h{}, spacing{};
        if (!pblock2 || !pblock2->GetValue(columns, t, nx, valid) ||
            !pblock2->GetValue(rows, t, ny, valid) || !pblock2->GetValue(width, t, w, valid) ||
            !pblock2->GetValue(depth, t, d, valid) || !pblock2->GetValue(thickness, t, h, valid) ||
            !pblock2->GetValue(gap, t, spacing, valid))
            return false;
        // Also bound animated and scripted values before narrowing or allocating.
        if (nx < 1 || nx > 128 || ny < 1 || ny > 128 || spacing > 1000)
            return false;
        for (float mm : {w, d, h, spacing})
            if (!(mm >= 1 && mm <= 10000))
                return false;
        const double scale = GetSystemUnitScale(UNITS_MILLIMETERS);
        if (!std::isfinite(scale) || scale <= 0)
            return false;
        const auto result = tectonkit::generate_panel_grid(
            {static_cast<unsigned>(nx), static_cast<unsigned>(ny), w, d, h, spacing});
        const auto* data = std::get_if<tectonkit::Mesh>(&result);
        if (!data)
            return false;
        // The count bounds above limit us to 131072 vertices and 196608 faces.
        const int nv = static_cast<int>(data->vertices.size());
        const int nf = static_cast<int>(data->triangles.size());
        if (!mesh.setNumVerts(nv) || !mesh.setNumFaces(nf))
            return false;
        for (int i = 0; i < nv; ++i) {
            const auto p = data->vertices[i];
            Point3 v(static_cast<float>(p.x / scale), static_cast<float>(p.y / scale),
                     static_cast<float>(p.z / scale));
            if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z))
                return false;
            mesh.setVert(i, v);
        }
        for (int i = 0; i < nv; i += 8) {
            const auto& lo = mesh.verts[i];
            const auto& hi = mesh.verts[i + 6];
            if (!(hi.x > lo.x && hi.y > lo.y && hi.z > lo.z))
                return false;
            if ((i / 8) % nx && lo.x <= mesh.verts[i - 2].x)
                return false;
            if (i >= nx * 8 && lo.y <= mesh.verts[i - nx * 8 + 6].y)
                return false;
        }
        for (int i = 0; i < nf; ++i) {
            auto [a, b, c] = data->triangles[i];
            auto& face = mesh.faces[i];
            face.setVerts(a, b, c);
            face.setMatID(0);
            face.setSmGroup(0);
            // The internal diagonal is the only edge changing two coordinates.
            const auto edge = [&](unsigned u, unsigned v) {
                const auto& p = data->vertices[u];
                const auto& q = data->vertices[v];
                return (p.x != q.x) + (p.y != q.y) + (p.z != q.z) == 1;
            };
            face.setEdgeVisFlags(edge(a, b), edge(b, c), edge(c, a));
        }
        mesh.InvalidateTopologyCache();
        mesh.InvalidateGeomCache();
        return true;
    }

  public:
    PanelGridObject() { descriptor.MakeAutoParamBlocks(this); }
    void DeleteThis() override { delete this; }
    Class_ID ClassID() override { return gridId; }
    const MCHAR* GetObjectName(bool) const override { return descriptor.ClassName(); }
    CreateMouseCallBack* GetCreateMouseCallBack() override { return &placement; }
    void BeginEditParams(IObjParam* ip, ULONG flags, Animatable* prev) override {
        SimpleObject2::BeginEditParams(ip, flags, prev);
        descriptor.BeginEditParams(ip, this, flags, prev);
    }
    void EndEditParams(IObjParam* ip, ULONG flags, Animatable* next) override {
        SimpleObject2::EndEditParams(ip, flags, next);
        descriptor.EndEditParams(ip, this, flags, next);
    }
    void InvalidateUI() override {
        if (pblock2)
            params.InvalidateUI(pblock2->LastNotifyParamID());
    }
    RefTargetHandle Clone(RemapDir& remap) override {
        PanelGridObject* copy = nullptr;
        try {
            copy = new PanelGridObject();
            copy->ReplaceReference(0, remap.CloneRef(pblock2));
            copy->MeshInvalid();
            BaseClone(this, copy, remap);
            return copy;
        } catch (...) {
            if (copy)
                copy->DeleteMe();
            return nullptr;
        }
    }
    void BuildMesh(TimeValue t) override {
        Interval valid = FOREVER;
        try {
            if (rebuild(t, valid)) {
                ivalid = valid;
                return;
            }
        } catch (...) {
            // Never propagate generation failures into host evaluation.
        }
        mesh.FreeAll();
        ivalid.SetInstant(t);
    }
};

void* Descriptor::Create(BOOL) {
    try {
        return new PanelGridObject();
    } catch (...) {
        return nullptr;
    }
}
} // namespace

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH)
        module = instance;
    return TRUE;
}

extern "C" {
__declspec(dllexport) const MCHAR* LibDescription() { return L"TECTON KIT Panel Grid"; }
__declspec(dllexport) int LibNumberClasses() { return 1; }
__declspec(dllexport) ClassDesc* LibClassDesc(int index) {
    return index == 0 ? &descriptor : nullptr;
}
__declspec(dllexport) ULONG LibVersion() { return VERSION_3DSMAX; }
}

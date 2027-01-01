// SPDX-FileCopyrightText: 2027 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0

#include "handles.hpp"
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <max.h>

#include <commctrl.h>
#include <numbers>
#include <windowsx.h>

namespace tectonkit::editor {
namespace {
class Tool final : public HandleTool, public std::enable_shared_from_this<Tool> {
    HWND window{};
    unsigned node;
    TimeValue frame;
    double scale, z;
    int axis;
    std::function<bool(const Handle*)> draw;
    std::function<void(Handle)> update;
    Handle state{}, base{}, requested{};
    QTimer resize;
    double layoutRadius() const {
        auto* ip = GetCOREInterface();
        auto* owner = ip->GetINodeByHandle(node);
        auto& view = ip->GetActiveViewExp();
        if (!owner || !view.IsAlive() || view.GetHWnd() != window || frame != ip->GetTime())
            return requested.radius;
        auto tm = owner->GetObjTMBeforeWSM(frame);
        auto n = (axis + 2) % 3;
        Point3 local;
        local[axis] = float(requested.center.x / scale);
        local[(axis + 1) % 3] = float(requested.center.y / scale);
        local[n] = float((requested.center.z + z) / scale);
        double width = view.GetScreenScaleFactor(local * tm) * scale /
                       std::max(.00001f, Length(tm.GetRow(axis)));
        return std::isfinite(width) && width > 0
                   ? std::clamp(requested.radius, width * .035, width * .105)
                   : requested.radius;
    }
    int mode = 0;
    Point start{};
    double previous = 0, delta = 0;
    static constexpr double rad = std::numbers::pi / 180.;
    bool point(LPARAM l, Point& p) {
        auto* ip = GetCOREInterface();
        if (ip->GetTime() != frame)
            return false;
        auto& view = ip->GetActiveViewExp();
        if (!view.IsAlive() || view.GetHWnd() != window)
            return false;
        auto* owner = ip->GetINodeByHandle(node);
        if (!owner)
            return false;
        Ray ray;
        view.MapScreenToWorldRay(float(GET_X_LPARAM(l)), float(GET_Y_LPARAM(l)), ray);
        const auto& h = mode ? base : state;
        auto tm = Inverse(owner->GetObjTMBeforeWSM(frame));
        auto local = [&](Point3 v, bool origin) {
            if (h.world)
                return h.coordinates({v.x * scale, v.y * scale, v.z * scale});
            v = origin ? v * tm : VectorTransform(tm, v);
            return h.coordinates({v[axis] * scale, v[(axis + 1) % 3] * scale,
                                  v[(axis + 2) % 3] * scale - (origin ? z : 0.)});
        };
        auto a = local(ray.p, true), b = local(ray.dir, false);
        double divisor = b.z - h.slopeU * b.x - h.slopeV * b.y;
        if (std::abs(divisor) < 1e-8 * std::hypot(b.x, b.y, b.z) || divisor == 0)
            return false;
        double t =
            (h.center.z - a.z + h.slopeU * (a.x - h.center.x) + h.slopeV * (a.y - h.center.y)) /
            divisor;
        p = {a.x + t * b.x, a.y + t * b.y, a.z + t * b.z};
        return std::isfinite(p.x) && std::isfinite(p.y);
    }
    void end() {
        mode = 0;
        if (window && GetCapture() == window)
            ReleaseCapture();
    }
    bool mouse(UINT msg, WPARAM w, LPARAM l) {
        if (msg == WM_CAPTURECHANGED) {
            mode = 0;
            return false;
        }
        if (msg == WM_NCDESTROY) {
            window = nullptr;
            mode = 0;
            return false;
        }
        if (mode && (msg == WM_RBUTTONDOWN || msg == WM_CANCELMODE ||
                     (msg == WM_KEYDOWN && w == VK_ESCAPE))) {
            end();
            update(base);
            return true;
        }
        if (mode && msg == WM_LBUTTONUP) {
            end();
            return true;
        }
        if (msg != WM_LBUTTONDOWN && !(mode && msg == WM_MOUSEMOVE))
            return false;
        Point p;
        if (!point(l, p))
            return mode != 0;
        if (!mode) {
            base = state;
            start = p;
            auto r = std::hypot(p.x - base.center.x, p.y - base.center.y);
            if (base.falloff) {
                auto outer = std::abs(r - base.threshold(base.low)),
                     inner = std::abs(r - base.threshold(base.high));
                if (std::min(outer, inner) > base.radius * .12)
                    return false;
                mode = outer < inner ? 4 : 5;
            } else if (std::abs(r - base.radius) <= base.radius * .18)
                mode = state.influence ? 3 : 2;
            else if (!state.influence && r < base.radius * .4)
                mode = 1;
            else
                return false;
            if (!draw(&state)) {
                mode = 0;
                return false;
            }
            previous = std::atan2(p.y - base.center.y, p.x - base.center.x) / rad;
            delta = 0;
            SetCapture(window);
            return true;
        }
        auto snap = [w](double v, double step) {
            return (w & MK_SHIFT) ? std::round(v / step) * step : v;
        };
        Handle next = base;
        if (mode == 1) {
            next.center.x = snap(base.center.x + p.x - start.x, 10);
            next.center.y = snap(base.center.y + p.y - start.y, 10);
        } else if (mode == 2) {
            auto angle = std::atan2(p.y - base.center.y, p.x - base.center.x) / rad;
            delta += std::remainder(angle - previous, 360.);
            previous = angle;
            next.angle = snap(base.angle + delta, 15);
        } else if (mode == 4 || mode == 5) {
            auto raw =
                100. * (1. - std::hypot(p.x - base.center.x, p.y - base.center.y) / base.radius);
            int value = int(std::round(snap(std::clamp(raw, 0., 100.), 5)));
            if (mode == 4)
                next.low = std::min(value, base.high - 1);
            else
                next.high = std::max(value, base.low + 1);
        } else
            next.radius = snap(std::hypot(p.x - base.center.x, p.y - base.center.y), 10);
        update(next);
        return true;
    }
    static LRESULT CALLBACK dispatch(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR,
                                     DWORD_PTR data) {
        try {
            auto self = reinterpret_cast<Tool*>(data)->shared_from_this();
            if (self->mouse(msg, w, l))
                return 0;
        } catch (...) {
        }
        return DefSubclassProc(hwnd, msg, w, l);
    }

  public:
    Tool(unsigned id, TimeValue t, double mm, double height, int plane,
         std::function<bool(const Handle*)> show, std::function<void(Handle)> fn)
        : node(id), frame(t), scale(mm), z(height), axis(plane), draw(std::move(show)),
          update(std::move(fn)) {}
    bool attach() {
        auto& view = GetCOREInterface()->GetActiveViewExp();
        if (!view.IsAlive())
            return false;
        window = view.GetHWnd();
        QObject::connect(&resize, &QTimer::timeout, &resize, [this] {
            if (!mode && !state.influence && window) {
                auto r = layoutRadius();
                if (std::abs(r - state.radius) > state.radius * .01) {
                    state.radius = r;
                    draw(&state);
                }
            }
        });
        return window && SetWindowSubclass(window, dispatch, reinterpret_cast<UINT_PTR>(this),
                                           reinterpret_cast<DWORD_PTR>(this));
    }
    void sync(const Handle& h) override {
        state = requested = h;
        if (!state.influence) {
            state.radius = layoutRadius();
            if (!resize.isActive())
                resize.start(120);
        }
        draw(&state);
    }
    ~Tool() override {
        if (window)
            RemoveWindowSubclass(window, dispatch, reinterpret_cast<UINT_PTR>(this));
        if (mode)
            end();
        try {
            draw(nullptr);
        } catch (...) {
        }
    }
};
} // namespace
std::shared_ptr<HandleTool> arm(unsigned id, int frame, double scale, double z, int axis,
                                std::function<bool(const Handle*)> draw,
                                std::function<void(Handle)> update) {
    auto tool =
        std::make_shared<Tool>(id, frame, scale, z, axis, std::move(draw), std::move(update));
    return tool->attach() ? tool : nullptr;
}
} // namespace tectonkit::editor

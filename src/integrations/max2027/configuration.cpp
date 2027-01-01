// SPDX-FileCopyrightText: 2027 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0

#include "designer.hpp"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace tectonkit::editor {
namespace {
constexpr qint64 limit = 4 * 1024 * 1024;
bool valid(const PanelPattern& g) {
    auto in = [](double n, double a, double b) { return n >= a && n <= b; };
    auto id = g.distribution.pattern;
    return in(g.width_mm, 1, 10000) && in(g.depth_mm, 1, 10000) && in(g.thickness_mm, 1, 10000) &&
           in(g.gap_mm, .1, 1000) && in(g.minimum_cut_mm, 0, 10000) &&
           in(std::abs(g.origin_u_mm), 0, 100000) && in(std::abs(g.origin_v_mm), 0, 100000) &&
           in(std::abs(g.angle_degrees), 0, 360000) && g.distribution.valid() &&
           in(g.distribution.seed, 0, 1000000) && g.repeat.valid() &&
           (id != PatternId::motif || g.motif.valid()) &&
           (id != PatternId::herringbone || g.width_mm >= g.depth_mm);
}
QJsonArray vector(Point p) { return {p.x, p.y, p.z}; }
bool readPoint(QJsonValue v, Point& p) {
    auto a = v.toArray();
    if (a.size() != 3 || !a[0].isDouble() || !a[1].isDouble() || !a[2].isDouble())
        return false;
    p = {a[0].toDouble(), a[1].toDouble(), a[2].toDouble()};
    return true;
}
} // namespace
bool save_configuration(const std::wstring& path, const PanelPattern& g) try {
    if (!valid(g))
        return false;
    auto& r = g.repeat;
    QJsonArray offsets;
    for (int i = 0; i < r.count; ++i)
        offsets.append(QJsonArray{vector(r.extra[i]), r.omit[i]});
    auto id = g.distribution.resolve(g.stagger);
    QJsonObject obj{{"format", "tecton.layout.1"},
                    {"pattern", int(id)},
                    {"sizeMM", QJsonArray{g.width_mm, g.depth_mm, g.thickness_mm}},
                    {"layout", QJsonArray{g.origin_u_mm, g.origin_v_mm, g.angle_degrees}},
                    {"gapMM", g.gap_mm},
                    {"minCutMM", g.minimum_cut_mm},
                    {"clip", g.clip_after},
                    {"seed", g.distribution.seed},
                    {"density", g.distribution.density_percent},
                    {"variation", g.distribution.height_variation_percent},
                    {"axis", int(r.by)},
                    {"phase", r.phase},
                    {"stepMM", vector(r.step)},
                    {"offsets", offsets},
                    {"gapVMM", r.gap_v_mm},
                    {"rowPercent", r.row_percent},
                    {"fit", r.fit}};
    if (id == PatternId::motif) {
        auto text = designer::encode({L"Layout", g.motif});
        if (text.empty())
            return false;
        obj.insert("motif", QString::fromStdWString(text));
    }
    auto bytes = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    QSaveFile file(QString::fromStdWString(path));
    return bytes.size() <= limit && file.open(QIODevice::WriteOnly) &&
           file.write(bytes) == bytes.size() && file.commit();
} catch (...) {
    return false;
}
bool load_configuration(const std::wstring& path, PanelPattern& dest) try {
    QFile file(QString::fromStdWString(path));
    if (!file.open(QIODevice::ReadOnly) || file.size() > limit)
        return false;
    auto bytes = file.read(limit + 1);
    if (bytes.size() > limit || !file.atEnd() || file.error() != QFileDevice::NoError)
        return false;
    const auto o = QJsonDocument::fromJson(bytes).object();
    Point size{}, pose{};
    if (o["format"] != "tecton.layout.1" || !readPoint(o["sizeMM"], size) ||
        !readPoint(o["layout"], pose) || !o["clip"].isBool() || !o["fit"].isBool() ||
        !o["offsets"].isArray())
        return false;
    const int id = o["pattern"].toInt(-1);
    if (id < 0 || id > 20 || o.size() != (id == 20 ? 18 : 17))
        return false;
    auto g = dest;
    g.width_mm = size.x;
    g.depth_mm = size.y;
    g.thickness_mm = size.z;
    g.origin_u_mm = pose.x;
    g.origin_v_mm = pose.y;
    g.angle_degrees = pose.z;
    g.gap_mm = o["gapMM"].toDouble(-1);
    g.minimum_cut_mm = o["minCutMM"].toDouble(-1);
    g.clip_after = o["clip"].toBool();
    g.stagger = false;
    g.distribution = {PatternId(id), o["seed"].toInt(-1), o["density"].toInt(-1),
                      o["variation"].toInt(-1)};
    g.motif = {};
    if (id == 20) {
        designer::Design design;
        auto text = o["motif"].toString();
        if (text.contains(QChar::Null) || !designer::decode(text.toStdWString().c_str(), design))
            return false;
        g.motif = std::move(design.motif);
    }
    g.repeat = {};
    auto& r = g.repeat;
    r.by = RepeatBy(o["axis"].toInt(-1));
    r.phase = o["phase"].toInt(1000001);
    r.fit = o["fit"].toBool();
    r.gap_v_mm = o["gapVMM"].toDouble(-1);
    r.row_percent = o["rowPercent"].toDouble(1e30);
    auto offsets = o["offsets"].toArray();
    if (!readPoint(o["stepMM"], r.step) || offsets.size() > Repeat::capacity)
        return false;
    for (auto item : offsets) {
        auto a = item.toArray();
        if (a.size() != 2 || !readPoint(a[0], r.extra[r.count]) || !a[1].isBool())
            return false;
        r.omit[r.count++] = a[1].toBool();
    }
    if (!valid(g))
        return false;
    dest = std::move(g);
    return true;
} catch (...) {
    return false;
}
} // namespace tectonkit::editor

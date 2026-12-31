// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "designer.hpp"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <cmath>

namespace tectonkit::designer {
namespace {
bool vector3(const QJsonValue& j, Point& p) {
    auto a = j.toArray();
    if (a.size() != 3 || !a[0].isDouble() || !a[1].isDouble() || !a[2].isDouble())
        return false;
    p = {a[0].toDouble(), a[1].toDouble(), a[2].toDouble()};
    return true;
}
bool parse(const QByteArray& data, Design& value) {
    if (data.size() > static_cast<qsizetype>(byte_limit))
        return false;
    const auto root = QJsonDocument::fromJson(data).object();
    if (root.size() != 5 || root.value("format") != "tecton-motif" ||
        (root.value("version").toInt() != 1 && root.value("version").toInt() != 2 &&
         root.value("version").toInt() != 3))
        return false;
    Design draft;
    auto& m = draft.motif;
    const auto title = root.value("name").toString().trimmed();
    if (title.isEmpty() || title.size() > 80)
        return false;
    for (auto c : title)
        if (c.category() == QChar::Other_Control)
            return false;
    draft.name = title.toStdWString();
    const auto cell = root.value("cellMM").toArray();
    if (cell.size() != 2)
        return false;
    m.width = cell[0].toDouble();
    m.depth = cell[1].toDouble();
    auto entries = root.value("elements").toArray();
    if (entries.size() > Motif::capacity)
        return false;
    auto vertices = Motif::max_vertices, faces = Motif::max_faces;
    for (const auto item : entries) {
        auto o = item.toObject();
        auto& e = m.elements.emplace_back();
        const bool legacy = root.value("version").toInt() == 1;
        const bool mesh = o.contains(legacy ? "mesh" : "choices");
        if (o.size() != (mesh ? 7 : 6) || !o.value("enabled").isBool() ||
            !o.value("angle").isDouble())
            return false;
        e.id = o.value("id").toInt(-1);
        e.enabled = o.value("enabled").toBool();
        e.angle = o.value("angle").toDouble();
        if (!vector3(o.value("centerMM"), e.center) || !vector3(o.value("sizeMM"), e.size) ||
            !vector3(o.value("variation"), e.variation))
            return false;
        if (!mesh)
            continue;
        auto choices = legacy ? QJsonArray{o.value("mesh")} : o.value("choices").toArray();
        if (choices.isEmpty() || choices.size() > Element::max_choices)
            return false;
        for (int index = 0; index < choices.size(); ++index) {
            auto obj = choices[index].toObject();
            auto& choice = index ? e.alternatives.emplace_back() : static_cast<MeshChoice&>(e);
            if (!legacy) {
                choice.weight = obj.take("weight").toInt(-1);
                if (obj.contains("materials")) {
                    auto ids = obj.take("materials").toArray();
                    if (ids.isEmpty() || std::size_t(ids.size()) > faces)
                        return false;
                    for (auto id : ids) {
                        int n = id.toInt(-1);
                        if (n < 0 || n > 65535)
                            return false;
                        choice.materials.push_back(static_cast<std::uint16_t>(n));
                    }
                }
                for (int channel = 0;
                     channel < (root.value("version").toInt() == 3 ? SurfaceSettings::channels : 1);
                     ++channel) {
                    auto field = channel ? QString("uvw%1").arg(channel + 1) : QString("uvw");
                    if (!obj.contains(field))
                        continue;
                    auto uv = obj.take(field).toObject();
                    auto verts = uv.value("vertices").toArray(),
                         indices = uv.value("faces").toArray();
                    if (uv.size() != 2 || verts.isEmpty() || indices.isEmpty() ||
                        std::size_t(verts.size()) > 3 * faces ||
                        std::size_t(indices.size()) > faces)
                        return false;
                    for (auto v : verts)
                        if (!vector3(v, choice.map(channel).vertices.emplace_back()))
                            return false;
                    for (auto f : indices) {
                        auto a = f.toArray();
                        if (a.size() != 3)
                            return false;
                        auto& tri = choice.map(channel).triangles.emplace_back();
                        for (int i = 0; i < 3; ++i) {
                            auto n = a[i].toInt(-1);
                            if (n < 0 || n >= verts.size())
                                return false;
                            tri[i] = unsigned(n);
                        }
                    }
                }
            }
            auto points = obj.value("vertices").toArray(), triangles = obj.value("faces").toArray();
            if (obj.size() != 2 || points.isEmpty() || triangles.isEmpty() ||
                std::size_t(points.size()) > vertices || std::size_t(triangles.size()) > faces)
                return false;
            vertices -= std::size_t(points.size());
            faces -= std::size_t(triangles.size());
            for (const auto p : points)
                if (!vector3(p, choice.mesh.vertices.emplace_back()))
                    return false;
            for (const auto face : triangles) {
                auto a = face.toArray();
                if (a.size() != 4)
                    return false;
                Triangle tri{};
                for (int j = 0; j < 3; ++j) {
                    int v = a[j].toInt(-1);
                    if (v < 0 || v >= points.size())
                        return false;
                    tri[j] = static_cast<unsigned>(v);
                }
                int mask = a[3].toInt(-1);
                if (mask < 0 || mask > 7)
                    return false;
                choice.mesh.triangles.push_back(tri);
                choice.visible.push_back(static_cast<std::uint8_t>(mask));
            }
        }
    }
    if (!m.valid())
        return false;
    value = std::move(draft);
    return true;
}
QByteArray serialize(const Design& value) {
    const auto& m = value.motif;
    auto title = QString::fromStdWString(value.name).trimmed();
    if (!m.valid() || title.isEmpty() || title.size() > 80)
        return {};
    for (auto c : title)
        if (c.category() == QChar::Other_Control)
            return {};
    QJsonArray elements;
    int version = 2;
    auto triple = [](Point p) { return QJsonArray{p.x, p.y, p.z}; };
    for (auto& e : m.elements) {
        QJsonObject o{{"id", e.id},
                      {"enabled", e.enabled},
                      {"angle", e.angle},
                      {"centerMM", triple(e.center)},
                      {"sizeMM", triple(e.size)},
                      {"variation", triple(e.variation)}};
        if (!e.mesh.vertices.empty()) {
            QJsonArray choices;
            auto append = [&](const MeshChoice& shape) {
                QJsonArray points, faces;
                for (auto p : shape.mesh.vertices)
                    points.append(triple(p));
                for (std::size_t i = 0; i < shape.mesh.triangles.size(); ++i) {
                    auto [a, b, c] = shape.mesh.triangles[i];
                    faces.append(QJsonArray{int(a), int(b), int(c), int(shape.visible[i])});
                }
                QJsonObject entry{{"vertices", points}, {"faces", faces}, {"weight", shape.weight}};
                if (!shape.materials.empty()) {
                    QJsonArray ids;
                    for (auto id : shape.materials)
                        ids.append(int(id));
                    entry["materials"] = ids;
                }
                for (int channel = 0; channel < SurfaceSettings::channels; ++channel) {
                    if (shape.map(channel).vertices.empty())
                        continue;
                    if (channel)
                        version = 3;
                    QJsonArray verts, indices;
                    for (auto p : shape.map(channel).vertices)
                        verts.append(triple(p));
                    for (auto [a, b, c] : shape.map(channel).triangles)
                        indices.append(QJsonArray{int(a), int(b), int(c)});
                    entry[channel ? QString("uvw%1").arg(channel + 1) : QString("uvw")] =
                        QJsonObject{{"vertices", verts}, {"faces", indices}};
                }
                choices.append(entry);
            };
            append(e);
            for (auto& shape : e.alternatives)
                append(shape);
            o["choices"] = choices;
        }
        elements.append(o);
    }
    auto bytes = QJsonDocument(QJsonObject{{"format", "tecton-motif"},
                                           {"version", version},
                                           {"name", title},
                                           {"cellMM", QJsonArray{m.width, m.depth}},
                                           {"elements", elements}})
                     .toJson(QJsonDocument::Compact);
    return bytes.size() <= static_cast<qsizetype>(byte_limit) ? bytes : QByteArray{};
}
} // namespace
bool decode(const wchar_t* text, Design& value) {
    if (!text)
        return false;
    std::size_t n = 0;
    while (n <= byte_limit && text[n])
        ++n;
    return n <= byte_limit && parse(QString::fromWCharArray(text, qsizetype(n)).toUtf8(), value);
}
std::wstring encode(const Design& value) {
    return QString::fromUtf8(serialize(value)).toStdWString();
}
bool load(const std::wstring& path, Design& value) {
    QFile file(QString::fromStdWString(path));
    if (!file.open(QIODevice::ReadOnly) || file.size() > static_cast<qint64>(byte_limit))
        return false;
    auto bytes = file.read(static_cast<qint64>(byte_limit) + 1);
    return file.error() == QFileDevice::NoError && file.atEnd() && parse(bytes, value);
}
bool save(const std::wstring& path, const Design& value) {
    const auto bytes = serialize(value);
    if (bytes.isEmpty())
        return false;
    QSaveFile file(QString::fromStdWString(path));
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}
} // namespace tectonkit::designer

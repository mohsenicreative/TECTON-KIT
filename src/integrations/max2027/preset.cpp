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
        root.value("version").toInt() != 1)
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
        const bool mesh = o.contains("mesh");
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
        auto obj = o.value("mesh").toObject();
        auto points = obj.value("vertices").toArray(), triangles = obj.value("faces").toArray();
        if (obj.size() != 2 || points.isEmpty() || triangles.isEmpty() ||
            std::size_t(points.size()) > vertices || std::size_t(triangles.size()) > faces)
            return false;
        vertices -= std::size_t(points.size());
        faces -= std::size_t(triangles.size());
        for (const auto p : points)
            if (!vector3(p, e.mesh.vertices.emplace_back()))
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
            e.mesh.triangles.push_back(tri);
            e.visible.push_back(static_cast<std::uint8_t>(mask));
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
    auto triple = [](Point p) { return QJsonArray{p.x, p.y, p.z}; };
    for (auto& e : m.elements) {
        QJsonObject o{{"id", e.id},
                      {"enabled", e.enabled},
                      {"angle", e.angle},
                      {"centerMM", triple(e.center)},
                      {"sizeMM", triple(e.size)},
                      {"variation", triple(e.variation)}};
        if (!e.mesh.vertices.empty()) {
            QJsonArray points, faces;
            for (auto p : e.mesh.vertices)
                points.append(triple(p));
            for (std::size_t i = 0; i < e.mesh.triangles.size(); ++i) {
                auto [a, b, c] = e.mesh.triangles[i];
                faces.append(QJsonArray{int(a), int(b), int(c), int(e.visible[i])});
            }
            o["mesh"] = QJsonObject{{"vertices", points}, {"faces", faces}};
        }
        elements.append(o);
    }
    auto bytes = QJsonDocument(QJsonObject{{"format", "tecton-motif"},
                                           {"version", 1},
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

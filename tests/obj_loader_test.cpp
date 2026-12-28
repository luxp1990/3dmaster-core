#include "model_loader_worker.h"
#include "camera_clip.h"

#include <QCoreApplication>
#include <QDebug>
#include <QFile>
#include <QTemporaryDir>
#include <cmath>
#include <cstring>
#include <limits>

static bool checkModel(const QTemporaryDir& dir, const char* name,
                       const QByteArray& source, int triangles, int vertices,
                       const QVector3D* expectedBoundsMax = nullptr,
                       const QVector4D* expectedFirstColor = nullptr,
                       float expectedSignedArea = 0,
                       const QVector3D* expectedBoundsMin = nullptr,
                       float expectedRadius = -1)
{
    QFile obj(dir.filePath(QString::fromLatin1(name)));
    if (!obj.open(QIODevice::WriteOnly) || obj.write(source) != source.size())
        return false;
    obj.close();

    ModelDataPtr model;
    int failures = 0;
    ModelLoaderWorker loader(obj.fileName());
    QObject::connect(&loader, &ModelLoaderWorker::sigFinished, &loader,
                     [&model](ModelDataPtr data) { model = std::move(data); });
    QObject::connect(&loader, &ModelLoaderWorker::sigFailed, &loader,
                     [&failures](const QString&) { ++failures; });
    loader.startLoading();

    bool passed = vertices == 0
        ? !model && failures == 1
        : model && failures == 0 && model->meshes.size() == 1
            && model->totalTriangles == static_cast<uint64_t>(triangles)
            && model->totalVertices == static_cast<uint64_t>(vertices);
    if (passed && expectedBoundsMax)
        passed = model && model->boundsMax == *expectedBoundsMax;
    if (passed && expectedBoundsMin)
        passed = model && model->boundsMin == *expectedBoundsMin
            && model->meshes[0].localAabbMin == *expectedBoundsMin;
    if (passed && expectedRadius >= 0)
        passed = model && std::abs(model->boundingRadius - expectedRadius) < 0.01f;
    if (passed && expectedFirstColor)
        passed = model && !model->meshes[0].vertices.isEmpty()
            && model->meshes[0].vertices[0].color == *expectedFirstColor;
    if (passed && model) {
        const float radius = model->boundingRadius;
        const float distance = 2.6f * radius;
        const auto clip = CameraClip::forView(distance, radius);
        passed = clip.nearPlane > 0 && clip.nearPlane < distance - radius
              && clip.farPlane > distance + radius;
    }
    if (passed && expectedSignedArea != 0) {
        const auto& mesh = model->meshes.front();
        auto point = [&](int i) { return mesh.vertices[mesh.indices[i]].position; };
        float total = 0;
        for (int i = 0; i < mesh.indices.size(); i += 3) {
            const float area = QVector3D::crossProduct(point(i+1) - point(i),
                                                        point(i+2) - point(i)).z() / 2;
            if (area * expectedSignedArea <= 0) passed = false;
            total += area;
        }
        passed &= qFuzzyCompare(total, expectedSignedArea);
    }
    if (!passed)
        qCritical() << name << "failed: output model" << bool(model)
                    << "triangles" << (model ? model->totalTriangles : 0)
                    << "vertices" << (model ? model->totalVertices : 0)
                    << "failure signals" << failures;
    return passed;
}

static bool checkRejectedPath(const QString& path, const char* name)
{
    ModelDataPtr model;
    int failures = 0;
    ModelLoaderWorker loader(path);
    QObject::connect(&loader, &ModelLoaderWorker::sigFinished, &loader,
                     [&model](ModelDataPtr data) { model = std::move(data); });
    QObject::connect(&loader, &ModelLoaderWorker::sigFailed, &loader,
                     [&failures](const QString&) { ++failures; });
    loader.startLoading();
    const bool passed = !model && failures == 1;
    if (!passed)
        qCritical() << name << "failed: output model" << bool(model)
                    << "failure signals" << failures;
    return passed;
}

static QByteArray binaryStl(quint32 triangleCount, const QByteArray& triangles)
{
    QByteArray out(80, '\0');
    out.append(reinterpret_cast<const char*>(&triangleCount), 4);
    out.append(triangles);
    return out;
}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    if (!dir.isValid())
        return 1;

    const QByteArray ordinary = "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\n";
    bool ok = true;
    ok &= checkModel(dir, "tiny.obj", "v 0 0 0\nv .001 0 0\nv 0 .001 0\nf 1 2 3\n", 1, 3);
    const QByteArray concave = "v 0 0 0\nv 3 0 0\nv 3 3 0\nv 2 3 0\n"
                               "v 2 1 0\nv 1 1 0\nv 1 3 0\nv 0 3 0\n";
    ok &= checkModel(dir, "ccw.obj", concave + "f 1 2 3 4 5 6 7 8\n", 6, 8, nullptr, nullptr, 7);
    ok &= checkModel(dir, "cw.obj", concave + "f 8 7 6 5 4 3 2 1\n", 6, 8, nullptr, nullptr, -7);
    ok &= checkModel(dir, "plain.obj", ordinary + "f 1 2 3 4\n", 2, 4);
    // Collinear corner on the bottom edge and a duplicated corner must not
    // stall ear clipping or leave a degenerate triangle behind.
    ok &= checkModel(dir, "collinear.obj",
                     concave + "v 1.5 0 0\nf 1 9 2 3 4 5 6 7 8\n",
                     6, 9, nullptr, nullptr, 7);
    ok &= checkModel(dir, "duplicate.obj", concave + "f 1 2 3 4 5 5 6 7 8\n",
                     6, 9, nullptr, nullptr, 7);
    // A concave face above the ear-clipping cap falls back to a fan
    // (598 triangles) instead of occupying the loader thread in O(n^3).
    {
        QByteArray star;
        for (int i = 0; i < 600; ++i) {
            const double angle = 2 * 3.141592653589793 * i / 600;
            const double radius = (i % 2 == 0) ? 2.0 : 1.0;
            star += QByteArray("v ") + QByteArray::number(radius * std::cos(angle), 'f', 6)
                  + ' ' + QByteArray::number(radius * std::sin(angle), 'f', 6) + " 0\n";
        }
        star += 'f';
        for (int i = 1; i <= 600; ++i)
            star += ' ' + QByteArray::number(i);
        star += '\n';
        ok &= checkModel(dir, "large-ngon.obj", star, 598, 600);
    }
    ok &= checkModel(dir, "tabs.obj", "v\t0\t0\t0\nv\t1 0\t0\nv 0\t1 0\nf\t1\t2\t3\n", 1, 3);
    ok &= checkModel(dir, "comment.obj", ordinary + "f -4 -3 -2 # first triangle\n", 1, 3);
    ok &= checkModel(dir, "mixed.obj", ordinary + "f 1 2 9\nf 1 2 3\n", 1, 3);
    ok &= checkModel(dir, "missing.obj", ordinary + "f 1 2 9\n", 0, 0);
    const QVector3D boundsMax(2, 3, 0);
    const QVector4D firstColor(1, 0, 0, 1);
    ok &= checkModel(dir, "reordered.ply",
        "ply\nformat ascii 1.0\nelement vertex 3\n"
        "property uchar red\nproperty float z\nproperty uchar green\n"
        "property float y\nproperty uchar blue\nproperty float x\n"
        "element face 1\nproperty list uchar int vertex_indices\nend_header\n"
        "255 0 0 0 0 0\n255 0 0 0 0 2\n255 0 0 3 0 0\n3 0 1 2\n",
        1, 3, &boundsMax, &firstColor);
    // Use distinct temp paths so the loader cache cannot mask the mmap/buffered paths.
    for (const char* mode : {"0", "1"}) {
        qputenv("3DMASTER_USE_MMAP", mode);
        QTemporaryDir binaryDir;
        const QByteArray header = "ply\nformat binary_little_endian 1.0\nelement vertex 3\n"
            "property int8 x\nproperty int32 y\nproperty float64 z\n";
        const QByteArray face = "element face 1\nproperty uchar material\n"
            "property list ushort ushort vertex_indices\nproperty list uchar float texcoord\n";
        const QByteArray vertices = QByteArray::fromHex(
            "ff000000000000000000000000" // (-1, 0, 0)
            "02010000000000000000000000" // (2, 1, 0)
            "0003000000000000000000f83f"); // (0, 3, 1.5)
        const QByteArray body = QByteArray::fromHex("0a030000000100020000");
        const QByteArray binary = header + face + "end_header\n" + vertices + body;
        const QVector3D mn(-1,0,0), mx(2,3,1.5f);
        ok &= checkModel(binaryDir, "mixed-types.ply", binary, 1, 3, &mx, nullptr, 0, &mn);
        ok &= checkModel(binaryDir, "truncated-face.ply", binary.chopped(2), 0, 0);
        ok &= checkModel(binaryDir, "truncated-vertex.ply", header + "end_header\n" + vertices.chopped(1), 0, 0);
        ok &= checkModel(binaryDir, "points.ply", header + "end_header\n" + vertices, 0, 3, &mx, nullptr, 0, &mn);
        for (const auto& item : {QByteArray("uchar"), QByteArray("int16"), QByteArray("uint32")}) {
            const QByteArray topology = item == "uchar" ? QByteArray::fromHex("03000102")
                : item == "int16" ? QByteArray::fromHex("03000001000200")
                : QByteArray::fromHex("03000000000100000002000000");
            const QByteArray fileName = item + ".ply";
            const QByteArray h = header + "element face 1\nproperty list char " + item + " vertex_index\nend_header\n";
            ok &= checkModel(binaryDir, fileName.constData(), h + vertices + topology, 1, 3, &mx);
            QByteArray invalid = topology; invalid[1] = char(127);
            ok &= checkModel(binaryDir, ("bad-" + fileName).constData(), h + vertices + invalid, 0, 0);
        }
        const auto prefix = header + "element face 2\nproperty list char int8 vertex_indices\nend_header\n";
        ok &= checkModel(binaryDir, "short-then-valid.ply",
            prefix + vertices + QByteArray::fromHex("02000103000102"), 1, 3, &mx);
        ok &= checkModel(binaryDir, "negative-count.ply", prefix + vertices + QByteArray::fromHex("ff"), 0, 0);
    }
    for (int sign : {1, -1}) {
        const int x = sign * 2000000000;
        const QByteArray xs = QByteArray::number(x), end = QByteArray::number(x + 256);
        const QByteArray obj = "v " + xs + " 0 0\nv " + end + " 0 0\nv " + xs + " 256 0\nf 1 2 3\n";
        const QVector3D mn(float(x),0,0), mx(float(x+256),256,0);
        ok &= checkModel(dir, sign > 0 ? "east.obj" : "west.obj", obj,
                         1, 3, &mx, nullptr, 0, &mn, std::sqrt(2.f)*128.f);
        ModelData transformed;
        SubMesh part;
        part.vertices << Vertex(QVector3D(0,0,0)) << Vertex(QVector3D(256,256,0));
        part.transform.translate(float(x), 0, 0);
        transformed.meshes << part;
        transformed.calculateBounds();
        ok &= transformed.boundsMin == mn && transformed.boundsMax == mx
            && std::abs(transformed.boundingRadius - std::sqrt(2.f)*128.f) < .01f;
    }

    // Empty, truncated, or unsupported inputs must fail without a partial model.
    ok &= checkModel(dir, "empty.obj", QByteArray(), 0, 0);
    ok &= checkModel(dir, "empty.stl", QByteArray(), 0, 0);
    ok &= checkModel(dir, "empty.ply", QByteArray(), 0, 0);
    ok &= checkModel(dir, "empty.off", QByteArray(), 0, 0);
    ok &= checkModel(dir, "empty.3mf", QByteArray(), 0, 0);
    ok &= checkModel(dir, "short.stl", QByteArray(40, 'x'), 0, 0);
    ok &= checkModel(dir, "verts-only.obj", ordinary, 0, 0);
    ok &= checkModel(dir, "garbage.obj", "this is not an obj\n", 0, 0);
    ok &= checkModel(dir, "bad.ply", "not a ply\n", 0, 0);
    ok &= checkModel(dir, "bad.off", "NOTOFF\n3 1 0\n0 0 0\n1 0 0\n0 1 0\n3 0 1 2\n", 0, 0);
    ok &= checkModel(dir, "notzip.3mf", "this is not a zip archive", 0, 0);
    ok &= checkModel(dir, "unsupported.xyz", ordinary, 0, 0);
    ok &= checkRejectedPath(dir.filePath("missing.obj"), "missing.obj");
    ok &= checkModel(dir, "mesh-only.step", "ISO-10303-21;", 0, 0);

    const QByteArray asciiStl =
        "solid t\n"
        "facet normal 0 0 1\n"
        " outer loop\n"
        "  vertex 0 0 0\n"
        "  vertex 1 0 0\n"
        "  vertex 0 1 0\n"
        " endloop\n"
        "endfacet\n"
        "endsolid t\n";
    ok &= checkModel(dir, "ok-ascii.stl", asciiStl, 1, 3);
    QByteArray emptyAscii = "solid empty\nendsolid empty\n";
    while (emptyAscii.size() < 84)
        emptyAscii.append(' ');
    ok &= checkModel(dir, "empty-ascii.stl", emptyAscii, 0, 0);

    float tri[12] = {0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 1.f, 0.f};
    QByteArray oneTri(reinterpret_cast<const char*>(tri), sizeof(tri));
    oneTri.append(char(0));
    oneTri.append(char(0));
    ok &= checkModel(dir, "ok-binary.stl", binaryStl(1, oneTri), 1, 3);
    ok &= checkModel(dir, "lying.stl", binaryStl(1000000, QByteArray(150, '\0')), 0, 0);
    ok &= checkModel(dir, "truncated-binary.stl", binaryStl(1, oneTri.left(20)), 0, 0);
    ok &= checkModel(dir, "zero-count.stl", binaryStl(0, QByteArray()), 0, 0);
    QByteArray nanTri = oneTri;
    const float nan = std::numeric_limits<float>::quiet_NaN();
    memcpy(nanTri.data() + 12, &nan, 4);
    ok &= checkModel(dir, "nan-binary.stl", binaryStl(1, nanTri), 0, 0);

    ok &= checkModel(dir, "ok.off", "OFF\n3 1 0\n0 0 0\n1 0 0\n0 1 0\n3 0 1 2\n", 1, 3);
    ok &= checkModel(dir, "off-oob.off", "OFF\n3 1 0\n0 0 0\n1 0 0\n0 1 0\n3 0 1 9\n", 0, 0);
    return ok ? 0 : 1;
}

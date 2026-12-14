#include "model_loader_worker.h"

#include <QCoreApplication>
#include <QDebug>
#include <QFile>
#include <QTemporaryDir>

static bool checkModel(const QTemporaryDir& dir, const char* name,
                       const QByteArray& source, int triangles, int vertices,
                       const QVector3D* expectedBoundsMax = nullptr,
                       const QVector4D* expectedFirstColor = nullptr)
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

    bool passed = triangles == 0
        ? !model && failures == 1
        : model && failures == 0 && model->meshes.size() == 1
            && model->totalTriangles == static_cast<uint64_t>(triangles)
            && model->totalVertices == static_cast<uint64_t>(vertices);
    if (passed && expectedBoundsMax)
        passed = model && model->boundsMax == *expectedBoundsMax;
    if (passed && expectedFirstColor)
        passed = model && !model->meshes[0].vertices.isEmpty()
            && model->meshes[0].vertices[0].color == *expectedFirstColor;
    if (!passed)
        qCritical() << name << "failed: output model" << bool(model)
                    << "triangles" << (model ? model->totalTriangles : 0)
                    << "vertices" << (model ? model->totalVertices : 0)
                    << "failure signals" << failures;
    return passed;
}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    if (!dir.isValid())
        return 1;

    const QByteArray ordinary = "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\n";
    bool ok = true;
    ok &= checkModel(dir, "plain.obj", ordinary + "f 1 2 3 4\n", 2, 4);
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
    return ok ? 0 : 1;
}

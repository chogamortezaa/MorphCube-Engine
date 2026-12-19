#include "assets/GltfImporter.h"

#include <QDataStream>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

using MorphCube::GltfImporter;
using MorphCube::ImportedModel;

class GltfImporterTests final : public QObject
{
    Q_OBJECT

private:
    static QString writeTriangleGltf(const QString& path)
    {
        QByteArray binary;
        QDataStream stream(&binary, QIODevice::WriteOnly);
        stream.setByteOrder(QDataStream::LittleEndian);
        stream.setFloatingPointPrecision(QDataStream::SinglePrecision);

        stream << 0.0f << 0.0f << 0.0f;
        stream << 1.0f << 0.0f << 0.0f;
        stream << 0.0f << 1.0f << 0.0f;
        stream << quint16(0) << quint16(1) << quint16(2);

        QJsonObject positionView{
            {QStringLiteral("buffer"), 0},
            {QStringLiteral("byteOffset"), 0},
            {QStringLiteral("byteLength"), 36},
            {QStringLiteral("target"), 34962}
        };
        QJsonObject indexView{
            {QStringLiteral("buffer"), 0},
            {QStringLiteral("byteOffset"), 36},
            {QStringLiteral("byteLength"), 6},
            {QStringLiteral("target"), 34963}
        };

        QJsonObject positionAccessor{
            {QStringLiteral("bufferView"), 0},
            {QStringLiteral("componentType"), 5126},
            {QStringLiteral("count"), 3},
            {QStringLiteral("type"), QStringLiteral("VEC3")},
            {QStringLiteral("min"), QJsonArray{0, 0, 0}},
            {QStringLiteral("max"), QJsonArray{1, 1, 0}}
        };
        QJsonObject indexAccessor{
            {QStringLiteral("bufferView"), 1},
            {QStringLiteral("componentType"), 5123},
            {QStringLiteral("count"), 3},
            {QStringLiteral("type"), QStringLiteral("SCALAR")}
        };
        QJsonObject primitive{
            {QStringLiteral("attributes"),
             QJsonObject{{QStringLiteral("POSITION"), 0}}},
            {QStringLiteral("indices"), 1}
        };
        QJsonObject mesh{
            {QStringLiteral("name"), QStringLiteral("Triangle")},
            {QStringLiteral("primitives"), QJsonArray{primitive}}
        };
        QJsonObject node{
            {QStringLiteral("name"), QStringLiteral("TriangleNode")},
            {QStringLiteral("mesh"), 0}
        };
        QJsonObject scene{{QStringLiteral("nodes"), QJsonArray{0}}};

        QJsonObject root{
            {QStringLiteral("asset"),
             QJsonObject{{QStringLiteral("version"), QStringLiteral("2.0")},
                         {QStringLiteral("generator"), QStringLiteral("MorphCube Tests")}}},
            {QStringLiteral("buffers"),
             QJsonArray{QJsonObject{
                 {QStringLiteral("byteLength"), binary.size()},
                 {QStringLiteral("uri"),
                  QStringLiteral("data:application/octet-stream;base64,") +
                      QString::fromLatin1(binary.toBase64())}
             }}},
            {QStringLiteral("bufferViews"), QJsonArray{positionView, indexView}},
            {QStringLiteral("accessors"), QJsonArray{positionAccessor, indexAccessor}},
            {QStringLiteral("meshes"), QJsonArray{mesh}},
            {QStringLiteral("nodes"), QJsonArray{node}},
            {QStringLiteral("scenes"), QJsonArray{scene}},
            {QStringLiteral("scene"), 0}
        };

        QFile file(path);
        if (!file.open(QIODevice::WriteOnly))
            return {};
        file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
        file.close();
        return path;
    }

private slots:
    void importsTriangleGeometry();
    void rejectsUnsupportedExtension();
    void rejectsMalformedFile();
    void rejectsMissingFile();
};

void GltfImporterTests::importsTriangleGeometry()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeTriangleGltf(
        directory.filePath(QStringLiteral("triangle.gltf")));
    QVERIFY(!path.isEmpty());

    ImportedModel model;
    QString error;
    QVERIFY2(GltfImporter::load(path, &model, &error), qPrintable(error));
    QCOMPARE(model.meshes.size(), 1);
    QCOMPARE(model.meshes.first().name, QStringLiteral("Triangle"));
    QCOMPARE(model.meshes.first().primitives.size(), 1);

    const auto& primitive = model.meshes.first().primitives.first();
    QCOMPARE(primitive.positions.size(), 3);
    QCOMPARE(primitive.indices.size(), 3);
    QCOMPARE(primitive.indices.at(0), quint32(0));
    QCOMPARE(primitive.indices.at(1), quint32(1));
    QCOMPARE(primitive.indices.at(2), quint32(2));
    QCOMPARE(primitive.positions.at(1), QVector3D(1, 0, 0));
    QCOMPARE(model.nodes.size(), 1);
    QCOMPARE(model.nodes.first().meshIndex, 0);
    QCOMPARE(model.generator, QStringLiteral("MorphCube Tests"));
}

void GltfImporterTests::rejectsUnsupportedExtension()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("model.fbx"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("not a glTF");
    file.close();

    ImportedModel model;
    QString error;
    QVERIFY(!GltfImporter::load(path, &model, &error));
    QVERIFY(!error.isEmpty());
}

void GltfImporterTests::rejectsMalformedFile()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("broken.gltf"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("{ malformed");
    file.close();

    ImportedModel model;
    QString error;
    QVERIFY(!GltfImporter::load(path, &model, &error));
    QVERIFY(!error.isEmpty());
}

void GltfImporterTests::rejectsMissingFile()
{
    ImportedModel model;
    QString error;
    QVERIFY(!GltfImporter::load(
        QStringLiteral("missing-file.glb"), &model, &error));
    QVERIFY(!error.isEmpty());
}

QTEST_GUILESS_MAIN(GltfImporterTests)
#include "GltfImporterTests.moc"

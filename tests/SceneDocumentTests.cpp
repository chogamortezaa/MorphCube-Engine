#include "scene/SceneDocument.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

using MorphCube::SceneDocument;
using MorphCube::SceneNode;

class SceneDocumentTests final : public QObject
{
    Q_OBJECT

private slots:
    void defaultSceneContainsCoreNodes();
    void addNodeValidatesIdentityAndParent();
    void jsonRoundTripPreservesHierarchyAndTransform();
    void rejectsMissingParent();
    void rejectsDuplicateIds();
    void rejectsSelfParenting();
    void rejectsMultiNodeParentCycle();
    void failedImportDoesNotModifyDocument();
    void savesAndLoadsSceneFile();
    void rejectsMalformedJsonFile();
};

void SceneDocumentTests::defaultSceneContainsCoreNodes()
{
    const SceneDocument document;
    QCOMPARE(document.nodes().size(), 3);
    QVERIFY(document.findNode(document.nodes().at(0).id));
    QCOMPARE(document.nodes().at(0).type, QStringLiteral("Camera"));
    QCOMPARE(document.nodes().at(1).type, QStringLiteral("DirectionalLight"));
    QCOMPARE(document.nodes().at(2).type, QStringLiteral("Mesh"));
}

void SceneDocumentTests::addNodeValidatesIdentityAndParent()
{
    SceneDocument document;
    const QString parentId = document.nodes().first().id;

    SceneNode child;
    child.id = QStringLiteral("test-child");
    child.name = QStringLiteral("Test Child");
    child.type = QStringLiteral("Mesh");
    child.parentId = parentId;
    QVERIFY(document.addNode(child));

    QString error;
    QVERIFY(!document.addNode(child, &error));
    QVERIFY(!error.isEmpty());

    SceneNode orphan;
    orphan.id = QStringLiteral("orphan");
    orphan.name = QStringLiteral("Orphan");
    orphan.type = QStringLiteral("Mesh");
    orphan.parentId = QStringLiteral("missing-parent");
    QVERIFY(!document.addNode(orphan, &error));
    QVERIFY(!error.isEmpty());

    SceneNode unnamed;
    unnamed.id = QStringLiteral("unnamed");
    unnamed.type = QStringLiteral("Mesh");
    QVERIFY(!document.addNode(unnamed, &error));
}

void SceneDocumentTests::jsonRoundTripPreservesHierarchyAndTransform()
{
    SceneDocument original;
    SceneNode child;
    child.id = QStringLiteral("animated-character");
    child.name = QStringLiteral("Character");
    child.type = QStringLiteral("Mesh");
    child.parentId = original.nodes().first().id;
    child.transform.position = QVector3D(1.25f, -2.0f, 3.5f);
    child.transform.rotation = QVector3D(10.0f, 20.0f, 30.0f);
    child.transform.scale = QVector3D(1.5f, 2.0f, 0.75f);
    QVERIFY(original.addNode(child));

    SceneDocument restored;
    QString error;
    QVERIFY2(restored.fromJson(original.toJson(), &error), qPrintable(error));
    QCOMPARE(restored.nodes().size(), original.nodes().size());

    const SceneNode* actual = restored.findNode(child.id);
    QVERIFY(actual);
    QCOMPARE(actual->parentId, child.parentId);
    QCOMPARE(actual->transform.position, child.transform.position);
    QCOMPARE(actual->transform.rotation, child.transform.rotation);
    QCOMPARE(actual->transform.scale, child.transform.scale);
}

void SceneDocumentTests::rejectsMissingParent()
{
    SceneDocument source;
    QJsonObject json = source.toJson();
    QJsonArray nodes = json.value(QStringLiteral("nodes")).toArray();
    QJsonObject node = nodes.at(0).toObject();
    node.insert(QStringLiteral("parentId"), QStringLiteral("not-present"));
    nodes.replace(0, node);
    json.insert(QStringLiteral("nodes"), nodes);

    SceneDocument target;
    QString error;
    QVERIFY(!target.fromJson(json, &error));
    QVERIFY(!error.isEmpty());
}

void SceneDocumentTests::rejectsDuplicateIds()
{
    SceneDocument source;
    QJsonObject json = source.toJson();
    QJsonArray nodes = json.value(QStringLiteral("nodes")).toArray();
    QJsonObject duplicate = nodes.at(1).toObject();
    duplicate.insert(QStringLiteral("id"), nodes.at(0).toObject().value(QStringLiteral("id")));
    nodes.replace(1, duplicate);
    json.insert(QStringLiteral("nodes"), nodes);

    SceneDocument target;
    QVERIFY(!target.fromJson(json));
}

void SceneDocumentTests::rejectsSelfParenting()
{
    SceneDocument source;
    QJsonObject json = source.toJson();
    QJsonArray nodes = json.value(QStringLiteral("nodes")).toArray();
    QJsonObject node = nodes.at(0).toObject();
    node.insert(QStringLiteral("parentId"), node.value(QStringLiteral("id")));
    nodes.replace(0, node);
    json.insert(QStringLiteral("nodes"), nodes);

    SceneDocument target;
    QVERIFY(!target.fromJson(json));
}

void SceneDocumentTests::rejectsMultiNodeParentCycle()
{
    SceneDocument source;
    QJsonObject json = source.toJson();
    QJsonArray nodes = json.value(QStringLiteral("nodes")).toArray();

    QJsonObject first = nodes.at(0).toObject();
    QJsonObject second = nodes.at(1).toObject();
    first.insert(QStringLiteral("parentId"), second.value(QStringLiteral("id")));
    second.insert(QStringLiteral("parentId"), first.value(QStringLiteral("id")));
    nodes.replace(0, first);
    nodes.replace(1, second);
    json.insert(QStringLiteral("nodes"), nodes);

    SceneDocument target;
    QVERIFY(!target.fromJson(json));
}

void SceneDocumentTests::failedImportDoesNotModifyDocument()
{
    SceneDocument target;
    const QJsonObject before = target.toJson();

    SceneDocument invalidSource;
    QJsonObject invalid = invalidSource.toJson();
    invalid.insert(QStringLiteral("version"), 999);

    QVERIFY(!target.fromJson(invalid));
    QCOMPARE(target.toJson(), before);
}

void SceneDocumentTests::savesAndLoadsSceneFile()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString filePath = directory.filePath(QStringLiteral("roundtrip.morphscene"));

    SceneDocument original;
    SceneNode child;
    child.id = QStringLiteral("saved-child");
    child.name = QStringLiteral("Saved Child");
    child.type = QStringLiteral("Mesh");
    child.parentId = original.nodes().first().id;
    child.transform.position = QVector3D(4.0f, 5.0f, 6.0f);
    QVERIFY(original.addNode(child));

    QString error;
    QVERIFY2(original.save(filePath, &error), qPrintable(error));

    SceneDocument loaded;
    QVERIFY2(loaded.load(filePath, &error), qPrintable(error));
    QCOMPARE(loaded.toJson(), original.toJson());
}

void SceneDocumentTests::rejectsMalformedJsonFile()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString filePath = directory.filePath(QStringLiteral("broken.morphscene"));

    QFile file(filePath);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write("{ this is not valid JSON"), qint64(24));
    file.close();

    SceneDocument document;
    QVERIFY(!document.load(filePath));
}

QTEST_GUILESS_MAIN(SceneDocumentTests)
#include "SceneDocumentTests.moc"

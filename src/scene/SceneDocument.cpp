#include "SceneDocument.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QUuid>
#include <QSet>
#include <QHash>

namespace MorphCube {
namespace {

QJsonArray vectorToJson(const QVector3D& value)
{
    return QJsonArray{value.x(), value.y(), value.z()};
}

bool vectorFromJson(const QJsonValue& value, QVector3D& result)
{
    if (!value.isArray())
        return false;
    const QJsonArray array = value.toArray();
    if (array.size() != 3 || !array[0].isDouble() ||
        !array[1].isDouble() || !array[2].isDouble())
        return false;
    result = QVector3D(static_cast<float>(array[0].toDouble()),
                       static_cast<float>(array[1].toDouble()),
                       static_cast<float>(array[2].toDouble()));
    return true;
}

void setError(QString* error, const QString& message)
{
    if (error)
        *error = message;
}

} // namespace

SceneDocument::SceneDocument()
{
    clear();
}

void SceneDocument::clear()
{
    nodes_.clear();

    SceneNode camera;
    camera.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    camera.name = "Camera";
    camera.type = "Camera";
    addNode(camera);

    SceneNode light;
    light.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    light.name = "Directional Light";
    light.type = "DirectionalLight";
    addNode(light);

    SceneNode cube;
    cube.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    cube.name = "Cube";
    cube.type = "Mesh";
    cube.transform.position = QVector3D(0.0f, 0.75f, 0.0f);
    addNode(cube);
}

bool SceneDocument::addNode(const SceneNode& node, QString* error)
{
    if (node.id.trimmed().isEmpty()) {
        setError(error, "A scene node must have a non-empty stable ID.");
        return false;
    }
    if (node.name.trimmed().isEmpty() || node.type.trimmed().isEmpty()) {
        setError(error, "A scene node must have a name and a type.");
        return false;
    }
    if (findNode(node.id)) {
        setError(error, QString("Duplicate scene node ID: %1").arg(node.id));
        return false;
    }
    if (!node.parentId.isEmpty() && !findNode(node.parentId)) {
        setError(error, QString("Parent node does not exist: %1").arg(node.parentId));
        return false;
    }
    nodes_.append(node);
    return true;
}

SceneNode* SceneDocument::findNode(const QString& id) noexcept
{
    for (SceneNode& node : nodes_) {
        if (node.id == id)
            return &node;
    }
    return nullptr;
}

const SceneNode* SceneDocument::findNode(const QString& id) const noexcept
{
    for (const SceneNode& node : nodes_) {
        if (node.id == id)
            return &node;
    }
    return nullptr;
}

QJsonObject SceneDocument::toJson() const
{
    QJsonArray nodeArray;
    for (const SceneNode& node : nodes_) {
        QJsonObject transform{
            {"position", vectorToJson(node.transform.position)},
            {"rotation", vectorToJson(node.transform.rotation)},
            {"scale", vectorToJson(node.transform.scale)}
        };
        nodeArray.append(QJsonObject{
            {"id", node.id},
            {"name", node.name},
            {"type", node.type},
            {"parentId", node.parentId},
            {"transform", transform}
        });
    }

    return QJsonObject{
        {"format", "MorphCubeScene"},
        {"version", 1},
        {"nodes", nodeArray}
    };
}

bool SceneDocument::fromJson(const QJsonObject& json, QString* error)
{
    if (json.value("format").toString() != "MorphCubeScene" ||
        json.value("version").toInt(-1) != 1 ||
        !json.value("nodes").isArray()) {
        setError(error, "Unsupported or invalid MorphCube scene file.");
        return false;
    }

    QVector<SceneNode> parsed;
    QSet<QString> ids;
    const QJsonArray array = json.value("nodes").toArray();
    for (const QJsonValue& value : array) {
        if (!value.isObject()) {
            setError(error, "Scene node entry must be an object.");
            return false;
        }
        const QJsonObject object = value.toObject();
        const QJsonObject transform = object.value("transform").toObject();
        SceneNode node;
        node.id = object.value("id").toString();
        node.name = object.value("name").toString();
        node.type = object.value("type").toString();
        node.parentId = object.value("parentId").toString();

        if (node.id.isEmpty() || node.name.isEmpty() || node.type.isEmpty() ||
            ids.contains(node.id) ||
            !vectorFromJson(transform.value("position"), node.transform.position) ||
            !vectorFromJson(transform.value("rotation"), node.transform.rotation) ||
            !vectorFromJson(transform.value("scale"), node.transform.scale)) {
            setError(error, "Scene contains a node with missing or invalid fields.");
            return false;
        }
        ids.insert(node.id);
        parsed.append(node);
    }

    for (const SceneNode& node : parsed) {
        if (!node.parentId.isEmpty() && !ids.contains(node.parentId)) {
            setError(error, QString("Scene references a missing parent: %1").arg(node.parentId));
            return false;
        }
    }

    // Reject self-parenting and longer parent cycles before accepting the document.
    QHash<QString, QString> parentById;
    for (const SceneNode& node : parsed)
        parentById.insert(node.id, node.parentId);

    for (const SceneNode& node : parsed) {
        QSet<QString> visited;
        QString cursor = node.id;
        while (!cursor.isEmpty()) {
            if (visited.contains(cursor)) {
                setError(error, QString("Scene hierarchy contains a parent cycle at node: %1").arg(cursor));
                return false;
            }
            visited.insert(cursor);
            cursor = parentById.value(cursor);
        }
    }

    nodes_ = parsed;
    return true;
}

bool SceneDocument::save(const QString& filePath, QString* error) const
{
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(error, file.errorString());
        return false;
    }
    const QByteArray data = QJsonDocument(toJson()).toJson(QJsonDocument::Indented);
    if (file.write(data) != data.size()) {
        setError(error, file.errorString());
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        setError(error, file.errorString());
        return false;
    }
    return true;
}

bool SceneDocument::load(const QString& filePath, QString* error)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, file.errorString());
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        setError(error, QString("Invalid scene JSON: %1").arg(parseError.errorString()));
        return false;
    }
    return fromJson(document.object(), error);
}

} // namespace MorphCube

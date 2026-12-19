#pragma once

#include <QVector>
#include <QVector3D>
#include <QString>

class QJsonObject;

namespace MorphCube {

struct Transform
{
    QVector3D position{0.0f, 0.0f, 0.0f};
    QVector3D rotation{0.0f, 0.0f, 0.0f};
    QVector3D scale{1.0f, 1.0f, 1.0f};
};

struct SceneNode
{
    QString id;
    QString name;
    QString type;
    QString parentId;
    Transform transform;
};

class SceneDocument final
{
public:
    SceneDocument();

    void clear();
    bool addNode(const SceneNode& node, QString* error = nullptr);
    const QVector<SceneNode>& nodes() const noexcept { return nodes_; }
    SceneNode* findNode(const QString& id) noexcept;
    const SceneNode* findNode(const QString& id) const noexcept;

    QJsonObject toJson() const;
    bool fromJson(const QJsonObject& json, QString* error = nullptr);
    bool save(const QString& filePath, QString* error = nullptr) const;
    bool load(const QString& filePath, QString* error = nullptr);

private:
    QVector<SceneNode> nodes_;
};

} // namespace MorphCube

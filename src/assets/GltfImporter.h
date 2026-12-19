#pragma once

#include <QMatrix4x4>
#include <QString>
#include <QVector>
#include <QVector2D>
#include <QVector3D>
#include <QVector4D>

namespace MorphCube {

struct ImportedMorphTarget
{
    QString name;
    QVector<QVector3D> positionDeltas;
    QVector<QVector3D> normalDeltas;
};

struct ImportedPrimitive
{
    QVector<QVector3D> positions;
    QVector<QVector3D> normals;
    QVector<QVector2D> texCoords;
    QVector<QVector4D> jointIndices;
    QVector<QVector4D> jointWeights;
    QVector<quint32> indices;
    QVector<ImportedMorphTarget> morphTargets;
    QString materialName;
};

struct ImportedMesh
{
    QString name;
    QVector<ImportedPrimitive> primitives;
};

struct ImportedNode
{
    QString name;
    int parentIndex = -1;
    int meshIndex = -1;
    int skinIndex = -1;
    QMatrix4x4 localTransform;
    QVector<float> morphWeights;
};

struct ImportedSkin
{
    QString name;
    QVector<int> jointNodeIndices;
    QVector<QMatrix4x4> inverseBindMatrices;
};

struct ImportedAnimationTrack
{
    int targetNodeIndex = -1;
    int targetPath = -1; // glTF translation, rotation, scale, or morph weights
    int interpolation = 0; // glTF LINEAR, STEP, or CUBICSPLINE
    QVector<float> inputTimes;
    QVector<float> outputValues;
    int outputComponents = 0;
};

struct ImportedAnimation
{
    QString name;
    QVector<ImportedAnimationTrack> tracks;
    float durationSeconds = 0.0f;
};

struct ImportedModel
{
    QString sourcePath;
    QString generator;
    QVector<ImportedMesh> meshes;
    QVector<ImportedNode> nodes;
    QVector<ImportedSkin> skins;
    QVector<ImportedAnimation> animations;
    int materialCount = 0;
    int imageCount = 0;
};

class GltfImporter final
{
public:
    // Reads .gltf/.glb and copies geometry, skin, morph-target and animation
    // data into engine-owned structures. Rendering is handled by a later stage.
    static bool load(const QString& filePath, ImportedModel* model,
                     QString* error = nullptr);
};

} // namespace MorphCube

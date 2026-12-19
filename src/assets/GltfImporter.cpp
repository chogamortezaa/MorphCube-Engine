#include "GltfImporter.h"

#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

#include <QFileInfo>
#include <QFile>

#include <algorithm>
#include <cmath>
#include <limits>

namespace MorphCube {
namespace {

void setError(QString* error, const QString& message)
{
    if (error)
        *error = message;
}

QString cgltfString(const char* value, const QString& fallback)
{
    return value && *value ? QString::fromUtf8(value) : fallback;
}

const cgltf_accessor* findAttribute(const cgltf_primitive& primitive,
                                    cgltf_attribute_type type, int setIndex = 0)
{
    for (cgltf_size i = 0; i < primitive.attributes_count; ++i) {
        const cgltf_attribute& attribute = primitive.attributes[i];
        if (attribute.type == type && attribute.index == setIndex)
            return attribute.data;
    }
    return nullptr;
}

bool unpackFloats(const cgltf_accessor* accessor, QVector<float>& output)
{
    if (!accessor)
        return false;
    const cgltf_size componentCount = cgltf_num_components(accessor->type);
    if (componentCount == 0 || accessor->count >
            std::numeric_limits<cgltf_size>::max() / componentCount)
        return false;

    const cgltf_size count = accessor->count * componentCount;
    output.resize(static_cast<qsizetype>(count));
    if (count == 0)
        return true;
    return cgltf_accessor_unpack_floats(
        accessor, output.data(), count) == count;
}

bool unpackVec2(const cgltf_accessor* accessor, QVector<QVector2D>& output)
{
    if (!accessor || accessor->type != cgltf_type_vec2)
        return false;
    QVector<float> values;
    if (!unpackFloats(accessor, values))
        return false;
    output.reserve(static_cast<qsizetype>(accessor->count));
    for (cgltf_size i = 0; i < accessor->count; ++i) {
        const qsizetype offset = static_cast<qsizetype>(i * 2);
        output.append(QVector2D(values[offset], values[offset + 1]));
    }
    return true;
}

bool unpackVec3(const cgltf_accessor* accessor, QVector<QVector3D>& output)
{
    if (!accessor || accessor->type != cgltf_type_vec3)
        return false;
    QVector<float> values;
    if (!unpackFloats(accessor, values))
        return false;
    output.reserve(static_cast<qsizetype>(accessor->count));
    for (cgltf_size i = 0; i < accessor->count; ++i) {
        const qsizetype offset = static_cast<qsizetype>(i * 3);
        output.append(QVector3D(values[offset], values[offset + 1],
                                values[offset + 2]));
    }
    return true;
}

bool unpackVec4(const cgltf_accessor* accessor, QVector<QVector4D>& output)
{
    if (!accessor || accessor->type != cgltf_type_vec4)
        return false;
    QVector<float> values;
    if (!unpackFloats(accessor, values))
        return false;
    output.reserve(static_cast<qsizetype>(accessor->count));
    for (cgltf_size i = 0; i < accessor->count; ++i) {
        const qsizetype offset = static_cast<qsizetype>(i * 4);
        output.append(QVector4D(values[offset], values[offset + 1],
                                values[offset + 2], values[offset + 3]));
    }
    return true;
}

bool unpackIndices(const cgltf_accessor* accessor, qsizetype vertexCount,
                   QVector<quint32>& output)
{
    if (!accessor) {
        output.reserve(vertexCount);
        for (qsizetype i = 0; i < vertexCount; ++i)
            output.append(static_cast<quint32>(i));
        return true;
    }

    output.resize(static_cast<qsizetype>(accessor->count));
    if (output.isEmpty())
        return true;
    return cgltf_accessor_unpack_indices(
        accessor, output.data(), sizeof(quint32), accessor->count)
        == accessor->count;
}

bool importPrimitive(const cgltf_primitive& source, const cgltf_mesh& mesh,
                     ImportedPrimitive& destination, QString* error)
{
    const cgltf_accessor* positions =
        findAttribute(source, cgltf_attribute_type_position);
    if (!positions || positions->type != cgltf_type_vec3) {
        setError(error, "A mesh primitive has no valid POSITION attribute.");
        return false;
    }
    if (!unpackVec3(positions, destination.positions)) {
        setError(error, "Could not decode mesh vertex positions.");
        return false;
    }

    const cgltf_accessor* normals =
        findAttribute(source, cgltf_attribute_type_normal);
    if (normals && !unpackVec3(normals, destination.normals)) {
        setError(error, "Could not decode mesh normals.");
        return false;
    }

    const cgltf_accessor* texCoords =
        findAttribute(source, cgltf_attribute_type_texcoord);
    if (texCoords && !unpackVec2(texCoords, destination.texCoords)) {
        setError(error, "Could not decode texture coordinates.");
        return false;
    }

    const cgltf_accessor* joints =
        findAttribute(source, cgltf_attribute_type_joints);
    if (joints && !unpackVec4(joints, destination.jointIndices)) {
        setError(error, "Could not decode skin joint indices.");
        return false;
    }

    const cgltf_accessor* weights =
        findAttribute(source, cgltf_attribute_type_weights);
    if (weights && !unpackVec4(weights, destination.jointWeights)) {
        setError(error, "Could not decode skin joint weights.");
        return false;
    }

    if (destination.normals.size() != 0 &&
        destination.normals.size() != destination.positions.size()) {
        setError(error, "Mesh normal count does not match vertex count.");
        return false;
    }
    if (destination.texCoords.size() != 0 &&
        destination.texCoords.size() != destination.positions.size()) {
        setError(error, "Texture coordinate count does not match vertex count.");
        return false;
    }
    if (destination.jointIndices.size() != destination.jointWeights.size() ||
        (destination.jointIndices.size() != 0 &&
         destination.jointIndices.size() != destination.positions.size())) {
        setError(error, "Skin joint indices and weights are inconsistent.");
        return false;
    }

    if (!unpackIndices(source.indices, destination.positions.size(),
                       destination.indices)) {
        setError(error, "Could not decode mesh indices.");
        return false;
    }
    for (quint32 index : destination.indices) {
        if (index >= static_cast<quint32>(destination.positions.size())) {
            setError(error, "Mesh index references a vertex outside the mesh.");
            return false;
        }
    }

    destination.materialName = source.material
        ? cgltfString(source.material->name, QStringLiteral("Material"))
        : QString();

    destination.morphTargets.reserve(static_cast<qsizetype>(source.targets_count));
    for (cgltf_size targetIndex = 0; targetIndex < source.targets_count; ++targetIndex) {
        const cgltf_morph_target& sourceTarget = source.targets[targetIndex];
        ImportedMorphTarget target;
        if (targetIndex < mesh.target_names_count)
            target.name = cgltfString(mesh.target_names[targetIndex],
                                      QStringLiteral("Morph %1").arg(targetIndex));
        else
            target.name = QStringLiteral("Morph %1").arg(targetIndex);

        for (cgltf_size attributeIndex = 0;
             attributeIndex < sourceTarget.attributes_count; ++attributeIndex) {
            const cgltf_attribute& attribute = sourceTarget.attributes[attributeIndex];
            if (attribute.type == cgltf_attribute_type_position) {
                if (!unpackVec3(attribute.data, target.positionDeltas)) {
                    setError(error, "Could not decode morph POSITION deltas.");
                    return false;
                }
            } else if (attribute.type == cgltf_attribute_type_normal) {
                if (!unpackVec3(attribute.data, target.normalDeltas)) {
                    setError(error, "Could not decode morph NORMAL deltas.");
                    return false;
                }
            }
        }
        if ((!target.positionDeltas.isEmpty() &&
             target.positionDeltas.size() != destination.positions.size()) ||
            (!target.normalDeltas.isEmpty() &&
             target.normalDeltas.size() != destination.positions.size())) {
            setError(error, "Morph target vertex count does not match its base mesh.");
            return false;
        }
        destination.morphTargets.append(std::move(target));
    }
    return true;
}

} // namespace

bool GltfImporter::load(const QString& filePath, ImportedModel* model,
                        QString* error)
{
    if (!model) {
        setError(error, "No destination model was provided.");
        return false;
    }
    if (filePath.trimmed().isEmpty()) {
        setError(error, "The model file path is empty.");
        return false;
    }
    const QFileInfo fileInfo(filePath);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        setError(error, "The selected model file does not exist.");
        return false;
    }
    const QString suffix = fileInfo.suffix().toLower();
    if (suffix != QStringLiteral("gltf") && suffix != QStringLiteral("glb")) {
        setError(error, "Only .gltf and .glb files are supported.");
        return false;
    }

    const QByteArray nativePath = QFile::encodeName(fileInfo.absoluteFilePath());
    cgltf_options options{};
    cgltf_data* data = nullptr;
    cgltf_result result = cgltf_parse_file(&options, nativePath.constData(), &data);
    if (result != cgltf_result_success || !data) {
        setError(error, QString("glTF parser failed (error %1).")
                         .arg(static_cast<int>(result)));
        if (data)
            cgltf_free(data);
        return false;
    }

    result = cgltf_load_buffers(&options, data, nativePath.constData());
    if (result != cgltf_result_success) {
        setError(error, QString("Could not load glTF buffers (error %1).")
                         .arg(static_cast<int>(result)));
        cgltf_free(data);
        return false;
    }

    result = cgltf_validate(data);
    if (result != cgltf_result_success) {
        setError(error, QString("glTF validation failed (error %1).")
                         .arg(static_cast<int>(result)));
        cgltf_free(data);
        return false;
    }

    ImportedModel parsed;
    parsed.sourcePath = fileInfo.absoluteFilePath();
    parsed.generator = cgltfString(data->asset.generator, QString());
    parsed.materialCount = static_cast<int>(data->materials_count);
    parsed.imageCount = static_cast<int>(data->images_count);

    parsed.meshes.reserve(static_cast<qsizetype>(data->meshes_count));
    for (cgltf_size meshIndex = 0; meshIndex < data->meshes_count; ++meshIndex) {
        const cgltf_mesh& sourceMesh = data->meshes[meshIndex];
        ImportedMesh mesh;
        mesh.name = cgltfString(sourceMesh.name,
                                QStringLiteral("Mesh %1").arg(meshIndex));
        mesh.primitives.reserve(static_cast<qsizetype>(sourceMesh.primitives_count));
        for (cgltf_size primitiveIndex = 0;
             primitiveIndex < sourceMesh.primitives_count; ++primitiveIndex) {
            const cgltf_primitive& sourcePrimitive =
                sourceMesh.primitives[primitiveIndex];
            if (sourcePrimitive.type != cgltf_primitive_type_triangles) {
                setError(error, "Only triangle-list mesh primitives are currently supported.");
                cgltf_free(data);
                return false;
            }
            ImportedPrimitive primitive;
            if (!importPrimitive(sourcePrimitive, sourceMesh, primitive, error)) {
                cgltf_free(data);
                return false;
            }
            mesh.primitives.append(std::move(primitive));
        }
        parsed.meshes.append(std::move(mesh));
    }

    parsed.nodes.reserve(static_cast<qsizetype>(data->nodes_count));
    for (cgltf_size nodeIndex = 0; nodeIndex < data->nodes_count; ++nodeIndex) {
        const cgltf_node& sourceNode = data->nodes[nodeIndex];
        ImportedNode node;
        node.name = cgltfString(sourceNode.name,
                                QStringLiteral("Node %1").arg(nodeIndex));
        node.parentIndex = sourceNode.parent
            ? static_cast<int>(cgltf_node_index(data, sourceNode.parent)) : -1;
        node.meshIndex = sourceNode.mesh
            ? static_cast<int>(cgltf_mesh_index(data, sourceNode.mesh)) : -1;
        node.skinIndex = sourceNode.skin
            ? static_cast<int>(cgltf_skin_index(data, sourceNode.skin)) : -1;

        cgltf_float matrix[16];
        cgltf_node_transform_local(&sourceNode, matrix);
        node.localTransform = QMatrix4x4(matrix);
        if (sourceNode.weights && sourceNode.weights_count > 0) {
            node.morphWeights.reserve(static_cast<qsizetype>(sourceNode.weights_count));
            for (cgltf_size i = 0; i < sourceNode.weights_count; ++i)
                node.morphWeights.append(sourceNode.weights[i]);
        } else if (sourceNode.mesh && sourceNode.mesh->weights) {
            node.morphWeights.reserve(static_cast<qsizetype>(sourceNode.mesh->weights_count));
            for (cgltf_size i = 0; i < sourceNode.mesh->weights_count; ++i)
                node.morphWeights.append(sourceNode.mesh->weights[i]);
        }
        parsed.nodes.append(std::move(node));
    }

    parsed.skins.reserve(static_cast<qsizetype>(data->skins_count));
    for (cgltf_size skinIndex = 0; skinIndex < data->skins_count; ++skinIndex) {
        const cgltf_skin& sourceSkin = data->skins[skinIndex];
        ImportedSkin skin;
        skin.name = cgltfString(sourceSkin.name,
                                QStringLiteral("Skin %1").arg(skinIndex));
        skin.jointNodeIndices.reserve(static_cast<qsizetype>(sourceSkin.joints_count));
        for (cgltf_size jointIndex = 0;
             jointIndex < sourceSkin.joints_count; ++jointIndex) {
            skin.jointNodeIndices.append(static_cast<int>(
                cgltf_node_index(data, sourceSkin.joints[jointIndex])));
        }

        if (sourceSkin.inverse_bind_matrices) {
            QVector<float> matrices;
            if (!unpackFloats(sourceSkin.inverse_bind_matrices, matrices) ||
                matrices.size() != static_cast<qsizetype>(sourceSkin.joints_count * 16)) {
                setError(error, "Skin inverse bind matrices are invalid.");
                cgltf_free(data);
                return false;
            }
            for (cgltf_size jointIndex = 0;
                 jointIndex < sourceSkin.joints_count; ++jointIndex) {
                skin.inverseBindMatrices.append(
                    QMatrix4x4(matrices.constData() + jointIndex * 16));
            }
        }
        parsed.skins.append(std::move(skin));
    }

    parsed.animations.reserve(static_cast<qsizetype>(data->animations_count));
    for (cgltf_size animationIndex = 0;
         animationIndex < data->animations_count; ++animationIndex) {
        const cgltf_animation& sourceAnimation = data->animations[animationIndex];
        ImportedAnimation animation;
        animation.name = cgltfString(sourceAnimation.name,
                                     QStringLiteral("Animation %1").arg(animationIndex));
        animation.tracks.reserve(static_cast<qsizetype>(sourceAnimation.channels_count));

        for (cgltf_size channelIndex = 0;
             channelIndex < sourceAnimation.channels_count; ++channelIndex) {
            const cgltf_animation_channel& channel =
                sourceAnimation.channels[channelIndex];
            if (!channel.sampler || !channel.sampler->input ||
                !channel.sampler->output || !channel.target_node) {
                setError(error, "Animation channel is missing a sampler or target node.");
                cgltf_free(data);
                return false;
            }

            ImportedAnimationTrack track;
            track.targetNodeIndex = static_cast<int>(
                cgltf_node_index(data, channel.target_node));
            track.targetPath = static_cast<int>(channel.target_path);
            track.interpolation = static_cast<int>(channel.sampler->interpolation);

            if (!unpackFloats(channel.sampler->input, track.inputTimes) ||
                !unpackFloats(channel.sampler->output, track.outputValues)) {
                setError(error, "Could not decode animation sampler data.");
                cgltf_free(data);
                return false;
            }
            track.outputComponents = static_cast<int>(
                cgltf_num_components(channel.sampler->output->type));
            if (track.inputTimes.isEmpty() || track.outputValues.isEmpty()) {
                setError(error, "Animation sampler contains no keyframe data.");
                cgltf_free(data);
                return false;
            }
            for (float time : track.inputTimes) {
                if (!std::isfinite(time) || time < 0.0f) {
                    setError(error, "Animation contains an invalid keyframe time.");
                    cgltf_free(data);
                    return false;
                }
                animation.durationSeconds = qMax(animation.durationSeconds, time);
            }
            animation.tracks.append(std::move(track));
        }
        parsed.animations.append(std::move(animation));
    }

    cgltf_free(data);
    *model = std::move(parsed);
    return true;
}

} // namespace MorphCube

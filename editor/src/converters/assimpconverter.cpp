/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "converters/assimpconverter.h"

#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <bson.h>
#include <log.h>
#include <url.h>
#include <file.h>
#include <uuid.h>

#include "components/actor.h"
#include "components/armature.h"
#include "components/transform.h"
#include "components/skinnedmeshrender.h"
#include "components/meshrender.h"

#include "resources/mesh.h"
#include "resources/material.h"
#include "resources/prefab.h"
#include "resources/pose.h"
#include "resources/animationclip.h"

#include "systems/resourcesystem.h"

#define FORMAT_VERSION 9

int32_t indexOf(const aiBone *item, const BonesList &list) {
    int i = 0;
    for(auto it : list) {
        if(it->mName == item->mName) {
            return i;
        }
        i++;
    }
    return -1;
}

TString pathTo(Object *root, Object *dst) {
    TString result;
    if(root != dst) {
        TString parent = pathTo(root, dst->parent());
        if(!parent.isEmpty()) {
            result += parent + "/";
        }
        result += dst->name();
    }
    return result;
}

void stabilizeUUID(Object *object) {
    TString path = pathTo(nullptr, object);
    Engine::replaceUUID(object, Mathf::hashString(path));

    for(auto it : object->getChildren()) {
        stabilizeUUID(it);
    }
}

AssimpImportSettings::AssimpImportSettings() :
        m_rootActor(nullptr),
        m_rootBone(nullptr),
        m_useScale(false),
        m_scale(1.0f),
        m_colors(true),
        m_normals(true),
        m_animation(true),
        m_filter(Keyframe_Reduction),
        m_positionError(0.5f),
        m_rotationError(0.5f),
        m_scaleError(0.5f) {

    setVersion(FORMAT_VERSION);
}

StringList AssimpImportSettings::typeNames() const {
    return { MetaType::name<Prefab>(), MetaType::name<Mesh>(), MetaType::name<Pose>(), MetaType::name<AnimationClip>() };
}

bool AssimpImportSettings::colors() const {
    return m_colors;
}
void AssimpImportSettings::setColors(bool value) {
    if(m_colors != value) {
        m_colors = value;
        setModified();
    }
}

bool AssimpImportSettings::normals() const {
    return m_normals;
}
void AssimpImportSettings::setNormals(bool value) {
    if(m_normals != value) {
        m_normals = value;
        setModified();
    }
}

bool AssimpImportSettings::animation() const {
    return m_animation;
}
void AssimpImportSettings::setAnimation(bool value) {
    if(m_animation != value) {
        m_animation = value;
        setModified();
    }
}

int AssimpImportSettings::filter() const {
    return m_filter;
}
void AssimpImportSettings::setFilter(int value) {
    if(m_filter != value) {
        m_filter = value;
        setModified();
    }
}

bool AssimpImportSettings::useScale() const {
    return m_useScale;
}
void AssimpImportSettings::setUseScale(bool value) {
    if(m_useScale != value) {
        m_useScale = value;
        setModified();
    }
}

float AssimpImportSettings::customScale() const {
    return m_scale;
}
void AssimpImportSettings::setCustomScale(float value) {
    if(m_scale != value) {
        m_scale = value;
        setModified();
    }
}

float AssimpImportSettings::positionError() const {
    return m_positionError;
}
void AssimpImportSettings::setPositionError(float value) {
    if(m_positionError != value) {
        m_positionError = value;
        setModified();
    }
}

float AssimpImportSettings::rotationError() const {
    return m_rotationError;
}
void AssimpImportSettings::setRotationError(float value) {
    if(m_rotationError != value) {
        m_rotationError = value;
        setModified();
    }
}

float AssimpImportSettings::scaleError() const {
    return m_scaleError;
}
void AssimpImportSettings::setScaleError(float value) {
    if(m_scaleError != value) {
        m_scaleError = value;
        setModified();
    }
}

AssimpConverter::AssimpConverter() {

}

void AssimpConverter::init() {
    AssetConverter::init();

    for(auto &it : suffixes()) {
        AssetConverterSettings::setDefaultImagePath(it, ":/Style/styles/dark/images/prefab.svg");
        AssetConverterSettings::setDocumentIconPath(it, ".editor/documents.png/Prefab");
    }

    AssetConverterSettings::setDefaultImagePath(MetaType::name<AnimationClip>(), ":/Style/styles/dark/images/anim.svg");
    AssetConverterSettings::setDocumentIconPath(MetaType::name<AnimationClip>(), ".editor/documents.png/Animation");

    AssetConverterSettings::setDefaultImagePath(MetaType::name<Pose>(), ":/Style/styles/dark/images/pose.svg");
    AssetConverterSettings::setDocumentIconPath(MetaType::name<Pose>(), ".editor/documents.png/Pose");

    AssetConverterSettings::setDefaultImagePath(MetaType::name<Mesh>(), ":/Style/styles/dark/images/mesh.svg");
    AssetConverterSettings::setDocumentIconPath(MetaType::name<Mesh>(), ".editor/documents.png/Mesh");
}

AssetConverterSettings *AssimpConverter::createSettings() {
    return new AssimpImportSettings();
}

Actor *AssimpConverter::createActor(const AssetConverterSettings *settings, const TString &guid) const {
    Resource *resource = Engine::loadResource<Resource>(guid);
    if(dynamic_cast<Prefab *>(resource) != nullptr) {
        Actor *actor = static_cast<Actor *>(static_cast<Prefab *>(resource)->actor()->clone());

        Object::ObjectList children = actor->getChildren(); // Need to copy a list
        for(auto &it : children) {
            it->blockSerialization(true);
        }
        return actor;
    } else if(dynamic_cast<Mesh *>(resource) != nullptr) {
        Actor *object = Engine::composeActor<MeshRender>("");
        MeshRender *render = object->getComponent<MeshRender>();
        if(render) {
            render->setMesh(static_cast<Mesh *>(resource));
        }
        return object;
    }
    return AssetConverter::createActor(settings, guid);
}

AssetConverter::ReturnCode AssimpConverter::convertFile(AssetConverterSettings *settings) {
    AssimpImportSettings *fbxSettings = static_cast<AssimpImportSettings *>(settings);

    fbxSettings->m_renders.clear();
    fbxSettings->m_bones.clear();
    fbxSettings->m_actors.clear();
    fbxSettings->m_meshes.clear();
    fbxSettings->m_rootActor = nullptr;
    fbxSettings->m_rootBone = nullptr;
    fbxSettings->m_flip = false;

    const aiScene *scene = aiImportFile(fbxSettings->source().data(), aiProcessPreset_TargetRealtime_MaxQuality);
    if(scene) {
        aiMetadata *meta = scene->mMetaData;
        for(uint32_t m = 0; m < meta->mNumProperties; m++) {
            aiMetadataEntry *entry = &meta->mValues[m];
            if(meta->mKeys[m] == aiString("UnitScaleFactor")) {
                if(!fbxSettings->useScale()) {
                    float value = *(reinterpret_cast<float *>(entry->mData)) * 0.01f;
                    fbxSettings->setCustomScale(value);
                }
            } else if(meta->mKeys[m] == aiString("UpAxis")) {
                int32_t value = *(reinterpret_cast<int32_t *>(entry->mData));
                if(value == 2) { // The UpAxis is Z need to switch to Y
                    fbxSettings->m_flip = true;
                }
            }
        }

        // Bone structure
        for(uint32_t m = 0; m < scene->mNumMeshes; m++) {
            aiMesh *mesh = scene->mMeshes[m];
            for(uint32_t b = 0; b < mesh->mNumBones; b++) {
                aiBone *bone = mesh->mBones[b];
                if(indexOf(bone, fbxSettings->m_bones) == -1) {
                    fbxSettings->m_bones.push_back(bone);
                }
            }
        }

        Prefab *prefab = Engine::loadResource<Prefab>(settings->destination());
        if(prefab == nullptr) {
            prefab = Engine::objectCreate<Prefab>(settings->destination());
        }

        uint32_t uuid = settings->info().id;
        if(uuid == 0) {
            uuid = Engine::generateUUID();
            settings->info().id = uuid;
        }

        if(prefab->uuid() != uuid) {
            Engine::replaceUUID(prefab, uuid);
        }

        /// \todo We need to reuse actors if possible
        Actor *root = importObject(scene, scene->mRootNode, fbxSettings, nullptr);

        prefab->setActor(root);

        if(!fbxSettings->m_bones.empty()) {
            importPose(fbxSettings);
        } else {
            if(fbxSettings->m_renders.size() == 1) {
                root = static_cast<Component *>(fbxSettings->m_renders.front())->actor();
                Transform *t = root->transform();
                t->setPosition(Vector3());
                t->setRotation(Vector3());
                t->setScale(Vector3(1.0f));
            }
        }

        if(scene->HasAnimations() && fbxSettings->animation()) {
            importAnimation(scene, fbxSettings);
        }

        aiReleaseImport(scene);

        TString name(root->name());
        root->setName(settings->destination()); // fixes the same name of root in the different files issue
        stabilizeUUID(root);
        root->setName(name);

        return settings->saveBinary(prefab, settings->absoluteDestination());
    }
    return InternalError;
}

Actor *importObjectHelper(const aiScene *scene, const aiNode *element, const aiMatrix4x4 &p, Actor *parent, AssimpImportSettings *fbxSettings) {
    TString name = element->mName.C_Str();

    if(name.contains("$")) {
        for(uint32_t c = 0; c < element->mNumChildren; c++) {
            importObjectHelper(scene, element->mChildren[c], p * element->mTransformation, parent, fbxSettings);
        }
    } else {
        uint32_t lod = 0;
        StringList pair = name.split("_lod");
        if(pair.size() == 2) {
            name = pair.front();
            lod = pair.back().toInt();
        }

        Actor *actor = nullptr;
        Transform *transform = nullptr;

        auto it = fbxSettings->m_actors.find(name);
        if(it != fbxSettings->m_actors.end()) {
            actor = it->second;
            transform = actor->transform();
        } else {
            actor = Engine::objectCreate<Actor>(name, parent);
            transform = static_cast<Transform *>(actor->addComponent("Transform"));

            fbxSettings->m_actors[name] = actor;
        }

        if(fbxSettings->m_rootActor == nullptr) {
            fbxSettings->m_rootActor = actor;
        }

        if(fbxSettings->m_rootBone == nullptr) {
            for(auto it : fbxSettings->m_bones) {
                if(it->mName == element->mName) {
                    fbxSettings->m_rootBone = parent;
                    break;
                }
            }
        }

        aiMatrix4x4 t = p * element->mTransformation;

        aiVector3D scale, euler, position;
        t.Decompose(scale, euler, position);

        Vector3 pos = Vector3(position.x, position.y, position.z) * fbxSettings->customScale();
        if(fbxSettings->m_flip) {
            pos = Vector3(-pos.x, pos.z, pos.y);
        }

        transform->setPosition(pos);
        transform->setRotation(Vector3(euler.x, euler.y, euler.z) * RAD2DEG);
        transform->setScale(Vector3(scale.x, scale.y, scale.z));

        Mesh *result = AssimpConverter::importMesh(scene, element, fbxSettings, actor, lod);
        if(result && lod == 0) {
            MeshRender *render = nullptr;
            if(!result->weights().empty()) {
                render = static_cast<SkinnedMeshRender *>(actor->addComponent("SkinnedMeshRender"));
            } else {
                render = static_cast<MeshRender *>(actor->addComponent("MeshRender"));
            }
            render->setMesh(result);
            fbxSettings->m_renders.push_back(render);
        }

        for(uint32_t c = 0; c < element->mNumChildren; c++) {
            aiMatrix4x4 m;
            importObjectHelper(scene, element->mChildren[c], m, actor, fbxSettings);
        }

        return actor;
    }
    return nullptr;
}

Actor *AssimpConverter::importObject(const aiScene *scene, const aiNode *element, AssimpImportSettings *fbxSettings, Actor *parent) {
    aiMatrix4x4 m;
    return importObjectHelper(scene, element, m, parent, fbxSettings);
}

Mesh *AssimpConverter::importMesh(const aiScene *scene, const aiNode *element, AssimpImportSettings *fbxSettings, Actor *actor, int32_t lod) {
    if(element->mNumMeshes) {
        uint32_t hash = 16;
        for(uint32_t index = 0; index < element->mNumMeshes; index++) {
            Mathf::hashCombine(hash, element->mMeshes[index]);
        }

        auto it = fbxSettings->m_meshes.find(hash);
        if(it != fbxSettings->m_meshes.end()) {
            return it->second;
        }

        size_t total_v = 0;
        size_t total_i = 0;

        size_t count_v = 0;
        size_t count_i = 0;

        ResourceSystem::ResourceInfo info = fbxSettings->subItem(actor->name(), MetaType::name<Mesh>());
        if(lod > 0) {
            info.uuid = AssimpImportSettings::fixUuid(info.uuid, info.type, lod);
        }

        Mesh *mesh = nullptr;
        for(uint32_t index = 0; index < element->mNumMeshes; index++) {
            const aiMesh *item = scene->mMeshes[element->mMeshes[index]];

            if(mesh == nullptr) {
                mesh = Engine::loadResource<Mesh>(info.uuid);
                if(mesh == nullptr) {
                    mesh = static_cast<Mesh *>(Engine::objectCreate(MetaType::name<Mesh>(), info.uuid, nullptr, info.id));
                }
            }

            count_v += item->mNumVertices;
            count_i += static_cast<uint32_t>(item->mNumFaces * 3);
        }

        if(mesh == nullptr) {
            return mesh;
        }
        IndexVector &indices = mesh->indices();
        indices.resize(count_i);

        Vector3Vector &vertices = mesh->vertices();
        vertices.resize(count_v);

        Vector4Vector &colors = mesh->colors();
        colors.resize(count_v, Vector4(1.0f));

        Vector2Vector &uv0 = mesh->uv0();
        uv0.resize(count_v);

        Vector3Vector &normals = mesh->normals();
        normals.resize(count_v);

        Vector3Vector &tangents = mesh->tangents();
        tangents.resize(count_v);

        int32_t index = 0;
        for(uint32_t m = 0; m < element->mNumMeshes; m++) {
            const aiMesh *item = scene->mMeshes[element->mMeshes[m]];
            if(item->mPrimitiveTypes != aiPrimitiveType_TRIANGLE) {
                continue;
            }

            // Export
            Matrix4 mov;
            Matrix3 rot;
            if(item->HasBones()) {
                Transform *t = actor->transform();
                rot = t->worldQuaternion().toMatrix();
                mov = t->worldTransform();
            }

            uint32_t vertexCount = item->mNumVertices;

            float scl = fbxSettings->customScale();
            for(uint32_t v = 0; v < vertexCount; v++) {
                Vector3 pos(item->mVertices[v].x * scl, item->mVertices[v].y * scl, item->mVertices[v].z * scl);
                if(fbxSettings->m_flip) {
                    pos = Vector3(-pos.x, pos.z, pos.y);
                }
                vertices[total_v + v] = mov * pos;
            }

            if(item->HasVertexColors(0)) {
                memcpy(reinterpret_cast<void*>(&colors[total_v]), item->mColors[0], sizeof(Vector4) * vertexCount);
            }

            if(item->HasTextureCoords(0)) {
                aiVector3D *uv = item->mTextureCoords[0];
                for(uint32_t u = 0; u < vertexCount; u++) {
                    uv0[total_v + u] = Vector2(uv[u].x, uv[u].y);
                }
            } else {
                aWarning() << "No uv exist";
            }

            if(item->HasNormals()) {
                for(uint32_t n = 0; n < vertexCount; n++) {
                    Vector3 norm(fbxSettings->m_flip ? Vector3(-(item->mNormals[n].x), item->mNormals[n].z, item->mNormals[n].y) :
                                                       Vector3(  item->mNormals[n].x,  item->mNormals[n].y, item->mNormals[n].z));

                    normals[total_v + n] = rot * norm;
                }
            } else {
                aWarning() << "No normals exist";
            }

            if(item->HasTangentsAndBitangents()) {
                for(uint32_t t = 0; t < vertexCount; t++) {
                    Vector3 tan(fbxSettings->m_flip ? Vector3(-(item->mTangents[t].x), item->mTangents[t].z, item->mTangents[t].y) :
                                                      Vector3(  item->mTangents[t].x,  item->mTangents[t].y, item->mTangents[t].z));

                    tangents[total_v + t] = rot * tan;
                }
            } else {
                aWarning() << "No tangents exist";
            }

            if(item->mNumAnimMeshes > 0) {
                for(uint32_t a = 0; a < item->mNumAnimMeshes; a++) {
                    const aiAnimMesh *animMesh = item->mAnimMeshes[a];
                    if(animMesh == nullptr) {
                        continue;
                    }

                    TString shapeName(animMesh->mName.C_Str());
                    if(shapeName.isEmpty()) {
                        shapeName = TString("BlendShape") + TString::number((int)a);
                    }

                    IndexVector frameIndices;
                    Vector3Vector frameVertices;
                    Vector3Vector frameNormals;
                    Vector3Vector frameTangents;

                    frameIndices.reserve(vertexCount);
                    frameVertices.reserve(vertexCount);
                    if(animMesh->HasNormals()) {
                        frameNormals.reserve(vertexCount);
                    }
                    if(animMesh->HasTangentsAndBitangents()) {
                        frameTangents.reserve(vertexCount);
                    }

                    for(uint32_t v = 0; v < vertexCount; v++) {
                        bool hasDelta = false;
                        Vector3 vertexDelta(0.0f);
                        Vector3 normalDelta(0.0f);
                        Vector3 tangentDelta(0.0f);

                        if(animMesh->HasPositions()) {
                            Vector3 targetPos(animMesh->mVertices[v].x * scl,
                                              animMesh->mVertices[v].y * scl,
                                              animMesh->mVertices[v].z * scl);
                            if(fbxSettings->m_flip) {
                                targetPos = Vector3(-targetPos.x, targetPos.z, targetPos.y);
                            }
                            targetPos = mov * targetPos;
                            vertexDelta = targetPos - vertices[total_v + v];
                            if(vertexDelta != Vector3(0.0f)) {
                                hasDelta = true;
                            }
                        }

                        if(animMesh->HasNormals()) {
                            Vector3 targetNormal(fbxSettings->m_flip ? Vector3(-(animMesh->mNormals[v].x), animMesh->mNormals[v].z, animMesh->mNormals[v].y) :
                                                               Vector3(  animMesh->mNormals[v].x,  animMesh->mNormals[v].y, animMesh->mNormals[v].z));
                            targetNormal = rot * targetNormal;
                            normalDelta = targetNormal - normals[total_v + v];
                            if(normalDelta != Vector3(0.0f)) {
                                hasDelta = true;
                            }
                        }

                        if(animMesh->HasTangentsAndBitangents()) {
                            Vector3 targetTangent(fbxSettings->m_flip ? Vector3(-(animMesh->mTangents[v].x), animMesh->mTangents[v].z, animMesh->mTangents[v].y) :
                                                                 Vector3(  animMesh->mTangents[v].x,  animMesh->mTangents[v].y, animMesh->mTangents[v].z));
                            targetTangent = rot * targetTangent;
                            tangentDelta = targetTangent - tangents[total_v + v];
                            if(tangentDelta != Vector3(0.0f)) {
                                hasDelta = true;
                            }
                        }

                        if(hasDelta) {
                            frameIndices.push_back(total_v + v);
                            frameVertices.push_back(vertexDelta);
                            if(animMesh->HasNormals()) {
                                frameNormals.push_back(normalDelta);
                            }
                            if(animMesh->HasTangentsAndBitangents()) {
                                frameTangents.push_back(tangentDelta);
                            }
                        }
                    }

                    if(!frameIndices.empty()) {
                        float frameWeight = animMesh->mWeight > 0.0f ? animMesh->mWeight : 1.0f;
                        mesh->addBlendShapeFrame(shapeName, frameWeight, frameIndices, frameVertices, frameNormals, frameTangents);
                    }
                }
            }

            uint32_t indexCount = static_cast<uint32_t>(item->mNumFaces * 3);
            for(uint32_t i = 0; i < item->mNumFaces; i++) {
                aiFace *face = &item->mFaces[i];

                size_t v_index = total_i + i * 3;

                indices[v_index+0] = total_v + face->mIndices[0];
                indices[v_index+1] = total_v + face->mIndices[1];
                indices[v_index+2] = total_v + face->mIndices[2];
            }

            if(item->HasBones()) {
                Vector4Vector &weights = mesh->weights();
                Vector4Vector &bones = mesh->bones();

                weights.resize(total_v + vertexCount);
                bones.resize(total_v + vertexCount);

                memset(reinterpret_cast<void*>(&weights[total_v]), 0, sizeof(Vector4) * vertexCount);
                memset(reinterpret_cast<void*>(&bones[total_v]), 0, sizeof(Vector4) * vertexCount);

                for(uint32_t b = 0; b < item->mNumBones; b++) {
                    aiBone *bone = item->mBones[b];
                    int32_t index = indexOf(bone, fbxSettings->m_bones);
                    for(uint32_t w = 0; w < bone->mNumWeights; w++) {
                        aiVertexWeight *weight = &bone->mWeights[w];

                        uint8_t a;
                        for(a = 0; a < 4; a++) {
                            if(weights[total_v + weight->mVertexId].v[a] <= 0.0f) {
                                break;
                            }
                        }
                        if(a < 4) {
                            weights[total_v + weight->mVertexId].v[a] = weight->mWeight;
                            bones[total_v + weight->mVertexId].v[a] = index;
                        }
                    }
                }
            }

            if(indexCount > 0) {
                mesh->setSubMesh(total_i, index);
                mesh->setDefaultMaterial(Engine::loadResource<Material>(".engine/DefaultMesh.shader"), index);
            }

            total_v += vertexCount;
            total_i += indexCount;
            index++;
        }

        Url dst(fbxSettings->absoluteDestination());

        AssetConverter::ReturnCode result = fbxSettings->saveBinary(mesh, dst.absoluteDir() + "/" + info.uuid);
        if(result == AssetConverter::Success) {
            info.id = mesh->uuid();
            TString name(actor->name());
            if(lod > 0) {
                name += TString("_lod%1").arg(TString::number(lod));
            }
            fbxSettings->setSubItem(name, info, lod);
        }

        fbxSettings->m_meshes[hash] = mesh;

        return mesh;
    }
    return nullptr;
}

static bool compare(const AnimationTrack &left, const AnimationTrack &right) {
    return right.path() < left.path();
}

void optimizeVectorTrack(AnimationTrack &track, float threshold) {
    AnimationCurve &curve = track.curve();
    for(uint32_t i = 1; i < curve.m_keys.size() - 1; i++) {
        auto &v0 = curve.m_keys[i - 1].m_value;
        auto &v1 = curve.m_keys[i].m_value;
        auto &v2 = curve.m_keys[i + 1].m_value;

        Vector3 k0(v0[0], v0[1], v0[2]);
        Vector3 k1(v1[0], v1[1], v1[2]);
        Vector3 k2(v2[0], v2[1], v2[2]);

        Vector3 pd = (k2 - k0);
        float d0 = pd.dot(k0);
        float d1 = pd.dot(k1);
        float d2 = pd.dot(k2);
        if (d1 < d0 || d1 > d2) {
            continue;
        }

        float d = Mathf::distanceToSegment<Vector3>(k0, k2, k1);
        if(d > pd.length() * threshold) {
            continue;
        }

        curve.m_keys.erase(curve.m_keys.begin() + i);

        i--;
    }
}

void optimizeQuaternionTrack(AnimationTrack &track, float threshold) {
    AnimationCurve &curve = track.curve();
    for(uint32_t i = 1; i < curve.m_keys.size() - 1; i++) {
        auto &val0= curve.m_keys[i - 1].m_value;
        auto &val1 = curve.m_keys[i].m_value;
        auto &val2 = curve.m_keys[i + 1].m_value;

        Quaternion k0(val0[0], val0[1], val0[2], val0[3]);
        Quaternion k1(val1[0], val1[1], val1[2], val1[3]);
        Quaternion k2(val2[0], val2[1], val2[2], val2[3]);

        if(k0.equal(k2) && !k0.equal(k1)) {
            continue;
        }

        Quaternion r1(k0.inverse() * k1);
        Quaternion r0(k0.inverse() * k2);

        r1.normalize();
        r0.normalize();

        Vector3 v0, v1;
        float a0, a1;

        r0.axisAngle(v0, a0);
        r1.axisAngle(v1, a1);

        if(abs(a0) > threshold) {
            continue;
        }

        if(v1.dot(v0) < 0) {
            v0 = -v0;
            a0 = -a0;
        }

        v0.normalize();
        v1.normalize();

        float err01 = acos(v1.dot(v0)) / PI;
        if (err01 > threshold) { // Not the same axis
            continue;
        }

        if(a1 * a0 < 0) { // Not the same direction
            continue;
        }

        float tr = a1 / a0;
        if (tr < 0 || tr > 1) { // Rotating too much or too less
            continue;
        }

        curve.m_keys.erase(curve.m_keys.begin() + i);

        i--;
    }
}

void AssimpConverter::importAnimation(const aiScene *scene, AssimpImportSettings *fbxSettings) {
    for(uint32_t a = 0; a < scene->mNumAnimations; a++) {
        aiAnimation *animation = scene->mAnimations[a];

        ResourceSystem::ResourceInfo info = fbxSettings->subItem(animation->mName.C_Str(), MetaType::name<AnimationClip>());
        AnimationClip *clip = Engine::loadResource<AnimationClip>(info.uuid);
        if(clip == nullptr) {
            clip = static_cast<AnimationClip *>(Engine::objectCreate(MetaType::name<AnimationClip>(), info.uuid, nullptr, info.id));
        }

        clip->tracks().clear();

        double animRate = (animation->mTicksPerSecond > 0) ? animation->mTicksPerSecond : 1;

        for(uint32_t c = 0; c < animation->mNumChannels; c++) {
            aiNodeAnim *channel = animation->mChannels[c];
            auto it = fbxSettings->m_actors.find(channel->mNodeName.C_Str());

            if(it != fbxSettings->m_actors.end()) {
                Actor *actor = it->second;
                TString path = pathTo(fbxSettings->m_rootActor, actor->transform());

                if(channel->mNumPositionKeys > 1) {
                    AnimationTrack track;

                    track.setPath(path);
                    track.setProperty("position");

                    uint32_t duration = uint32_t((channel->mPositionKeys[channel->mNumPositionKeys - 1].mTime / animRate) * 1000);
                    track.setDuration(duration);

                    AnimationCurve &curve = track.curve();

                    for(uint32_t k = 0; k < channel->mNumPositionKeys; k++) {
                        aiVectorKey *key = &channel->mPositionKeys[k];

                        AnimationCurve::KeyFrame frame;

                        uint32_t time = uint32_t((key->mTime / animRate) * 1000);
                        frame.m_position = (float)time / (float)duration; // Normalized time
                        frame.m_type = AnimationCurve::KeyFrame::Linear;

                        Vector3 pos = Vector3(key->mValue.x, key->mValue.y, key->mValue.z) * fbxSettings->customScale();
                        if(fbxSettings->m_flip) {
                            pos = Vector3(-pos.x, pos.z, pos.y);
                        }

                        frame.m_value = { pos.x, pos.y, pos.z };

                        curve.m_keys.push_back(frame);
                    }

                    if(fbxSettings->filter()) {
                        optimizeVectorTrack(track, fbxSettings->positionError());
                    }

                    clip->addAnimationTrack(track);
                }

                if(channel->mNumRotationKeys > 1) {
                    AnimationTrack track;

                    track.setPath(path);
                    track.setProperty("quaternion");

                    uint32_t duration = uint32_t((channel->mRotationKeys[channel->mNumRotationKeys - 1].mTime / animRate) * 1000);
                    track.setDuration(duration);

                    AnimationCurve &curve = track.curve();

                    for(uint32_t k = 0; k < channel->mNumRotationKeys; k++) {
                        aiQuatKey *key = &channel->mRotationKeys[k];

                        AnimationCurve::KeyFrame frame;

                        uint32_t time = uint32_t((key->mTime / animRate) * 1000);
                        frame.m_position = (float)time / (float)duration; // Normalized time
                        duration = MAX(duration, frame.m_position);
                        frame.m_type = AnimationCurve::KeyFrame::Linear;
                        frame.m_value = { key->mValue.x, key->mValue.y, key->mValue.z, key->mValue.w };

                        curve.m_keys.push_back(frame);
                    }

                    if(fbxSettings->filter()) {
                        optimizeQuaternionTrack(track, fbxSettings->rotationError());
                    }

                    clip->addAnimationTrack(track);
                }

                if(channel->mNumScalingKeys > 1) {
                    AnimationTrack track;

                    track.setPath(path);
                    track.setProperty("scale");

                    uint32_t duration = uint32_t((channel->mScalingKeys[channel->mNumScalingKeys - 1].mTime / animRate) * 1000);
                    track.setDuration(duration);

                    AnimationCurve &curve = track.curve();

                    for(uint32_t k = 0; k < channel->mNumScalingKeys; k++) {
                        aiVectorKey *key = &channel->mScalingKeys[k];

                        AnimationCurve::KeyFrame frame;

                        uint32_t time = uint32_t((key->mTime / animRate) * 1000);
                        frame.m_position = (float)time / (float)duration; // Normalized time
                        duration = MAX(duration, frame.m_position);
                        frame.m_type = AnimationCurve::KeyFrame::Linear;
                        frame.m_value = { key->mValue.x, key->mValue.y, key->mValue.z };

                        curve.m_keys.push_back(frame);
                    }

                    if(fbxSettings->filter()) {
                        optimizeVectorTrack(track, fbxSettings->scaleError());
                    }

                    clip->addAnimationTrack(track);
                }
            }
        }

        std::sort(clip->tracks().begin(), clip->tracks().end(), compare);

        Url dst(fbxSettings->absoluteDestination());

        AssetConverter::ReturnCode result = fbxSettings->saveBinary(clip, dst.absoluteDir() + "/" + info.uuid);
        if(result == AssetConverter::Success) {
            info.id = clip->uuid();
            fbxSettings->setSubItem(animation->mName.C_Str(), info, 0);
        }
    }
}

void AssimpConverter::importPose(AssimpImportSettings *fbxSettings) {
    TString poseName("Pose");

    ResourceSystem::ResourceInfo info = fbxSettings->subItem(poseName, MetaType::name<Pose>());
    Pose *pose = Engine::loadResource<Pose>(info.uuid);
    if(pose == nullptr) {
        pose = static_cast<Pose *>(Engine::objectCreate(MetaType::name<Pose>(), info.uuid, nullptr, info.id));
    }

    pose->clear();

    for(auto it : fbxSettings->m_bones) {
        aiVector3D scl, rot, pos;
        it->mOffsetMatrix.Decompose(scl, rot, pos);

        Bone b;
        b.setPosition(Vector3(pos.x, pos.y, pos.z) * fbxSettings->customScale());
        b.setRotation(Vector3(rot.x, rot.y, rot.z) * RAD2DEG);
        b.setScale(Vector3(scl.x, scl.y, scl.z));

        auto result = fbxSettings->m_actors.find(it->mName.C_Str());
        if(result != fbxSettings->m_actors.end()) {
            b.setName(result->second->name());
        } else {
            aWarning() << "Unable to find the bone:" << it->mName.C_Str();
        }

        pose->addBone(b);
    }

    Url dst(fbxSettings->absoluteDestination());

    AssetConverter::ReturnCode result = fbxSettings->saveBinary(pose, dst.absoluteDir() + "/" + info.uuid);
    if(result == AssetConverter::Success) {
        info.id = pose->uuid();
        fbxSettings->setSubItem(poseName, info, 0);
    }

    if(fbxSettings->m_rootBone) {
        Armature *armature = static_cast<Armature *>(fbxSettings->m_rootBone->addComponent("Armature"));
        armature->setBindPose(pose);

        for(auto r : fbxSettings->m_renders) {
            SkinnedMeshRender *render = dynamic_cast<SkinnedMeshRender *>(r);
            if(render) {
                render->setArmature(armature);
            }
        }
    }
}

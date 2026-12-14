#include "spineconverter.h"

#include <url.h>
#include <json.h>
#include <file.h>

#include <components/actor.h>
#include <components/transform.h>
#include <components/spriterender.h>
#include <components/skinnedspriterender.h>

#include <resources/mesh.h>
#include <resources/sprite.h>
#include <resources/prefab.h>
#include <resources/material.h>
#include <resources/pose.h>

#include <editor/projectsettings.h>
#include <editor/assetmanager.h>

#define FORMAT_VERSION 2

enum class SkinTypes {
    Region = 0,
    Mesh,
    LinkedMesh,
    BoundingBox,
    Path,
    Point,
    Clipping
};

SpineConverterSettings::SpineConverterSettings() :
        m_rootBone(nullptr),
        m_scale(1.0f) {
    setVersion(FORMAT_VERSION);
}

StringList SpineConverterSettings::typeNames() const {
    return { MetaType::name<Prefab>() };
}

float SpineConverterSettings::customScale() const {
    return m_scale;
}
void SpineConverterSettings::setCustomScale(float value) {
    if(m_scale != value) {
        m_scale = value;
        setModified();
    }
}

void SpineConverter::init() {
    AssetConverter::init();

    for(auto &it : suffixes()) {
        AssetConverterSettings::setDefaultImagePath(it, ":/Style/images/spine.svg");
        AssetConverterSettings::setDocumentIconPath(it, ".editor/documents.png/Spine");
    }
}

AssetConverter::ReturnCode SpineConverter::convertFile(AssetConverterSettings *settings) {
    SpineConverterSettings *spineSettings = static_cast<SpineConverterSettings *>(settings);

    File file(settings->source());
    if(file.open(File::Read)) {
        Variant spine = Json::load(file.readAll());
        file.close();

        VariantMap sections = spine.toMap();

        // Bones section
        auto it = sections.find(gBones);
        if(it != sections.end()) {
            spineSettings->m_rootBone = importBones(it->second.value<VariantList>(), spineSettings);
        }

        // Slots section
        it = sections.find(gSlots);
        if(it != sections.end()) {
            importSlots(it->second.value<VariantList>(), spineSettings);
        }

        // Skins section
        it = sections.find(gSkins);
        if(it != sections.end()) {
            importSkins(it->second.value<VariantList>(), spineSettings);
        }

        // Animations section
        it = sections.find(gAnimations);
        if(it != sections.end()) {
            importAnimations(it->second.value<VariantMap>(), spineSettings);
        }

        /// \todo Constraints section
        /// \todo Events section

        if(spineSettings->m_rootBone) {
            TString name(spineSettings->m_rootBone->name());
            spineSettings->m_rootBone->setName(settings->destination());
            stabilizeUUID(spineSettings->m_rootBone);
            spineSettings->m_rootBone->setName(name);

            Prefab *prefab = Engine::loadResource<Prefab>(settings->destination());
            if(prefab == nullptr) {
                prefab = Engine::objectCreate<Prefab>(settings->destination());
            }
            prefab->setActor(spineSettings->m_rootBone);

            uint32_t uuid = settings->info().id;
            if(uuid == 0) {
                uuid = Engine::generateUUID();
                settings->info().id = uuid;
            }

            if(prefab->uuid() != uuid) {
                Engine::replaceUUID(prefab, uuid);
            }

            return settings->saveBinary(prefab, settings->absoluteDestination());
        }
    }

    return InternalError;
}

Actor *SpineConverter::importBones(const VariantList &bones, SpineConverterSettings *settings) {
    Actor *result = nullptr;

    for(auto &bone : bones) {
        VariantMap fields = bone.value<VariantMap>();

        Actor *parent = nullptr;
        TString parentField = fields[gParent].toString();
        TString name = fields[gName].toString();

        if(!parentField.isEmpty()) {
            for(auto it : settings->m_bones) {
                if(it->name() == parentField) {
                    parent = it;
                    break;
                }
            }
        }

        Actor *actor = Engine::objectCreate<Actor>(name, parent);
        actor->addComponent(gTransform);

        Transform *t = actor->transform();

        if(parentField.isEmpty()) {
            result = actor;
        }

        Vector3 pos;
        auto it = fields.find(gX);
        if(it != fields.end()) {
            pos.x = it->second.toFloat();
        }
        it = fields.find(gY);
        if(it != fields.end()) {
            pos.y = it->second.toFloat();
        }
        t->setPosition(pos * settings->customScale());

        Vector3 rot;
        it = fields.find(gRotation);
        if(it != fields.end()) {
            rot.z = it->second.toFloat();
        }
        t->setRotation(rot);

        Vector3 scl(1.0f);
        it = fields.find(gScaleX);
        if(it != fields.end()) {
            scl.x = it->second.toFloat();
        }
        it = fields.find(gScaleY);
        if(it != fields.end()) {
            scl.y = it->second.toFloat();
        }
        t->setScale(scl);

        settings->m_bones.push_back(actor);
    }

    return result;
}

void SpineConverter::importSlots(const VariantList &list, SpineConverterSettings *settings) {
    uint32_t layer = 0;
    for(auto &slot : list) {
        VariantMap slotFields = slot.value<VariantMap>();

        Slot currentSlot;
        currentSlot.layer = layer;

        auto it = slotFields.find(gBone);
        if(it != slotFields.end()) {
            currentSlot.bone = it->second.toString();
        }

        TString key;

        it = slotFields.find(gName);
        if(it != slotFields.end()) {
            key = it->second.toString();
        }

        it = slotFields.find(gColor);
        if(it != slotFields.end()) {
            currentSlot.color = it->second.toString();
        }

        it = slotFields.find(gAttachment);
        if(it != slotFields.end()) {
            currentSlot.item = it->second.toString();
        }

        /// \todo: color blending

        settings->m_slots[key] = currentSlot;

        layer++;
    }
}

void SpineConverter::importSkins(const VariantList &list, SpineConverterSettings *settings) {
    for(auto &skin : list) {
        VariantMap skinFields = skin.value<VariantMap>();

        auto skinIt = skinFields.find(gAttachments);
        if(skinIt != skinFields.end()) {
            importAtlas(settings);

            Url dst(settings->absoluteDestination());

            for(auto &slotIt : skinIt->second.value<VariantMap>()) {
                Slot &slot = settings->m_slots[slotIt.first];

                Actor *bone = nullptr;
                for(auto boneIt : settings->m_bones) {
                    if(boneIt->name() == slot.bone) {
                        bone = boneIt;
                        break;
                    }
                }

                Actor *slotActor = Engine::composeActor<Transform>(slotIt.first, bone);

                for(auto &attachmentIt : slotIt.second.value<VariantMap>()) {
                    TString attachmentName = attachmentIt.first;

                    VariantMap attachmentFields = attachmentIt.second.value<VariantMap>();

                    SkinTypes type = SkinTypes::Region;

                    auto it = attachmentFields.find(gType);
                    if(it != attachmentFields.end()) {
                        static const std::map<TString, SkinTypes> typeMap = {
                            {"region", SkinTypes::Region},
                            {"mesh", SkinTypes::Mesh},
                            {"linkedmesh", SkinTypes::LinkedMesh},
                            {"boundingbox", SkinTypes::BoundingBox},
                            {"path", SkinTypes::Path},
                            {"point", SkinTypes::Point},
                            {"clipping", SkinTypes::Clipping},
                        };

                        auto typeInt = typeMap.find(it->second.toString());
                        if(typeInt != typeMap.end()) {
                            type = typeInt->second;
                        }
                    }

                    it = attachmentFields.find(gPath);
                    if(it != attachmentFields.end()) {
                        attachmentName = it->second.toString();
                    }

                    ResourceSystem::ResourceInfo resSprite = settings->subItem(attachmentName, MetaType::name<Sprite>());
                    Sprite *sprite = Engine::loadResource<Sprite>(resSprite.uuid);
                    if(sprite == nullptr) {
                        sprite = Engine::objectCreate<Sprite>(resSprite.uuid);
                    }

                    sprite->setMode(Sprite::Complex);
                    sprite->setTexture(Engine::loadResource<Texture>(settings->m_texture));
                    Mesh *mesh = sprite->mesh();
                    mesh->clearBlendShapes();

                    Pose *pose = nullptr;
                    switch(type) {
                        case SkinTypes::Region: {
                            importRegion(attachmentFields, attachmentName, slotActor->transform(), mesh, settings);
                        } break;
                        case SkinTypes::Mesh: {
                            pose = importMesh(attachmentFields, attachmentName, slotActor->transform(), mesh, settings);
                        } break;
                        default: break;
                    }

                    if(!mesh->vertices().empty()) {
                        mesh->setColors(Vector4Vector(mesh->vertices().size(), Vector4(1.0f)));
                        mesh->recalcBounds();
                    }

                    AssetConverter::ReturnCode result = settings->saveBinary(sprite, dst.absoluteDir() + "/" + resSprite.uuid);
                    if(result == AssetConverter::Success) {
                        resSprite.id = sprite->uuid();
                        settings->setSubItem(attachmentName, resSprite, 0);
                    }

                    settings->m_atlasItems[attachmentName].sprite = sprite;

                    if(slot.render == nullptr) {
                        if(!mesh->weights().empty()) {
                            SkinnedSpriteRender *skinned = static_cast<SkinnedSpriteRender *>(slotActor->addComponent("SkinnedSpriteRender"));
                            if(pose) {
                                Actor *parentActor = dynamic_cast<Actor *>(slotActor->parent());
                                if(parentActor) {
                                    Armature *armature = static_cast<Armature *>(parentActor->addComponent("Armature"));
                                    armature->setBindPose(pose);
                                    skinned->setArmature(armature);
                                }
                            }

                            slot.render = skinned;
                        } else {
                            slot.render = static_cast<SpriteRender *>(slotActor->addComponent("SpriteRender"));
                        }
                        slot.render->setMaterial(Engine::loadResource<Material>(".engine/DefaultSprite.shader"));
                    }

                    if(slot.render && slot.render->sprite() == nullptr) {
                        bool isSetupPoseAttachment = !slot.item.isEmpty() && (attachmentIt.first == slot.item || attachmentName == slot.item);
                        if(isSetupPoseAttachment) {
                            slot.render->setSprite(sprite);
                            slot.render->setLayer(slot.layer);
                            if(!slot.color.isEmpty()) {
                                slot.render->setColor(toColor(slot.color));
                            }
                        }
                    }
                }
            }
        }
    }
}

void SpineConverter::importAtlas(SpineConverterSettings *settings) {
    Url info(settings->source());
    File file(info.absoluteDir() + "/" + info.baseName() + ".atlas");
    if(file.open(File::Read)) {
        TString data(file.readAll());
        file.close();

        enum State {
            FileName = 0,
            Size,
            Filter,
            Pma,
            Name,
            Value
        };

        TString itemName;

        uint32_t currentState = State::FileName;
        for(auto &it : data.split('\n')) {
            switch(currentState) {
                case State::FileName: {
                    TString path = (info.absoluteDir() + "/" + it).toStdString();
                    settings->m_texture = Editor::assets()->pathToUuid(path);

                    currentState++;
                } break;
                case State::Size: {
                    auto list = it.split(':');
                    if(list.front() == "size") {
                        auto values = list.back().split(',');
                        settings->m_atlasSize.x = values.front().toFloat();
                        settings->m_atlasSize.y = values.back().toFloat();
                        currentState++;
                    }
                } break;
                case State::Filter:
                case State::Pma: {
                    currentState++;
                } break;
                case State::Name: {
                    itemName = it.toStdString();
                    currentState++;
                } break;
                case State::Value: {
                    auto list = it.split(':');
                    if(list.size() == 1) {
                        itemName = it.toStdString();
                    } else {
                        if(list.front() == gBounds) {
                            int i = 0;
                            for(auto &comp : list.back().split(',')) {
                                settings->m_atlasItems[itemName].bounds[i] = comp.toFloat();
                                i++;
                            }
                        } else if(list.front() == gOffsets) {

                        } else if(list.front() == gRotate) {
                            settings->m_atlasItems[itemName].rotate = list.back().toFloat();
                        }
                    }
                } break;
                default: break;
            }
        }
    }
}

void applyAttachmentTransform(const VariantMap &fields, Vector3 &vertex, float customScale) {
    Vector3 pos;
    auto it = fields.find(gX);
    if(it != fields.end()) {
        pos.x = it->second.toString().toFloat();
    }
    it = fields.find(gY);
    if(it != fields.end()) {
        pos.y = it->second.toString().toFloat();
    }

    Vector3 rot;
    it = fields.find(gRotation);
    if(it != fields.end()) {
        rot.z = it->second.toString().toFloat();
    }

    Vector3 scl(1.0f);
    it = fields.find(gScaleX);
    if(it != fields.end()) {
        scl.x = it->second.toString().toFloat();
    }
    it = fields.find(gScaleY);
    if(it != fields.end()) {
        scl.y = it->second.toString().toFloat();
    }

    Matrix3 matrix;
    matrix.rotate(Vector3(0.0f, 0.0f, 1.0f), rot.z);

    Vector3 transformed(vertex.x * scl.x, vertex.y * scl.y, vertex.z);
    transformed = matrix * transformed;
    transformed += pos;
    transformed *= customScale;

    vertex = transformed;
}

void SpineConverter::importRegion(const VariantMap &fields, const TString &itemName, Transform *transform, Mesh *mesh, SpineConverterSettings *settings) {
    Item item = settings->m_atlasItems[itemName];

    float customScale = settings->customScale();

    Vector3 pos(transform->position());
    auto it = fields.find(gX);
    if(it != fields.end()) {
        pos.x = it->second.toString().toFloat();
    }
    it = fields.find(gY);
    if(it != fields.end()) {
        pos.y = it->second.toString().toFloat();
    }
    transform->setPosition(pos * customScale);

    Vector3 rot(transform->rotation());
    it = fields.find(gRotation);
    if(it != fields.end()) {
        rot.z = it->second.toString().toFloat();
    }
    transform->setRotation(rot);

    Vector3 scl(transform->scale());
    it = fields.find(gScaleX);
    if(it != fields.end()) {
        scl.x = it->second.toString().toFloat();
    }
    it = fields.find(gScaleY);
    if(it != fields.end()) {
        scl.y = it->second.toString().toFloat();
    }
    transform->setScale(scl);

    Vector2 size;
    it = fields.find(gWidth);
    if(it != fields.end()) {
        size.x = it->second.toString().toFloat();
    }
    it = fields.find(gHeight);
    if(it != fields.end()) {
        size.y = it->second.toString().toFloat();
    }

    Vector3Vector vertices = {
        {-size.x * 0.5f,  size.y * 0.5f, 0.0f},
        { size.x * 0.5f,  size.y * 0.5f, 0.0f},
        { size.x * 0.5f, -size.y * 0.5f, 0.0f},
        {-size.x * 0.5f, -size.y * 0.5f, 0.0f}
    };

    Matrix3 m;
    m.rotate(Vector3(0.0f, 0.0f, 1.0f), -item.rotate);

    for(auto &vertex : vertices) {
        vertex = m * (vertex * customScale);
    }

    Vector4 bounds(item.bounds);
    if(item.rotate > 0) {
        float tmp = bounds.z;
        bounds.z = bounds.w;
        bounds.w = tmp;
    }

    float x = bounds.x / settings->m_atlasSize.x;
    bounds.x = x;
    bounds.z = x + bounds.z / settings->m_atlasSize.x;

    float y = 1.0f - bounds.y / settings->m_atlasSize.y;
    bounds.y = y;
    bounds.w = y - bounds.w / settings->m_atlasSize.y;

    Vector2Vector uvs = {
        {bounds.x, bounds.y},
        {bounds.z, bounds.y},
        {bounds.z, bounds.w},
        {bounds.x, bounds.w},
    };

    IndexVector indices = {0, 1, 2, 0, 2, 3};

    mesh->setIndices(indices);
    mesh->setVertices(vertices);
    mesh->setUv0(uvs);
}

Pose *SpineConverter::importMesh(const VariantMap &fields, const TString &itemName, Transform *transform, Mesh *mesh, SpineConverterSettings *settings) {
    const Item &item = settings->m_atlasItems[itemName];

    uint32_t uvCount = 0;

    Vector4 bounds(item.bounds);
    if(item.rotate > 0) {
        float tmp = bounds.z;
        bounds.z = bounds.w;
        bounds.w = tmp;
    }

    float x = bounds.x / settings->m_atlasSize.x;
    bounds.x = x;
    bounds.z = x + bounds.z / settings->m_atlasSize.x;

    float y = 1.0f - bounds.y / settings->m_atlasSize.y;
    bounds.y = y;
    bounds.w = y - bounds.w / settings->m_atlasSize.y;

    auto it = fields.find("uvs");
    if(it != fields.end()) {
        Vector2Vector uvs;

        VariantList list = it->second.toList();
        uvs.resize(list.size() / 2);
        for(auto &uv : list) {
            float v0 = 0;
            float v1 = 0;

            uint32_t comp = 0;

            uint32_t index = uvCount / 2;
            if(item.rotate > 0) {
                comp = (uvCount + 1) % 2;
                v0 = bounds[comp];
                v1 = bounds[comp + 2];

                if(item.rotate > 0 && comp == 1) {
                    float tmp = v0;
                    v0 = v1;
                    v1 = tmp;
                }
            } else {
                comp = uvCount % 2;
                v0 = bounds[comp];
                v1 = bounds[comp + 2];
            }

            uvs[index][comp] = MIX(v0, v1, uv.toFloat());

            uvCount++;
        }

        uvCount /= 2;

        mesh->setUv0(uvs);
    }

    it = fields.find(gTriangles);
    if(it != fields.end()) {
        IndexVector &indices = mesh->indices();

        VariantList list = it->second.toList();
        indices.resize(list.size());
        uint32_t indexCount = 0;
        for(auto &index : list) {
            indices[indexCount] = index.toInt();
            indexCount++;
        }
    }

    it = fields.find(gVertices);
    if(it != fields.end()) {
        uint32_t vertexCount = 0;

        Vector3Vector &vertices = mesh->vertices();
        vertices.resize(uvCount);

        float customScale = settings->customScale();

        VariantList list = it->second.toList();
        bool isWeighted = (list.size() > uvCount * 2);

        if(isWeighted) {
            Vector4Vector &bones = mesh->bones();
            Vector4Vector &weights = mesh->weights();

            bones.resize(uvCount);
            weights.resize(uvCount);

            Actor *rootActor = transform->actor();

            TString poseName(rootActor->name() + "Pose");

            ResourceSystem::ResourceInfo info = settings->subItem(poseName, MetaType::name<Pose>());
            Pose *pose = Engine::loadResource<Pose>(info.uuid);
            if(pose == nullptr) {
                pose = Engine::objectCreate<Pose>(info.uuid);
            }
            pose->clear();

            std::map<int, int> boneIndexMap;
            int localIndex = 0;

            Matrix4 rootInverse = transform->worldTransform().inverse();

            auto vertexIt = list.begin();
            while(vertexIt != list.end()) {
                int32_t wCount = vertexIt->toInt();
                ++vertexIt;

                for(int32_t w = 0; w < wCount; w++) {
                    int boneIndex = vertexIt->toInt();
                    ++vertexIt;
                    float bindX = vertexIt->toFloat();
                    ++vertexIt;
                    float bindY = vertexIt->toFloat();
                    ++vertexIt;
                    float weight = vertexIt->toFloat();
                    ++vertexIt;

                    if(w < 4) {
                        Actor *bone = settings->m_bones[boneIndex];
                        if(bone) {
                            Transform *boneTransform = bone->transform();

                            int currentIndex = 0;
                            auto boneIt = boneIndexMap.find(boneIndex);
                            if(boneIt == boneIndexMap.end()) {
                                boneIndexMap[boneIndex] = localIndex;
                                currentIndex = localIndex;
                                localIndex++;

                                Bone b;
                                b.setName(bone->name());
                                b.setPosition(boneTransform->position());
                                b.setRotation(boneTransform->rotation());
                                b.setScale(boneTransform->scale());

                                pose->addBone(b);
                            } else {
                                currentIndex = boneIt->second;
                            }

                            bones[vertexCount][w] = currentIndex;
                            weights[vertexCount][w] = weight;

                            if(w == 0) {
                                Vector3 localPos(bindX * customScale, bindY * customScale, 0.0f);
                                Vector3 worldPos(boneTransform->worldTransform() * localPos);

                                vertices[vertexCount] = Vector3(rootInverse * worldPos);
                            }
                        }
                    }
                }

                vertexCount++;
            }

            Url dst(settings->absoluteDestination());

            AssetConverter::ReturnCode result = settings->saveBinary(pose, dst.absoluteDir() + "/" + info.uuid);
            if(result == AssetConverter::Success) {
                info.id = pose->uuid();
                settings->setSubItem(poseName, info, 0);
            }

            return pose;
        } else {
            for(auto &vertex : list) {
                uint32_t index = vertexCount / 2;
                vertices[index][vertexCount % 2] = vertex.toFloat();

                vertexCount++;
            }

            for(auto &vertex : vertices) {
                applyAttachmentTransform(fields, vertex, customScale);
            }
        }
    }

    return nullptr;
}

Vector4 SpineConverter::toColor(const TString &color) {
    TString hex = color;
    if(hex.startsWith("#")) {
        hex = hex.mid(1, hex.size() - 1);
    } else if(hex.startsWith("0x") || hex.startsWith("0X")) {
        hex = hex.mid(2, hex.size() - 2);
    }

    if(hex.size() == 6) {
        hex += "ff";
    }

    uint32_t rgba = stoul(hex.toStdString(), nullptr, 16);
    uint8_t r = (rgba >> 24) & 0xFF;
    uint8_t g = (rgba >> 16) & 0xFF;
    uint8_t b = (rgba >> 8) & 0xFF;
    uint8_t a = rgba & 0xFF;

    return Vector4((float)r / 255.0f, (float)g / 255.0f, (float)b / 255.0f, (float)a / 255.0f);
}

TString SpineConverter::pathTo(Object *root, Object *dst) {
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

void SpineConverter::stabilizeUUID(Object *object) {
    TString path = pathTo(nullptr, object);
    Engine::replaceUUID(object, Mathf::hashString(path));

    for(auto it : object->getChildren()) {
        stabilizeUUID(it);
    }
}

AssetConverterSettings *SpineConverter::createSettings() {
    return new SpineConverterSettings();
}

Actor *SpineConverter::createActor(const AssetConverterSettings *settings, const TString &guid) const {
    Resource *resource = Engine::loadResource<Resource>(guid);
    Prefab *prefab = dynamic_cast<Prefab *>(resource);
    if(prefab) {
        Actor *actor = prefab->actor();
        return static_cast<Actor *>(actor->clone());
    }
    return AssetConverter::createActor(settings, guid);
}

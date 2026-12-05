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

#include "systems/resourcesystem.h"

#include <bson.h>
#include <json.h>
#include <log.h>

#include <algorithm>

#include "file.h"

#include "resources/resource.h"

#include "resources/text.h"
#include "resources/texture.h"
#include "resources/rendertarget.h"
#include "resources/material.h"
#include "resources/mesh.h"
#include "resources/font.h"
#include "resources/animationclip.h"
#include "resources/animationstatemachine.h"
#include "resources/translator.h"
#include "resources/visualeffect.h"
#include "resources/pipeline.h"
#include "resources/pose.h"
#include "resources/prefab.h"
#include "resources/map.h"
#include "resources/computebuffer.h"
#include "resources/computeshader.h"

#include "resources/controlscheme.h"

#include "resources/tileset.h"
#include "resources/tilemap.h"

namespace {
    static const char *gIndex("index");
    static const char *gVersion("version");
    static const char *gContent("content");
    static const char *gSettings("settings");
}

#define INDEX_VERSION 2

ResourceSystem::ResourceSystem() :
        m_clean(false) {
    setName("ResourceSystem");

    // The order is critical for the import
    Resource::registerClassFactory(this);

    Text::registerClassFactory(this);
    Texture::registerClassFactory(this);
    Material::registerClassFactory(this);
    Mesh::registerClassFactory(this);
    Sprite::registerClassFactory(this);
    Font::registerClassFactory(this);
    AnimationClip::registerClassFactory(this);
    RenderTarget::registerClassFactory(this);

    Translator::registerClassFactory(this);
    Pose::registerSuper(this);

    Prefab::registerClassFactory(this);
    Map::registerClassFactory(this);

    TileSet::registerClassFactory(this);
    TileMap::registerClassFactory(this);

    VisualEffect::registerClassFactory(this);

    AnimationStateMachine::registerSuper(this);

    Pipeline::registerClassFactory(this);

    ComputeBuffer::registerClassFactory(this);
    ComputeShader::registerClassFactory(this);

    ControlScheme::registerClassFactory(this);
}

ResourceSystem::~ResourceSystem() {
    for(auto &it : m_referenceCache) {
        it.first->setState(Resource::ToBeDeleted);
    }
}
/*!
    This loads the resource bundle at given \a path.
    Returns true in case of success; otherwise returns false.
*/
bool ResourceSystem::loadBundle(const TString &path) {
    if(!File::mount(path)) {
        File::unmount(path);
        return false;
    }

    File fp(gIndex);
    if(fp.open(File::Read)) {
        const TString indexData(fp.readAll());
        fp.close();
        return loadBundleData(path, indexData);
    }
    return false;
}

bool ResourceSystem::loadBundle(const TString &path, const TString &indexData) {
    File::mount(path);
    return loadBundleData(path, indexData);
}

bool ResourceSystem::loadBundleData(const TString &path, const TString &indexData) {
    Variant var = Json::load(indexData);
    if(var.isValid()) {
        VariantMap root = var.toMap();

        int32_t version = root[gVersion].toInt();
        if(version == INDEX_VERSION) {
            for(auto &it : root[gContent].toMap()) {
                VariantList item = it.second.toList();
                auto i = item.begin();
                TString filePath = i->toString();
                i++;
                TString type = i->toString();
                i++;
                TString md5 = i->toString();

                uint32_t id = 0;
                if(item.size() > 3) {
                    i++;
                    id = static_cast<uint32_t>(i->toInt());
                }

                m_indexMap[it.first] = {path, type, it.first, md5, id};
                m_aliases[filePath] = it.first;
            }

            for(auto &it : root[gSettings].toMap()) {
                Engine::setValue(it.first, it.second);
            }

            m_loadedBundles.insert(path);
            for(auto it : m_observers) {
                (*it.first)(path, false, it.second);
            }

            return true;
        }
    }
    return false;
}

bool ResourceSystem::unloadBundle(const TString &path) {
    for(auto it : m_observers) {
        (*it.first)(path, true, it.second);
    }

    auto indexCopy = m_indexMap;
    for(auto &it : indexCopy) {
        if(it.second.bundle == path) {
            m_indexMap.erase(it.second.uuid);
            for(auto alias = m_aliases.begin(); alias != m_aliases.end();) {
                if(alias->second == it.second.uuid) {
                    alias = m_aliases.erase(alias);
                } else {
                    ++alias;
                }
            }
        }
    }

    File::unmount(path);
    m_loadedBundles.erase(path);

    return true;
}

bool ResourceSystem::isBundleLoaded(const TString &path) const {
    return m_loadedBundles.find(path) != m_loadedBundles.end();
}

void ResourceSystem::factoryAdd(const TString &name, const TString &url, const MetaObject *meta) {
    System::factoryAdd(name, url, meta);

    int index = indexOf(name);
    if(index == -1) {
        m_types.push_back(name);
    }
}

Resource *ResourceSystem::loadResource(const TString &path, uint32_t lod) {
    PROFILE_FUNCTION();

    if(!path.isEmpty()) {
        TString uuid(path);
        Resource *resource = ResourceSystem::resource(uuid);
        if(resource) {
            return resource;
        }

        File fp(uuid);
        if(!m_clean || fp.exists()) {
            if(fp.open(File::Read)) {
                ByteArray data(fp.readAll());

                Variant var = Bson::load(data);
                if(!var.isValid()) {
                    var = Json::load(TString(data));
                }
                if(var.isValid()) {
                    resource = static_cast<Resource *>(Engine::toObject(var, nullptr, uuid));
                    if(resource) {
                        resource->switchState(Resource::ToBeUpdated);
                    }

                    return resource;
                }
            }
        }
    }

    return nullptr;
}

Resource *ResourceSystem::loadResourceAsync(const TString &path, uint32_t lod) {
    if(!path.isEmpty()) {
        TString uuid(path);
        if(uuid.front() != '{') {
            uuid = reference(path);
        }

        if(lod > 0 && lod < 16) {
            static const char *select = "0123456789abcdef";
            uuid[3] = select[lod];
        }

        ResourceInfo info;

        auto indexIt = m_indexMap.find(uuid);
        if(indexIt != m_indexMap.end()) {
            info = indexIt->second;
        }

        if(!info.uuid.isEmpty()) {
            Resource *resource = ResourceSystem::resource(info.uuid);
            if(resource == nullptr) {
                if(!m_clean || File::isFile(info.uuid)) {
                    if(!info.type.isEmpty()) {
                        resource = static_cast<Resource *>(Engine::objectCreate(info.type, info.uuid, nullptr, info.id));
                        resource->setState(Resource::Loading);
                    }
                }
            }

            return resource;
        }
    }
    return nullptr;
}

void ResourceSystem::unloadResource(Resource *resource, bool force) {
    PROFILE_FUNCTION();
    if(resource) {
        resource->switchState(Resource::Unloading);
        if(force) {
            processState(resource);
        }
    }
}

void ResourceSystem::reloadResource(Resource *resource, bool force) {
    PROFILE_FUNCTION();
    if(resource) {
        if(force) {
            resource->switchState(Resource::Loading);
            processState(resource);
        } else {
            resource->switchState(Resource::ToBeUpdated);
        }
    }
}

void ResourceSystem::releaseAll() {
    for(auto it = m_referenceCache.begin(); it != m_referenceCache.end();) {
        if(it->first->isUnloadable()) {
            unloadResource(it->first, true);
            it->first->switchState(Resource::ToBeUpdated);
        }
        ++it;
    }
}

bool ResourceSystem::isResourceExist(const TString &path) const {
    PROFILE_FUNCTION();

    TString uuid(path);
    if(uuid.front() != '{') {
        uuid = reference(path);
    }

    auto it = m_indexMap.find(uuid);
    return (it != m_indexMap.end());
}

TString ResourceSystem::reference(const TString &path) const {
    PROFILE_FUNCTION();

    auto it = m_aliases.find(path);
    if(it != m_aliases.end()) {
        return it->second;
    }
    return path;
}

TString ResourceSystem::reference(Resource *resource) const {
    PROFILE_FUNCTION();
    auto it = m_referenceCache.find(resource);
    if(it != m_referenceCache.end()) {
        return it->second;
    }
    return TString();
}

ResourceSystem::Dictionary &ResourceSystem::indices() {
    return m_indexMap;
}

ResourceSystem::Aliases &ResourceSystem::aliases() {
    return m_aliases;
}

void ResourceSystem::deleteFromCahe(Resource *resource) {
    PROFILE_FUNCTION();
    auto ref = m_referenceCache.find(resource);
    if(ref != m_referenceCache.end()) {
        auto res = m_resourceCache.find(ref->second);
        if(res != m_resourceCache.end()) {
            m_resourceCache.erase(res);
        }
        m_referenceCache.erase(ref);
    }

    for(auto it : m_deleteList) {
        if(it == resource) {
            m_deleteList.remove(it);
            break;
        }
    }
}

void ResourceSystem::setCleanImport(bool flag) {
    m_clean = flag;
}
/*
    Returns index of resource \a type in registry.
    This index is not persistent across projects and should only be used for asset grouping.
*/
int ResourceSystem::indexOf(const TString &type) const {
    auto it = std::find(m_types.begin(), m_types.end(), type);
    if (it != m_types.end()) {
        return std::distance(m_types.begin(), it);
    }
    return -1;
}

void ResourceSystem::subscribe(BundleUpdatedCallback callback, void *object) {
    m_observers.push_back(std::make_pair(callback, object));
}

void ResourceSystem::unsubscribe(void *object) {
    auto it = m_observers.begin();
    while(it != m_observers.end()) {
        if((it->second) == object) {
            it = m_observers.erase(it);
        } else {
            ++it;
        }
    }
}

void ResourceSystem::loadResourceData(Resource *resource, const VariantMap &data) {
    if(resource) {
        resource->loadUserData(data);
    }
}

VariantMap ResourceSystem::saveResourceData(Resource *resource) {
    if(resource) {
        return resource->saveUserData();
    }
    return VariantMap();
}

void ResourceSystem::loadResourceProperties(Resource *resource, const VariantMap &data) {
    if(resource) {
        resource->deserializeProperties(data);
    }
}

VariantMap ResourceSystem::saveResourceProperties(Resource *resource) {
    if(resource) {
        return resource->serializeProperties(resource->metaObject());
    }
    return VariantMap();
}

Resource *ResourceSystem::resource(TString &path) const {
    if(path.front() != '{') {
        path = reference(path);
    }

    auto it = m_resourceCache.find(path);
    if(it != m_resourceCache.end() && it->second) {
        return it->second;
    }

    return nullptr;
}

void ResourceSystem::setResource(Resource *object, const TString &uuid) {
    PROFILE_FUNCTION();

    m_resourceCache[uuid] = object;
    m_referenceCache[object] = uuid;
}

Object *ResourceSystem::instantiateObject(const MetaObject *meta, const TString &name, Object *parent) {
    PROFILE_FUNCTION();

    Object *result = System::instantiateObject(meta, name, parent);

    Resource *resource = dynamic_cast<Resource *>(result);
    if(resource) {
        if(!name.isEmpty()) {
            setResource(resource, name);
        }

        resource->switchState(Resource::ToBeUpdated);
    }

    return result;
}

void ResourceSystem::update(World *) {
    PROFILE_FUNCTION();

    for(auto &it : m_referenceCache) {
        processState(it.first);
    }

    while(!m_deleteList.empty()) {
        Object *res = m_deleteList.back();
        m_deleteList.pop_back();

        delete res;
    }
}

int ResourceSystem::threadPolicy() const {
    return Pool;
}

void ResourceSystem::processState(Resource *resource) {
    if(resource) {
        switch(resource->state()) {
        case Resource::Loading: {
            TString uuid = reference(resource);
            if(!uuid.isEmpty()) {
                File fp(uuid);
                if(fp.open(File::Read)) {
                    ByteArray data(fp.readAll());
                    fp.close();

                    Variant var = Bson::load(data);
                    if(!var.isValid()) {
                        var = Json::load(TString(data));
                    }

                    if(var.isValid()) {
                        Engine::toObject(var, nullptr, uuid);
                    }

                    resource->switchState(Resource::ToBeUpdated);
                } else {
                    aError() << "Unable to load resource:" << uuid;
                    resource->setState(Resource::Invalid);
                }
            }
        } break;
        case Resource::Suspend: { /// \todo Don't delete resource imidiately Cache pattern implementation required
            //resource->switchState(Resource::Unloading);
        } break;
        case Resource::ToBeDeleted: {
            auto it = std::find(m_deleteList.begin(), m_deleteList.end(), resource);
            if(it == m_deleteList.end()) {
                m_deleteList.push_back(resource);
            }
        } break;
        default: break;
        }
    }
}

void ResourceSystem::removeObject(Object *object) {
    ObjectSystem::removeObject(object);

    deleteFromCahe(static_cast<Resource *>(object));
}

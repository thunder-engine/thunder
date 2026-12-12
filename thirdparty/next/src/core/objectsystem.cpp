/*
    This file is part of Thunder Next.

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

#include "core/objectsystem.h"

#include "core/object.h"
#include "core/invalid.h"

#include "math/amath.h"

#include <algorithm>
#include <mutex>

static ObjectSystem::FactoryMap s_Factories;
static ObjectSystem::GroupMap   s_Groups;
static ObjectSystem::ObjectMap  s_Objects;
static Object::ObjectList       s_Invalids;
static std::mutex s_objectSystemMutex;

bool ObjectSystem::s_blockCache = false;

/*!
    \class ObjectSystem
    \brief The ObjectSystem responds for object management.
    \since Next 1.0
    \inmodule Core

    ObjectSystem helps to developers create new instances and serialize/deserialize them on disc or in memory.
*/
/*!
    \typedef ObjectSystem::FactoryMap

    This container holds all registered Objects which can be easily created through objectCreate().

    \sa objectCreate()
*/
/*!
    \typedef ObjectSystem::GroupMap

    This container holds links between objects and groups. Groups helps to manage objects and not used directly.

    \sa objectCreate()
*/
/*!
    \typedef ObjectSystem::FactoryPair
    \internal
*/
/*!
    \fn template<typename T> void factoryAdd(const string &group, const MetaObject *meta)

    Registers class with T type, \a meta object and \a group to object instantiation mechanism.
    \note New classes inherited from base Object class can be automaticaly registered using T::registerClassFactory().
    This is preferable way to use this functionality.
*/
/*!
    \fn template<typename T> void factoryRemove(const string &group)

    Unregisters class with type T and \a group from object instantiation mechanism.
    \note The preferable way to use this function is T::unregisterClassFactory() invocation.
*/
/*!
    \fn template<typename T> T *objectCreate(const string &name = string(), Object *parent = 0)

    Returns new instance of type T and \a name as child of \a parent object.
    \note Class T should be registered first via factoryAdd()
*/
/*!
    Constructs ObjectSystem.
*/
ObjectSystem::ObjectSystem() {
    PROFILE_FUNCTION();
}
/*!
    Destructs ObjectSystem, related objects and registered object factories.
*/
ObjectSystem::~ObjectSystem() {
    PROFILE_FUNCTION();

    {
        std::lock_guard<std::mutex> lock(s_objectSystemMutex);
        auto it = s_Factories.begin();
        while(it != s_Factories.end()) {
            FactoryPair &pair = it->second;
            if(pair.second == this) {
                s_Groups.erase(pair.first->name());
                it = s_Factories.erase(it);
                continue;
            }
            ++it;
        }
    }

    processEvents();

    deleteAllObjects();
}
/*!
    Updates all related objects.
*/
void ObjectSystem::processEvents() {
    PROFILE_FUNCTION();

    m_threadId = std::this_thread::get_id();

    Object::processEvents();

    auto it = m_objectList.begin();
    while(it != m_objectList.end()) {
        Object *o = *it;
        auto result = std::find(m_objectToRemove.begin(), m_objectToRemove.end(), o);
        if(result == m_objectToRemove.end()) {
            o->processEvents();
        }
        ++it;
    }

    if(!m_objectToRemove.empty()) {
        for(auto it : m_objectToRemove) {
            m_objectList.remove(it);
        }
        m_objectToRemove.clear();
    }
}
/*!
    Returns true in case of other \a system execues in the same thread with current system; otherwise returns false.
*/
bool ObjectSystem::compareTreads(ObjectSystem *system) const {
    if(!system) {
        return false;
    }
    return m_threadId == system->m_threadId;
}
/*!
    Returns new instance of type represented in \a url and \a name as child of \a parent object.
    \note Class represented as url should be registered first via factoryAdd()
    \note Optional \a id parameter can be used to set custom object identifier. If set to 0, a new UUID
    is automatically generated for the instance.
*/
Object *ObjectSystem::objectCreate(const TString &url, const TString &name, Object *parent, uint32_t id) {
    PROFILE_FUNCTION();

    Object *object = nullptr;
    FactoryPair *pair = metaFactory(url);
    if(pair) {
        const MetaObject *meta = pair->first;
        object = pair->second->instantiateObject(meta, name, parent);
        if(object) {
            object->setType(url);
            if(id == 0) {
                id = generateUUID();
            }
            replaceUUID(object, id);
        }
    }
    return object;
}
/*!
    The basic method to spawn a new object based on the provided \a meta object, \a name of object and \a parent object.
    Returns a pointer to spawned object.
*/
Object *ObjectSystem::instantiateObject(const MetaObject *meta, const TString &name, Object *parent) {
    Object *object = meta->createInstance();
    if(object) {
        object->setSystem(this);
        object->setParent(parent);
        object->setName(name);
    }
    return object;
}
/*!
    \internal
*/
void ObjectSystem::factoryAdd(const TString &name, const TString &url, const MetaObject *meta) {
    PROFILE_FUNCTION();
    std::lock_guard<std::mutex> lock(s_objectSystemMutex);
    s_Groups[name] = url;
    s_Factories[url] = FactoryPair(meta, this);
}
/*!
    \internal
*/
void ObjectSystem::factoryRemove(const TString &name, const TString &url) {
    PROFILE_FUNCTION();
    std::lock_guard<std::mutex> lock(s_objectSystemMutex);
    s_Groups.erase(name);
    s_Factories.erase(url);
}
/*!
    \internal
*/
void ObjectSystem::deleteAllObjects() {
    for(auto it : m_objectList) {
        auto result = std::find(m_objectToRemove.begin(), m_objectToRemove.end(), it);
        if(result == m_objectToRemove.end()) {
            delete it;
        }
    }
    m_objectList.clear();
    m_objectToRemove.clear();
}
/*!
    Returns all registered classes.
*/
ObjectSystem::GroupMap ObjectSystem::factories() {
    PROFILE_FUNCTION();
    std::lock_guard<std::mutex> lock(s_objectSystemMutex);
    return s_Groups;
}
/*!
    Returns MetaObject for registered factory by provided \a url.
*/
ObjectSystem::FactoryPair *ObjectSystem::metaFactory(const TString &url) {
    PROFILE_FUNCTION();
    std::lock_guard<std::mutex> lock(s_objectSystemMutex);
    FactoryMap::iterator it = s_Factories.find(url);
    if(it == s_Factories.end()) {
        auto group = s_Groups.find(url);
        if(group != s_Groups.end()) {
            it = s_Factories.find(group->second);
        }
    }
    if(it != s_Factories.end()) {
        return &it->second;
    }
    return nullptr;
}
/*!
    This function sets a \a flag that prevents objects from being cached for fast lookup.
*/
void ObjectSystem::blockObjectCache(bool flag) {
    std::lock_guard<std::mutex> lock(s_objectSystemMutex);
    s_blockCache = flag;
}

typedef std::list<const Object *> ObjectArray;
void enumConstObjects(const Object *object, ObjectArray &list) {
    PROFILE_FUNCTION();
    list.push_back(object);
    for(const auto &it : object->getChildren()) {
        enumConstObjects(it, list);
    }
}
/*!
    Returns serialized to Variant version of \a object inherited from Object class.
    This method saves all object property values, active connections and necessary parameters.
    \note All childs of object will be also serialized.
    \note Function will ignore Object::isSerializable in case of \a force flag provided.

    The returned value can be saved on disk in BSON or JSON form or keep it in memory.
    Developers is able to save own data using Object::saveUserData() mechanism.
*/
Variant ObjectSystem::toVariant(const Object *object, bool force) {
    PROFILE_FUNCTION();
    VariantList result;

    ObjectArray list;
    enumConstObjects(object, list);

    for(auto it : list) {
        // Save Object
        if(!it->isSerializable() && !force) {
            continue;
        }
        result.push_back(it->saveData());
    }

    return result;
}
/*!
    Returns object deserialized from \a variant based representation.
    The Variant representation can be loaded from BSON or JSON formats or retrieved from memory.
    Deserialization will try to restore objects hierarchy with \a parent, its properties and connections.
    The root object will be created with a \a name in case of this parameter provided.
*/
Object *ObjectSystem::toObject(const Variant &variant, Object *parent, const TString &name) {
    PROFILE_FUNCTION();
    Object *result = nullptr;

    bool first = true;

    std::unordered_map<uint32_t, Object *> localCache;
    bool blockCache = false;
    {
        std::lock_guard<std::mutex> lock(s_objectSystemMutex);
        blockCache = s_blockCache;
    }

    // Create all declared objects
    VariantList objects = variant.value<VariantList>();
    for(auto &it : objects) {
        VariantList o  = it.value<VariantList>();
        if(o.size() >= 5) {
            auto i = o.begin();
            TString type = (*i).toString();
            i++;
            uint32_t uuid = static_cast<uint32_t>((*i).toInt());
            i++;
            uint32_t parentUuid = static_cast<uint32_t>((*i).toInt());
            i++;

            TString n = (*i).toString();
            if(first && !name.isEmpty()) {
                n = name;
                first = false;
            }
            i++;

            Object *parentObject = parent;
            Object *tempObject = nullptr;
            auto localIt = localCache.find(parentUuid);
            if(localIt != localCache.end()) {
                tempObject = localIt->second;
            } else {
                tempObject = findObject(parentUuid);
            }
            if(tempObject != nullptr) {
                parentObject = tempObject;
            }

            Object *object = nullptr;
            localIt = localCache.find(uuid);
            if(localIt != localCache.end()) {
                object = localIt->second;
            } else if(!blockCache) {
                object = findObject(uuid);
            }

            if(object == nullptr) {
                object = objectCreate(type, n, parentObject);

                if(object && uuid != 0) {
                    replaceUUID(object, uuid);
                    localCache[uuid] = object;
                }
            }

            if(object == nullptr) {
                // Create a dummy object to keep all fields
                Invalid *invalid = new Invalid();
                invalid->loadData(o);
                {
                    std::lock_guard<std::mutex> lock(s_objectSystemMutex);
                    s_Invalids.push_back(invalid);
                }

                object = invalid;
                if(parentObject) {
                    object->setSystem(parentObject->system());
                }
                if(uuid != 0) {
                    replaceUUID(object, uuid);
                    localCache[uuid] = object;
                }
                object->setName(n);
                object->setParent(parentObject);
            }

            i++;
            i++;
            // Load object data - check type before casting
            if(i != o.end() && (*i).type() == MetaType::VARIANTMAP) {
                VariantMap &user = *(reinterpret_cast<VariantMap *>((*i).data()));
                object->loadObjectData(user);
            }

            if(result == nullptr) {
                result = object;
            }
        }
    }

    for(auto &it : objects) {
        VariantList &o  = *(reinterpret_cast<VariantList *>(it.data()));
        if(o.size() >= 5) {
            auto i = o.begin();
            i++;
            uint32_t uuid = static_cast<uint32_t>((*i).toInt());
            i++;
            i++;
            i++;

            Object *object = nullptr;
            auto localIt = localCache.find(uuid);
            if(localIt != localCache.end()) {
                object = localIt->second;
            } else {
                object = findObject(uuid);
            }
            if(object == nullptr) {
                return nullptr;
            }

            // Load properties - check type before casting
            if(i != o.end() && (*i).type() == MetaType::VARIANTMAP) {
                object->deserializeProperties(*(reinterpret_cast<VariantMap *>((*i).data())));
            }
            i++;
            // Restore connections - check type before casting
            if(i != o.end() && (*i).type() == MetaType::VARIANTLIST) {
                VariantList &links = *(reinterpret_cast<VariantList *>((*i).data()));
                for(const auto &link : links) {
                    if(link.type() != MetaType::VARIANTLIST) {
                        continue;
                    }
                    VariantList &list = *(reinterpret_cast<VariantList *>(link.data()));
                Object *sender = nullptr;
                Object *receiver = nullptr;
                if(list.size() == 4) {
                    auto l = list.begin();

                    uint32_t senderUuid = static_cast<uint32_t>((*l).toInt());
                    auto localIt = localCache.find(senderUuid);
                    if(localIt != localCache.end()) {
                        sender = localIt->second;
                    } else {
                        sender = findObject(senderUuid);
                    }
                    l++;

                    TString signal = (*l).toString();
                    l++;

                    uint32_t receiverUuid = static_cast<uint32_t>((*l).toInt());
                    localIt = localCache.find(receiverUuid);
                    if(localIt != localCache.end()) {
                        receiver = localIt->second;
                    } else {
                        receiver = findObject(receiverUuid);
                    }
                    l++;

                    TString method = (*l).toString();
                    l++;

                    connect(sender, signal.data(), receiver, method.data());
                }
                }
            }

            i++;
            // Load user data - check type before casting
            if(i != o.end() && (*i).type() == MetaType::VARIANTMAP) {
                object->loadUserData(*(reinterpret_cast<VariantMap *>((*i).data())));
            }
        }
    }

    return result;
}
/*!
    Returns the new unique ID based on random number generator.
*/
uint32_t ObjectSystem::generateUUID() {
    PROFILE_FUNCTION();
    std::lock_guard<std::mutex> lock(s_objectSystemMutex);
    uint32_t result = dist(mt);
    while(s_Objects.find(result) != s_Objects.end()) {
        result = dist(mt);
    }
    return result;
}
/*!
    Replaces current \a uuid of the \a object with the new one.
*/
void ObjectSystem::replaceUUID(Object *object, uint32_t uuid) {
    PROFILE_FUNCTION();
    if(object) {
        std::lock_guard<std::mutex> lock(s_objectSystemMutex);
        if(!s_blockCache) {
            auto it = s_Objects.find(object->uuid());
            if(it != s_Objects.end()) {
                s_Objects.erase(it);
            }
        }

        object->m_uuid = uuid;
        if(!s_blockCache) {
            s_Objects[uuid] = object;
        }
    }
}
/*!
    Replaces current cloned \a uuid of the \a object with the new one.
    \note This is a service function. Developers shouldn't call it manually.
*/
void ObjectSystem::replaceClonedUUID(Object *object, uint32_t uuid) {
    PROFILE_FUNCTION();
    if(object) {
        object->m_cloned = uuid;
    }
}
/*!
    Returns root \a object in the hierarchy.
*/
Object *ObjectSystem::findRoot(Object *object) {
    Object *root = object;
    while(true) {
        Object *parent = root->parent();
        if(parent) {
            root = parent;
        } else {
            break;
        }
    }
    return root;
}
/*!
    Returns object with \a uuid.
    If the object doesn't exist in the hierarchy this method returns nullptr.
*/
Object *ObjectSystem::findObject(uint32_t uuid) {
    std::lock_guard<std::mutex> lock(s_objectSystemMutex);
    auto it = s_Objects.find(uuid);
    if(it != s_Objects.end()) {
        return it->second;
    }
    return nullptr;
}
/*!
    Adds an \a object to main pull of objects in ObjectSystem
*/
void ObjectSystem::addObject(Object *object) {
    PROFILE_FUNCTION();

    auto result = std::find(m_objectToRemove.begin(), m_objectToRemove.end(), object);
    if(result != m_objectToRemove.end()) {
        m_objectToRemove.erase(result);
    } else {
        m_objectList.push_back(object);
    }
}
/*!
    \internal
    Removes an \a object from operation lists.
    Also removes from global search dictionary.
*/
void ObjectSystem::removeObject(Object *object) {
    PROFILE_FUNCTION();

    unregisterObject(object);

    m_objectToRemove.push_back(object);
}
/*!
    \internal
    Removes an \a object from global search dictionary.
*/
void ObjectSystem::unregisterObject(Object *object) {
    if(!object) {
        return;
    }
    std::lock_guard<std::mutex> lock(s_objectSystemMutex);
    auto it = s_Objects.find(object->uuid());
    if(it != s_Objects.end()) {
        s_Objects.erase(it);
    }
}
/*!
    \internal
    Returns a list of objects that can't been resolved.
*/
Object::ObjectList ObjectSystem::invalidObjects() {
    std::lock_guard<std::mutex> lock(s_objectSystemMutex);
    return s_Invalids;
}
/*!
    \internal
    Removes an \a invalid placeholder from registry.
*/
void ObjectSystem::removeInvalid(Invalid *invalid) {
    std::lock_guard<std::mutex> lock(s_objectSystemMutex);
    s_Invalids.remove(invalid);
}
/*!
    Sends \a event to \a receiver.
*/
void ObjectSystem::notify(Object *receiver, Event *event) {
    receiver->postEvent(event);
}
/*!
    Returns a list of objects with specified \a type.
    \warning This is very small function!
*/
Object::ObjectList ObjectSystem::getAllObjectsByType(const TString &type) const {
    Object::ObjectList result;
    for(auto it : m_objectList) {
        auto ret = std::find(m_objectToRemove.begin(), m_objectToRemove.end(), it);
        if(ret == m_objectToRemove.end() && it->typeName() == type) {
            result.push_back(it);
        }
    }
    return result;
}

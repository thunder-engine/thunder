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

#ifndef OBJECT_H
#define OBJECT_H

#include <cstdint>
#include <queue>
#include <list>
#include <mutex>

#include <global.h>
#include <astring.h>
#include <variant.h>

#include <metaobject.h>
#include "event.h"

class ObjectSystem;

namespace NextSuite {
    class ObjectTest;
}

class NEXT_LIBRARY_EXPORT Object {
    A_GENERIC(Object)

    A_METHODS(
        A_SIGNAL(Object::destroyed),
        A_SIGNAL(Object::objectNameChanged)
    )

public:
    struct Link {
        Link();

        Object *sender;

        int32_t signal;

        Object *receiver;

        int32_t method;
    };

    typedef std::list<Object *> ObjectList;

    typedef std::list<std::pair<Object *, Object *>> ObjectPairs;

    typedef std::list<Link> LinkList;

public:
    Object();
    Object(const Object &origin);

    virtual ~Object();

    Object *clone(Object *parent = nullptr);

    Object *parent() const;

    TString name() const;

    uint32_t uuid() const;

    static bool connect(Object *sender, const char *signal, Object *receiver, const char *method);
    static void disconnect(Object *sender, const char *signal, Object *receiver, const char *method);

    void deleteLater();

    void setName(const TString &name);

    Object *find(const TString &path);

    template<typename T>
    T findChild(bool recursive = true) {
        for(auto it : getChildren()) {
            Object *object = it;
            T result = dynamic_cast<T>(object);
            if(result) {
                return result;
            } else if(recursive) {
                T child = object->findChild<T>(recursive);
                if(child) {
                    return child;
                }
            }
        }
        return nullptr;
    }

    template<typename T>
    std::list<T> findChildren(bool recursive = true) {
        std::list<T> result;
        for(auto it : getChildren()) {
            Object *child = it;
            T object = dynamic_cast<T>(child);
            if(object) {
                result.push_back(object);
            }

            if(recursive) {
                std::list<T> childs = child->findChildren<T>(recursive);
                result.insert(result.end(), childs.begin(), childs.end());
            }
        }
        return result;
    }

    void blockSignals(bool block);
    bool isSignalsBlocked() const;

    void emitSignal(const char *signal, const Variant &args = Variant());
    void emitSignal(const char *signal, const Variant &first, const Variant &second);
    void emitSignal(const char *signal, const Variant &first, const Variant &second, const Variant &third);

    static void enumObjects(Object *object, Object::ObjectList &list);

// Virtual members
public:
    virtual const ObjectList &getChildren() const;
    virtual const LinkList &getReceivers() const;

    virtual void setParent(Object *parent, int32_t position = -1, bool force = false);

    virtual TString typeName() const;

    virtual Variant property(const char *name) const;
    virtual void setProperty(const char *name, const Variant &value);

    void setDynamicPropertyInfo(const char *property, const char *info);
    TString dynamicPropertyInfo(const char *property);

    const StringList &dynamicPropertyNames() const;

    virtual bool event(Event *event);

    void blockSerialization(bool block);
    bool isSerializable() const;

    uint32_t clonedFrom() const;
    virtual void clearCloneRef();

    virtual bool operator==(const Object &) const final { return false; }
    virtual bool operator!=(const Object &) const final { return false; }

    virtual void loadUserData(const VariantMap &data);

// Signals
public:
    void destroyed();
    void objectNameChanged(const TString &objectName);

protected:
    virtual void loadData(const VariantList &data);
    virtual void loadObjectData(const VariantMap &data);

    virtual VariantList saveData() const;
    virtual VariantMap saveUserData() const;

    virtual Object *cloneStructure(ObjectPairs &pairs);

    static void syncProperties(Object *parent, ObjectPairs &pairs);

    virtual void setType(const TString &type);

    virtual void processEvents();

    void postEvent(Event *event);

    void deserializeProperties(const VariantMap &data);

    VariantMap serializeProperties(const MetaObject *meta) const;
    VariantList serializeLinks(const MetaObject *meta) const;

    virtual void addChild(Object *child, int32_t position = -1);
    void removeChild(Object *child);

    Object *sender() const;

    ObjectSystem *system() const;
    virtual void setSystem(ObjectSystem *system);

    virtual void methodCallEvent(MethodCallEvent *event);

    // Removes all queued events with the specified sender UUID.
    // Called when a sender object is destroyed to prevent use-after-free.
    void removeEventsForSender(uint32_t senderUuid);

private:
    Object *m_parent;

    TString m_name;

    Object::ObjectList m_children;
    Object::LinkList m_receivers;
    Object::LinkList m_senders;

    std::queue<Event *> m_eventQueue;
    StringList m_dynamicPropertyNames;
    StringList m_dynamicPropertyInfo;
    std::list<Variant> m_dynamicPropertyValues;

    Object *m_currentSender;

    ObjectSystem *m_system;

    mutable std::mutex m_mutex;

    uint32_t m_uuid;
    uint32_t m_cloned;

    uint8_t m_flags;

private:
    friend class NextSuite::ObjectTest;
    
    friend class PoolWorker;
    friend class ObjectSystem;

private:
    bool isLinkExist(const Object::Link &link) const;

};

#endif // OBJECT_H

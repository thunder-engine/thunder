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

#include <algorithm>
#include <vector>

/*!
    \module Core

    \title Next Core Module

    \brief Contains base classes for interobject collaboration and introspection.
*/

/*!
    \typedef Object::ObjectList

    Synonym for list<Object *>.
*/

/*!
    \typedef Object::LinkList

    Synonym for list<Link *>.
*/

inline bool operator==(const Object::Link &left, const Object::Link &right) {
    bool result = true;
    result &= (left.sender == right.sender);
    result &= (left.receiver == right.receiver);
    result &= (left.signal == right.signal);
    result &= (left.method == right.method);
    return result;
}

Object::Link::Link() :
    sender(nullptr),
    signal(-1),
    receiver(nullptr),
    method(-1) {

}

enum ObjectFlags {
    BlockSignals = (1<<0),
    BlockSerialization = (1<<1)
};

/*!
    \class Object
    \brief The Object class is the base calss for all object classes.
    \since Next 1.0
    \inmodule Core

    The object is the central part of the Next library.
    For communication between objects two mechanisms was implemented the signals and slots also event based approach.
    To connect two objects between use connect() method and the sender object  will notify the receiver object about necessary events.

    Objects can be organized into an object trees. Each object can have an unlimited number of children objects.
    When you assign parent to an object it automatically add itself to the parent children list. Parent object takes ownership of the child object.
    This means that the child will be automatically deleted if the parent object is deleted.
    Child object can be found in hierarchy of objects by path or by the type using find(), findChild() or findChildren().

    Each Object has name() and this name must be unique in space of object level in hierarchy i.e. parent with name "House" can't has two childs with name "Roof".
    This names is used to reach objects by its paths land.find("House/Roof") will return "Roof" object.

    Each Object has MetaObject declaration. MetaObject system can be used to declare and retrieve structure of object at runtime.

    Based on Actor model the object can't be copied only clone().

    \sa MetaObject
*/
/*!
    \fn template<typename T> T Object::findChild(bool recursive)

    Returns the first child of this object that can be cast to type T.
    The search is performed recursively, unless \a recursive option is false.

    Returns nullptr if no such object.

    \sa find(), findChildren()
*/
/*!
    \fn template<typename T> list<T> Object::findChildren(bool recursive)

    Returns all children of this object that can be cast to type T.
    The search is performed recursively, unless \a recursive option is false.

    Returns empty list if no such objects.

    \sa find(), findChildren()
*/
/*!
    \macro A_OBJECT(Class, Super)
    \relates Object

    This macro creates member functions to create MetaObject's.

    \a Class must be current class name
    \a Super must be class name of parent

    Example:
    \code
        class MyObject : public Object {
            A_OBJECT(MyObject, Object)
        };
    \endcode

    And then:
    \code
        MetaObject *meta = MyObject::metaClass();
    \endcode
*/
/*!
    \macro A_OBJECT(Class, Super, Group)
    \relates Object

    This macro creates member functions for registering and unregistering in ObjectSystem factory.

    \a Class must be current class name
    \a Super must be class name of parent
    \a Group could be any and used to help manage factories

    Example:
    \code
        class MyObject : public Object {
            A_OBJECT(MyObject, Object, Core)
        };

        ....
        MyObject::registerClassFactory();
    \endcode

    And then:
    \code
        MyObject *oject = ObjectSystem::createObject<MyObject>();
    \endcode

    \note Also it's includes A_OBJECT() macro

    \sa ObjectSystem::objectCreate(), A_OBJECT()
*/
/*!
    \macro A_OBJECT_OVERRIDE(Class, Super, Group)
    \relates Object

    This macro works pertty mutch the same as A_OBJECT() macro but with little difference.
    It's override \a Super factory in ObjectSystem by own routine.
    And restore original state when do unregisterClassFactory().

    This macro can be used to implement polymorphic behavior for factories.

    \a Class must be current class name
    \a Super must be class name of parent
    \a Group could be any and used to help manage factories

    Example:
    \code
        class MyObject : public Object {
            A_OBJECT_OVERRIDE(MyObject, Object, Core)
        };

        ...
        MyObject::registerClassFactory();
    \endcode

    And then:
    \code
        Object *oject = ObjectSystem::createObject<Object>();
        MyObject *myObject = dynamic_cast<MyObject *>(oject);
        if(myObject) {
            ...
        }
    \endcode

    \note Also it's includes A_OBJECT macro

    \sa ObjectSystem::objectCreate(), A_OBJECT(), A_OBJECT
*/
/*!
    \macro A_METHODS()
    \relates Object

    This macro is a container to keep information about included methods.

    There are three possible types of methods:
    \table
    \header
        \li Type
        \li Description
    \row
        \li A_SIGNAL
        \li Method without impelementation can't be invoked. Used for Signals and Slots mechanism.
    \row
        \li A_METHOD
        \li Standard method can be invoked. Used for general porposes.
    \row
        \li A_SLOT
        \li Very similar to A_METHOD but with special flag to be used for Signal-Slot mechanism.
    \endtable


    For example declare an introspectable class.
    \code
        class MyObject : public Object {
            A_OBJECT(MyObject, Object, General)

            A_METHODS(
                A_METHOD(foo)
                A_SIGNAL(signal)
            )

        public:
            void foo() { }

            void signal();
        };
    \endcode

    And then:
    \code
        MyObject obj;
        const MetaObject *meta = obj.metaObject();

        int index = meta->indexOfMethod("foo");
        if(index > -1) {
            MetaMethod method = meta->method(index);
            if(method.isValid() {
                Variant value;
                method.invoke(&obj, value, 0, nullptr); // Will call MyObject::foo method
            }
        }
    \endcode
*/
/*!
    Constructs an object.

    By default Object create without parent to assign the parent object use setParent().
*/
Object::Object() :
        m_parent(nullptr),
        m_currentSender(nullptr),
        m_system(nullptr),
        m_uuid(0),
        m_cloned(0),
        m_flags(0) {
    PROFILE_FUNCTION();

}

/*!
    Constructs a copy of \a origin.
 */
Object::Object(const Object &origin) :
        m_parent(origin.m_parent),
        m_children(origin.m_children),
        m_receivers(origin.m_receivers),
        m_senders(origin.m_senders),
        m_eventQueue(origin.m_eventQueue),
        m_dynamicPropertyNames(origin.m_dynamicPropertyNames),
        m_dynamicPropertyValues(origin.m_dynamicPropertyValues),
        m_currentSender(origin.m_currentSender),
        m_system(origin.m_system),
        m_uuid(origin.m_uuid),
        m_cloned(origin.m_cloned),
        m_flags(origin.m_flags) {

}

/*!
    Destroys the object.

    Removes the object from the ObjectSystem, deletes all pending events,
    disconnects all signal-slot connections and deletes all child objects.
 */
Object::~Object() {
    PROFILE_FUNCTION();

    destroyed();

    if(m_system) {
        m_system->removeObject(this);
    } else {
        ObjectSystem::unregisterObject(this);
    }
    {
        std::lock_guard<std::mutex> locker(m_mutex);
        while(!m_eventQueue.empty()) {
            delete m_eventQueue.front();
            m_eventQueue.pop();
        }
    }

    LinkList senders;
    LinkList receivers;
    {
        std::lock_guard<std::mutex> locker(m_mutex);
        senders.swap(m_senders);
        receivers.swap(m_receivers);
    }

    for(const Link &link : senders) {
        if(!link.sender) {
            continue;
        }
        std::lock_guard<std::mutex> locker(link.sender->m_mutex);
        for(auto it = link.sender->m_receivers.begin(); it != link.sender->m_receivers.end(); ) {
            if(*it == link) {
                it = link.sender->m_receivers.erase(it);
            } else {
                ++it;
            }
        }
    }

    for(const Link &link : receivers) {
        if(!link.receiver) {
            continue;
        }
        link.receiver->removeEventsForSender(m_uuid);
        std::lock_guard<std::mutex> locker(link.receiver->m_mutex);
        for(auto it = link.receiver->m_senders.begin(); it != link.receiver->m_senders.end(); ) {
            if(*it == link) {
                it = link.receiver->m_senders.erase(it);
            } else {
                ++it;
            }
        }
    }

    for(const auto &it : m_children) {
        Object *c = it;
        if(c) {
            c->m_parent = nullptr;
            delete c;
        }
    }
    m_children.clear();

    if(m_parent) {
        m_parent->removeChild(this);
    }
}
/*!
    Clones this object.
    Returns pointer to clone object.

    When you clone the Object or subclasses of it, all child objects also will be cloned.
    By default the \a parent for the new object will be nullptr.
    This clone will not have the unique name so you will need to set it manualy if required.

    \warning Connections will NOT be transferred and the developer must create them manually.

    \sa connect()
*/
Object *Object::clone(Object *parent) {
    PROFILE_FUNCTION();

    Object::ObjectPairs pairs;
    Object *result = cloneStructure(pairs);

    syncProperties(parent, pairs);

    if(result) {
        result->setParent(parent);
    }

    return result;
}
/*!
    \internal
*/
Object *Object::cloneStructure(Object::ObjectPairs &pairs) {
    const MetaObject *originMeta = metaObject();

    Object *clonedObject = originMeta->createInstance();
    if(clonedObject) {
        clonedObject->setSystem(system());

        ObjectSystem::replaceUUID(clonedObject, ObjectSystem::generateUUID());
        pairs.push_back(std::make_pair(this, clonedObject));

        for(auto it : getChildren()) {
            it->cloneStructure(pairs);
        }

        clonedObject->m_cloned = m_cloned;
        if(clonedObject->m_cloned == 0) {
            clonedObject->m_cloned = m_uuid;
        }
    }

    return clonedObject;
}
/*!
    \internal
*/
void Object::syncProperties(Object *parent, ObjectPairs &pairs) {
    for(auto it : pairs) {
        const MetaObject *originMeta = it.first->metaObject();

        uint32_t uuid = 0;
        Object *firstParent = it.first->parent();
        if(firstParent) {
            uuid = (firstParent->clonedFrom() != 0) ? firstParent->clonedFrom() : firstParent->uuid();
        }

        Object *p = parent;
        if(uuid != 0) {
            for(auto item : pairs) {
                if(item.second->clonedFrom() == uuid) {
                    p = item.second;
                    break;
                }
            }
        }

        it.second->setParent(p);
        it.second->setName(it.first->name());
        it.second->setSystem(it.first->m_system);

        for(int i = 0; i < originMeta->propertyCount(); i++) {
            MetaProperty originProperty = originMeta->property(i);
            Variant data = originProperty.read(it.first);
            if(originProperty.type().flags() & MetaType::BASE_OBJECT) {
                Object *propertyObject = *(reinterpret_cast<Object **>(data.data()));

                for(auto item : pairs) {
                    if(item.first == propertyObject) {
                        propertyObject = item.second;
                        break;
                    }
                }

                data = Variant(data.userType(), &propertyObject);
            }
            it.second->setProperty(originProperty.name(), data);
        }
    }
}
/*!
    Returns the UUID of cloned object.
*/
uint32_t Object::clonedFrom() const {
    PROFILE_FUNCTION();
    return m_cloned;
}
/*!
    Returns a pointer to the parent object.
*/
Object *Object::parent() const {
    PROFILE_FUNCTION();
    return m_parent;
}
/*!
    Returns name of the object.
*/
TString Object::name() const {
    PROFILE_FUNCTION();
    return m_name;
}
/*!
    Returns unique ID of the object.
*/
uint32_t Object::uuid() const {
    PROFILE_FUNCTION();
    return m_uuid;
}
/*!
    Returns class name the object.
*/
TString Object::typeName() const {
    PROFILE_FUNCTION();
    return metaObject()->name();
}
/*!
    Creates connection beteen the \a signal of the \a sender and the \a method of the \a receiver.
    Returns true if successful; otherwise returns false.

    You must use the _SIGNAL() and _SLOT() macros when specifying \a signal and the \a method.
    \note The _SIGNAL() and _SLOT() must not contain any parameter values only parameter types.
    \code
        class MyObject : public Object {
            A_OBJECT_OVERRIDE(MyObject, Object, Core)

            A_METHODS(
                A_SLOT(onSignal),
                A_SIGNAL(signal)
            )
        public:
            void signal(bool value);

            void onSignal(bool value) {
                // Do some actions here
                ...
            }
        };
        ...
        MyObject obj1;
        MyObject obj2;

        Object::connect(&obj1, _SIGNAL(signal(bool)), &obj2, _SLOT(onSignal(bool)));
    \endcode
    \note Mehod signal in MyObject class may not have the implementation. It used only in description purposes in A_SIGNAL(signal) macros.

    Signal can also be conected to another signal.
    \code
        MyObject obj1;
        MyObject obj2;

        Object::connect(&obj1, _SIGNAL(signal(bool)), &obj2, _SIGNAL(signal(bool)));
    \endcode
*/
bool Object::connect(Object *sender, const char *signal, Object *receiver, const char *method) {
    PROFILE_FUNCTION();
    if(sender && receiver && signal && method && signal[0] && method[0]) {
        int32_t snd = sender->metaObject()->indexOfSignal(&signal[1]);

        int32_t rcv;
        MetaMethod::MethodType right = MetaMethod::MethodType(method[0] - 0x30);
        if(right == MetaMethod::Slot) {
            rcv = receiver->metaObject()->indexOfSlot(&method[1]);
        } else {
            rcv = receiver->metaObject()->indexOfSignal(&method[1]);
        }

        if(snd > -1 && rcv > -1) {
            Link link;

            link.sender = sender;
            link.signal = snd;
            link.receiver = receiver;
            link.method = rcv;

            if(sender == receiver) {
                std::lock_guard<std::mutex> lock(sender->m_mutex);
                if(!sender->isLinkExist(link)) {
                    sender->m_receivers.push_back(link);
                    sender->m_senders.push_back(link);
                    return true;
                }
            } else {
                std::scoped_lock lock(sender->m_mutex, receiver->m_mutex);
                if(!sender->isLinkExist(link)) {
                    sender->m_receivers.push_back(link);
                    receiver->m_senders.push_back(link);
                    return true;
                }
            }
        }
    }
    return false;
}
/*!
    Disconnects \a signal in object \a sender from \a method in object \a receiver.

    A connection is removed when either of the objects are destroyed.

    disconnect() can be used in three ways:

    Disconnect everything from a specific sender...
    \code
        Object::disconnect(&obj1, 0, 0, 0);
    \endcode
    Disconnect everything connected to a specific signal...
    \code
        Object::disconnect(&obj1, _SIGNAL(signal(bool)), 0, 0);
    \endcode
    Disconnect all connections from the receiver...
    \code
        Object::disconnect(&obj1, 0, &obj3, 0);
    \endcode

    \sa connect()
*/
void Object::disconnect(Object *sender, const char *signal, Object *receiver, const char *method) {
    PROFILE_FUNCTION();
    if(!sender || (signal && !signal[0]) || (method && !method[0])) {
        return;
    }

    LinkList links;
    {
        std::lock_guard<std::mutex> lock(sender->m_mutex);
        links = sender->m_receivers;
    }

    const int32_t signalIndex = signal ? sender->metaObject()->indexOfMethod(&signal[1]) : -1;
    for(const Link &link : links) {
        if(link.sender != sender || (signal && link.signal != signalIndex) ||
           (receiver && link.receiver != receiver) || (method && !receiver)) {
            continue;
        }
        if(method && link.method != receiver->metaObject()->indexOfMethod(&method[1])) {
            continue;
        }

        if(!link.receiver) {
            continue;
        }
        auto removeLink = [&]() {
            auto senderIt = std::find(sender->m_receivers.begin(), sender->m_receivers.end(), link);
            if(senderIt == sender->m_receivers.end()) {
                return;
            }
            sender->m_receivers.erase(senderIt);
            auto receiverIt = std::find(link.receiver->m_senders.begin(), link.receiver->m_senders.end(), link);
            if(receiverIt != link.receiver->m_senders.end()) {
                link.receiver->m_senders.erase(receiverIt);
            }
        };
        if(sender == link.receiver) {
            std::lock_guard<std::mutex> lock(sender->m_mutex);
            removeLink();
        } else {
            std::scoped_lock lock(sender->m_mutex, link.receiver->m_mutex);
            removeLink();
        }
    }
}
/*!
    Marks this object to be deleted.
    This object will be deleted when event loop will call processEvents() method for this object.
*/
void Object::deleteLater() {
    PROFILE_FUNCTION();
    postEvent(new Event(Event::Destroy));
}
/*!
    Returns list of child objects for this object.
*/
const Object::ObjectList &Object::getChildren() const {
    PROFILE_FUNCTION();
    return m_children;
}
/*!
    Returns list of links to receivers objects for this object.
*/
const Object::LinkList &Object::getReceivers() const {
    PROFILE_FUNCTION();
    return m_receivers;
}
/*!
    Returns an object located along the \a path.

    \code
        Object obj1;
        Object obj2;

        obj1.setName("MainObject");
        obj2.setName("TestComponent2");
        obj2.setParent(&obj1);

        // result will contain pointer to obj2
        Object *result = obj1.find("/MainObject/TestComponent2");
    \endcode

    Returns nullptr if no such object.

    \sa findChild()
*/
Object *Object::find(const TString &path) {
    PROFILE_FUNCTION();

    Object *root = this;

    bool found = false;

    for(auto &name : path.split('/')) {
        found = false;

        if(name.isEmpty()) {
            while(root->m_parent != nullptr) {
                root = root->m_parent;
            }
        } else {
            for(const auto &it : root->m_children) {
                if(it->m_name == name) {
                    root = it;
                    found = true;
                    break;
                }
            }
        }
    }

    if(found) {
        return root;
    }

    return nullptr;
}
/*!
    Makes the object a child of \a parent at given \a position.
    \note Please ignore the \a force flag it will be provided by the default.

    \sa parent()
*/
void Object::setParent(Object *parent, int32_t position, bool force) {
    PROFILE_FUNCTION();
    A_UNUSED(force);

    if(parent == this) {
        return;
    }

    if(m_parent) {
        m_parent->removeChild(this);
    }
    if(parent) {
        parent->addChild(this, position);
    }
    m_parent = parent;
}
/*!
    Set object name by provided \a name.
*/
void Object::setName(const TString &name) {
    PROFILE_FUNCTION();
    if(!name.isEmpty() && name != m_name) {
        m_name = name;
        objectNameChanged(name);
    }
}
/*!
    Pushes a \a child object to the internal list of children at given \a position.
*/
void Object::addChild(Object *child, int32_t position) {
    PROFILE_FUNCTION();
    if(child) {
        if(position == -1 || m_children.size() < position) {
            m_children.push_back(child);
        } else {
            m_children.insert(std::next(m_children.begin(), position), child);
        }
    }
}
/*!
    Removes a \a child object from the internal list of children.
*/
void Object::removeChild(Object *child) {
    PROFILE_FUNCTION();
    m_children.remove(child);
}
/*!
    If \a block is true, signals emitted by this object will be discarded (i.e., emitting a signal will not invoke anything connected to it).
*/
void Object::blockSignals(bool block) {
    if(block) {
        m_flags |= BlockSignals;
    } else {
        m_flags &= ~BlockSignals;
    }
}
/*!
    Returns true if emission of signals is blocked; otherwise returns false.
*/
bool Object::isSignalsBlocked() const {
    return m_flags & BlockSignals;
}
/*!
    Send specific \a signal with \a args for all connected receivers.

    For now it places signal directly to receivers queues.
    In case of another signal connected as method this signal will be emitted immediately.

    \note Receiver should be in event loop to process incoming message.

    \sa connect()
*/
void Object::emitSignal(const char *signal, const Variant &args) {
    PROFILE_FUNCTION();
    if(m_flags & BlockSignals) {
        return;
    }

    LinkList recievers;
    {
        std::lock_guard<std::mutex> locker(m_mutex);
        recievers = m_receivers;
    }
    if(recievers.empty()) {
        return;
    }

    int32_t index = metaObject()->indexOfSignal(&signal[1]);

    for(auto &it : recievers) {
        Link *link = &(it);
        if(link->signal == index) {
            const MetaMethod &method = link->receiver->metaObject()->method(link->method);
            if(method.isValid()) {
                if(method.type() == MetaMethod::Signal) {
                    link->receiver->emitSignal(TString(char(method.type() + 0x30) + method.signature()).data(), args);
                } else {
                    if(m_system && link->receiver->m_system &&
                       !m_system->compareTreads(link->receiver->m_system)) { // Queued Connection
                        // Use UUID instead of pointer for safety - sender may be destroyed before event is processed
                        link->receiver->postEvent(new MethodCallEvent(link->method, link->sender->uuid(), args));
                    } else { // Direct call
                        MethodCallEvent e(link->method, link->sender, args);
                        link->receiver->methodCallEvent(&e);
                    }
                    link = nullptr;
                }
            }
        }
    }
}

/*!
    \overload
    Emits the \a signal with two arguments \a first and \a second.

    \sa emitSignal()
 */
void Object::emitSignal(const char *signal, const Variant &first, const Variant &second) {
    VariantList args;
    args.push_back(first);
    args.push_back(second);
    emitSignal(signal, Variant(args));
}

/*!
    \overload
    Emits the \a signal with three arguments \a first, \a second and \a third.

    \sa emitSignal()
 */
void Object::emitSignal(const char *signal, const Variant &first, const Variant &second, const Variant &third) {
    VariantList args;
    args.push_back(first);
    args.push_back(second);
    args.push_back(third);
    emitSignal(signal, Variant(args));
}

/*!
    Place event to internal \a event queue to be processed in event loop.
*/
void Object::postEvent(Event *event) {
    PROFILE_FUNCTION();
    std::lock_guard<std::mutex> locker(m_mutex);
    m_eventQueue.push(event);
}
/*!
    \internal
*/
void Object::processEvents() {
    PROFILE_FUNCTION();

    for(;;) {
        Event *e = nullptr;
        {
            std::lock_guard<std::mutex> locker(m_mutex);
            if(m_eventQueue.empty()) {
                break;
            }
            e = m_eventQueue.front();
            m_eventQueue.pop();
        }

        switch (e->type()) {
            case Event::MethodCall: {
                methodCallEvent(reinterpret_cast<MethodCallEvent *>(e));
            } break;
            case Event::Destroy: {
                delete e;
                delete this;
                return;
            }
            default: {
                event(e);
            } break;
        }
        delete e;
    }
}
/*!
    Abstract event handler.
    Developers should reimplement this method to handle events manually.
    Returns true in case of \a event was handled otherwise return false.
*/
bool Object::event(Event *event) {
    PROFILE_FUNCTION();
    A_UNUSED(event);
    return false;
}
/*!
    This method allows to DESERIALIZE \a data of object like properties, connections and user data.
*/
void Object::loadData(const VariantList &data) {
    A_UNUSED(data);
}
/*!
    This method allows to DESERIALIZE \a data.
    It can be used to DESERIALIZE some specific data like prefabs.
*/
void Object::loadObjectData(const VariantMap &data) {
    A_UNUSED(data);
}
/*!
    This method allows to DESERIALIZE \a data which not present as A_PROPERTY() in object.
*/
void Object::loadUserData(const VariantMap &data) {
    A_UNUSED(data);
}
/*!
    This method allows to SERIALIZE all object data like properties connections and user data.
    Returns serialized data as VariantList.
*/
VariantList Object::saveData() const {
    PROFILE_FUNCTION()

    VariantList result;

    const MetaObject *meta = metaObject();
    result.push_back(meta->name());
    result.push_back(static_cast<int32_t>(uuid()));
    Object *p = parent();
    result.push_back(static_cast<int32_t>(((p) ? p->uuid() : 0)));
    result.push_back(name());

    result.push_back(serializeProperties(meta));
    result.push_back(serializeLinks(meta));
    result.push_back(saveUserData());

    return result;
}
/*!
    This method allows to SERIALIZE data which not present as A_PROPERTY() in object.
    Returns serialized data as VariantMap.
*/
VariantMap Object::saveUserData() const {
    return VariantMap();
}
/*!
    Specify an additional \a type for the object.
    \note Most of the time this method does nothing.
*/
void Object::setType(const TString &type) {
    A_UNUSED(type);
}
/*!
    If \a block is true, the object will be serialized.
    This flag will be applied to all children in hierarchy.
*/
void Object::blockSerialization(bool block) {
    if(block) {
        m_flags |= BlockSerialization;
    } else {
        m_flags &= ~BlockSerialization;
    }

    for(auto it : m_children) {
        it->blockSerialization(block);
    }
}
/*!
    Returns true if the object can be serialized; otherwise returns false.
*/
bool Object::isSerializable() const {
    return !(m_flags & BlockSerialization);
}
/*!
    Returns the value of the object's property by \a name.

    If property not found returns invalid Variant.
    Information of all properties which provided by this object can be found in MetaObject.

    \sa setProperty(), Variant::isValid()
*/
Variant Object::property(const char *name) const {
    PROFILE_FUNCTION();
    const MetaObject *meta = metaObject();
    int index = meta->indexOfProperty(name);
    if(index < 0) { // Check dynamic property
        auto it = std::find(m_dynamicPropertyNames.begin(), m_dynamicPropertyNames.end(), name);
        if(it == m_dynamicPropertyNames.end()) {
            return Variant();
        }

        size_t index = std::distance(m_dynamicPropertyNames.begin(), it);
        return *std::next(m_dynamicPropertyValues.begin(), index);
    }

    return meta->property(index).read(this);
}
/*!
    Sets the property with \a name to \a value.

    If property not found the object adds dynamic property.
    Property must be defined as A_PROPERTY().
    Information of all properties which provided by this object can be found in MetaObject.
    An invalid \a value will bring to deletion of dynamic property.

    \sa property(), Variant::isValid(), dynamicPropertyNames()
*/
void Object::setProperty(const char *name, const Variant &value) {
    PROFILE_FUNCTION();
    const MetaObject *meta = metaObject();
    int index = meta->indexOfProperty(name);
    if(index < 0) {
        TString localName(name);
        auto nameIterator = std::find(m_dynamicPropertyNames.begin(), m_dynamicPropertyNames.end(), localName);
        if(nameIterator != m_dynamicPropertyNames.end()) {
            index = std::distance(m_dynamicPropertyNames.begin(), nameIterator);
        }

        if(!value.isValid()) {
            if(index > -1) { // Remove dynamic property if exists
                auto infoIterator = std::next(m_dynamicPropertyInfo.begin(), index);
                auto valueIterator = std::next(m_dynamicPropertyValues.begin(), index);

                m_dynamicPropertyNames.erase(nameIterator);
                m_dynamicPropertyInfo.erase(infoIterator);
                m_dynamicPropertyValues.erase(valueIterator);
            }
        } else if(!localName.isEmpty()) { // Set a new value
            if(index < 0) {
                m_dynamicPropertyNames.push_back(localName);
                m_dynamicPropertyValues.push_back(value);
                m_dynamicPropertyInfo.push_back(TString());
            } else {
                *std::next(m_dynamicPropertyValues.begin(), index) = value;
            }
        }

        return;
    }

    meta->property(index).write(this, value);
}
/*!
    Adds additional \a info for the dynamic \a property.

    Can be used to store meta information mostly used for the editor.
*/
void Object::setDynamicPropertyInfo(const char *property, const char *info) {
    int index = -1;

    TString localName(property);
    auto nameIterator = std::find(m_dynamicPropertyNames.begin(), m_dynamicPropertyNames.end(), localName);
    if(nameIterator != m_dynamicPropertyNames.end()) {
        index = std::distance(m_dynamicPropertyNames.begin(), nameIterator);
    }

    if(index > -1) {
        *std::next(m_dynamicPropertyInfo.begin(), index) = info;
    }
}
/*!
    Returns an additional information for the dynamic \a property.
*/
TString Object::dynamicPropertyInfo(const char *property) {
    auto it = std::find(m_dynamicPropertyNames.begin(), m_dynamicPropertyNames.end(), property);
    if(it == m_dynamicPropertyNames.end()) {
        return TString();
    }

    int index = std::distance(m_dynamicPropertyNames.begin(), it);
    return *std::next(m_dynamicPropertyInfo.begin(), index);
}
/*!
    Returns the names of all properties that were dynamically added to the object using setProperty()
*/
const StringList &Object::dynamicPropertyNames() const {
    return m_dynamicPropertyNames;
}
/*!
    Returns object which sent signal.
    \note This method returns a valid object only in receiver slot otherwise it's return nullptr
*/
Object *Object::sender() const {
    PROFILE_FUNCTION();
    return m_currentSender;
}
/*!
    Returns System which handles this object.
*/
ObjectSystem *Object::system() const {
    PROFILE_FUNCTION()
    return m_system;
}
/*!
    Method call \a event handler. Can be reimplemented to support different logic.
*/
/*!
    Removes all queued events with the specified sender UUID.
    This is called when a sender object is destroyed to prevent use-after-free
    in queued connections where the event holds the sender's UUID.
*/
void Object::removeEventsForSender(uint32_t senderUuid) {
    if(senderUuid == 0) {
        return;
    }
    std::lock_guard<std::mutex> locker(m_mutex);
    // Create a new queue with events that don't match the sender UUID
    std::queue<Event *> newQueue;
    while(!m_eventQueue.empty()) {
        Event *e = m_eventQueue.front();
        m_eventQueue.pop();
        bool shouldRemove = false;
        if(e->type() == Event::MethodCall) {
            MethodCallEvent *mce = reinterpret_cast<MethodCallEvent *>(e);
            if(mce->senderUuid() == senderUuid) {
                shouldRemove = true;
            }
        }
        if(shouldRemove) {
            delete e;
        } else {
            newQueue.push(e);
        }
    }
    m_eventQueue = newQueue;
}
/*!
    Method call \a event handler. Can be reimplemented to support different logic.
*/
void Object::methodCallEvent(MethodCallEvent *event) {
    // For queued connections, sender may be nullptr if it was destroyed.
    // Try to find the sender by UUID for safe access.
    Object *sender = event->sender();
    if(!sender && event->senderUuid() != 0) {
        sender = ObjectSystem::findObject(event->senderUuid());
    }
    m_currentSender = sender;
    Variant result;
    MetaMethod method = metaObject()->method(event->method());
    if(!method.isValid()) {
        m_currentSender = nullptr;
        return;
    }
    if(!event->args()->isValid()) {
        method.invoke(this, result, 0, nullptr);
    } else if(method.parameterCount() <= 1 || event->args()->type() != MetaType::VARIANTLIST) {
        method.invoke(this, result, 1, event->args());
    } else {
        VariantList values = event->args()->toList();
        std::vector<Variant> args(values.begin(), values.end());
        method.invoke(this, result, static_cast<int>(args.size()), args.data());
    }
    m_currentSender = nullptr;
}
/*!
    \internal
*/
void Object::clearCloneRef() {
    m_cloned = 0;
}
/*!
    \internal
*/
void Object::setSystem(ObjectSystem *system) {
    PROFILE_FUNCTION();
    m_system = system;
    if(m_system) {
        m_system->addObject(this);
    }
}
/*!
    \internal
*/
void Object::deserializeProperties(const VariantMap &data) {
    for(const auto &prop : data) {
        Variant v = prop.second;
        uint32_t type = v.type();
        if(type < MetaType::USERTYPE && type != MetaType::VARIANTLIST && type != MetaType::VARIANTMAP) {
            setProperty(prop.first.data(), v);
        }
    }
}
/*!
    \internal
*/
VariantMap Object::serializeProperties(const MetaObject *meta) const {
    // Save base properties
    StringList propertyNames;
    for(int i = 0; i < meta->propertyCount(); i++) {
        MetaProperty property = meta->property(i);
        if(property.isValid()) {
            propertyNames.push_back(property.name());
        }
    }
    // Save dynamic properties
    propertyNames.insert(propertyNames.end(), m_dynamicPropertyNames.begin(), m_dynamicPropertyNames.end());

    VariantMap properties;
    for(auto &it : propertyNames) {
        Variant v = property(it.data());
        uint32_t type = v.userType();
        if(type < MetaType::USERTYPE && type != MetaType::VARIANTLIST && type != MetaType::VARIANTMAP) {
            properties[it] = v;
        }
    }
    return properties;
}
/*!
    \internal
*/
VariantList Object::serializeLinks(const MetaObject *meta) const {
    VariantList links;
    for(const auto &l : getReceivers()) {
        VariantList link;

        Object *receiver = l.receiver;

        link.push_back(static_cast<int32_t>(uuid()));
        MetaMethod method = meta->method(l.signal);
        link.push_back(Variant(char(method.type() + 0x30) + method.signature()));

        link.push_back(static_cast<int32_t>(receiver->uuid()));
        method = receiver->metaObject()->method(l.method);
        link.push_back(Variant(char(method.type() + 0x30) + method.signature()));

        links.push_back(link);
    }
    return links;
}
/*!
    \internal
*/
bool Object::isLinkExist(const Object::Link &link) const {
    PROFILE_FUNCTION();
    for(const auto &it : m_receivers) {
        if(it == link) {
            return true;
        }
    }
    return false;
}
/*!
    \internal
*/
void Object::enumObjects(Object *object, Object::ObjectList &list) {
    PROFILE_FUNCTION();

    list.push_back(object);

    for(const auto &it : object->getChildren()) {
        enumObjects(it, list);
    }
}
/*!
    \internal
*/
void Object::destroyed() {
    emitSignal(_SIGNAL(destroyed()));
}
/*!
    \internal
*/
void Object::objectNameChanged(const TString &objectName) {
    emitSignal(_SIGNAL(objectNameChanged(TString)), objectName);
}

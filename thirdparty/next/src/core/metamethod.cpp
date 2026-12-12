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

#include "core/metamethod.h"

#include "core/object.h"
#include "core/variant.h"
/*!
    \class MetaMethod
    \brief The MetaMethod provides an interface to retrieve information about object method at runtime.
    \since Next 1.0
    \inmodule Core

    This class is a part of Object-Introspection-Mechanism. MetaMethod provides information about one particular class method.
    Developers are able to retrieve information about method arguments, return types and etc.

    To make methods visible in introspection mechanism, developers must declare those under A_METHODS() macro.
*/
/*!
    \enum MetaMethod::MethodType

    This enum defines base method types.

    \value Method \c Standard method can be invoked. Used for general porposes.
    \value Signal \c Method without impelementation can't be invoked. Used for Signals and Slots mechanism.
    \value Slot \c Very similar to A_METHOD but with special flag to be used for Signals and Slots mechanism.
    \value Static \c This is a static method and doesn't requires an object to call.
*/
/*!
    \typedef MetaMethod::Table::InvokeMem

    Callback which contain address to method for invocation.
*/
/*!
    Constructs MetaMethod object which will contain information provided in a \a table.
*/
MetaMethod::MetaMethod(const Table *table) :
        m_table(table) {
    PROFILE_FUNCTION();
}
/*!
    Returns true if method is valid; otherwise returns false.
*/
bool MetaMethod::isValid() const {
    PROFILE_FUNCTION();
    return (m_table != nullptr);
}
/*!
    Returns a name of method.
*/
const char *MetaMethod::name() const {
    PROFILE_FUNCTION();
    return m_table ? m_table->name : nullptr;
}
/*!
    Returns method signature in text format.
*/
std::string MetaMethod::signature() const {
    PROFILE_FUNCTION();
    if(!m_table) {
        return std::string();
    }
    std::string sig(m_table->name);
    int pos = sig.rfind(':');
    if(pos != -1) {
        sig = sig.substr(pos + 1, sig.size() - pos);
    }
    sig += '(';

    for(int i = 0; i < m_table->argc; ++i) {
        MetaType arg(m_table->types ? m_table->types[i + 1] : nullptr);
        const char *name = arg.name();
        sig += name ? name : "Invalid";
        sig += ',';
    }
    if(m_table->argc > 0) {
        sig[sig.size() - 1] = ')';
    } else {
        sig += ')';
    }

    return sig;
}
/*!
    Returns method signature hash.
*/
int MetaMethod::hash() const {
    return m_table ? m_table->sign : 0;
}
/*!
    Returns a type of method.
*/
MetaMethod::MethodType MetaMethod::type() const {
    PROFILE_FUNCTION();
    return m_table ? m_table->type : Method;
}
/*!
    Returns a return type of method.
*/
MetaType MetaMethod::returnType() const {
    PROFILE_FUNCTION();
    if(m_table && m_table->types) {
        return MetaType(m_table->types[0]);
    }
    return MetaType(nullptr);
}
/*!
    Returns a parameter count of method.
*/
int MetaMethod::parameterCount() const {
    PROFILE_FUNCTION();
    return m_table ? m_table->argc : 0;
}
/*!
    Returns the type of parameter at \a index position.
*/
MetaType MetaMethod::parameterType(int index) const {
    PROFILE_FUNCTION();
    if(!m_table || index < 0 || index >= m_table->argc || !m_table->types) {
        return MetaType(nullptr);
    }
    return MetaType(m_table->types[index + 1]);
}
/*!
    Calls current method for \a object.
    Function recieves an argument count in \a argc parameter and \a args array.
    Function is able to return the result of method invocation in \a returnValue.

    Return true on succssed; otherwise returns false.

    \note Function checks if current method can be invoked.

*/
bool MetaMethod::invoke(void *object, Variant &returnValue, int argc, const Variant *args) const {
    PROFILE_FUNCTION();
    if(m_table && m_table->invoker && m_table->type != Signal) {
         m_table->invoker(object, argc, args, returnValue);
        return true;
    }
    return false;
}
/*!
    Returns method information table.
*/
const MetaMethod::Table *MetaMethod::table() const {
    PROFILE_FUNCTION();
    return m_table;
}

/*!
    \class MethodCallEvent
    \brief MethodCallEvent implements event which contain all necessary information for method invocation.
    \since Next 1.0
    \inmodule Core
*/
MethodCallEvent::MethodCallEvent(int32_t method, Object *sender, const Variant &args) :
        Event(MethodCall),
        m_sender(sender),
        m_senderUuid(sender ? sender->uuid() : 0),
        m_method(method),
        m_args(args) {
    PROFILE_FUNCTION();
}
/*!
    Creates a MethodCallEvent with sender UUID instead of pointer.
    This is safer for queued connections as the sender may be destroyed before the event is processed.
*/
MethodCallEvent::MethodCallEvent(int32_t method, uint32_t senderUuid, const Variant &args) :
        Event(MethodCall),
        m_sender(nullptr),
        m_senderUuid(senderUuid),
        m_method(method),
        m_args(args) {
    PROFILE_FUNCTION();
}
/*!
    Returns the object that sent this event.
    Note: For queued connections, this may return nullptr if the sender was destroyed.
    Use senderUuid() and ObjectSystem::findObject() for safe access.
*/
Object *MethodCallEvent::sender() const {
    PROFILE_FUNCTION();
    return m_sender;
}
/*!
    Returns the UUID of the object that sent this event.
    Use this with ObjectSystem::findObject() for safe access to the sender.
*/
uint32_t MethodCallEvent::senderUuid() const {
    PROFILE_FUNCTION();
    return m_senderUuid;
}
/*!
    Returns an index of method.
*/
int32_t MethodCallEvent::method() const {
    PROFILE_FUNCTION();
    return m_method;
}
/*!
    Returns an arguments array for method invocation.
*/
const Variant *MethodCallEvent::args() const {
    PROFILE_FUNCTION();
    return &m_args;
}

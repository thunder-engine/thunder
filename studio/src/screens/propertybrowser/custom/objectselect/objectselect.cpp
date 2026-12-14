/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "objectselect.h"
#include "objectpicker.h"

#include <components/actor.h>
#include <components/component.h>
#include <components/frame.h>
#include <components/image.h>
#include <components/layout.h>
#include <components/scene.h>

#include <editor/assetconverter.h>
#include <editor/assetmanager.h>

#include <lineedit.h>
#include <button.h>
#include <sprite.h>

#include <engine.h>
#include <log.h>
#include <metaobject.h>
#include <metaproperty.h>
#include <system.h>
#include <url.h>

#include <limits>
#include <stdexcept>

namespace {
    const TString kContentMimeType("text/content");
    const TString kObjectMimeType("text/object");
}

ReferencePropertyEditor::ReferencePropertyEditor() :
        PropertyEdit(),
        m_type(MetaType::INVALID),
        m_resource(false) {

    Widget *container = Widget::createWidget<Widget>("ReferenceContainer", this);
    container->setSize(Vector2(0.0f, 24.0f));
    container->setHorizontalPolicy(Widget::Expanding);
    container->setVerticalPolicy(Widget::Fixed);
    Layout *layout = new Layout;
    layout->setOrientation(Widget::Horizontal);
    layout->setCrossAlignment(Layout::CrossCenter);
    container->setLayout(layout);
    addEditor(container);

    m_icon = Widget::createWidget<Image>("ReferenceAssetIcon", container);
    m_icon->setSize(Vector2(20.0f, 20.0f));
    m_icon->setHorizontalPolicy(Widget::Fixed);
    m_icon->setVerticalPolicy(Widget::Fixed);
    m_icon->setVisible(false);
    layout->addWidget(m_icon);

    m_value = Widget::createWidget<LineEdit>("ReferenceValue", container);
    m_value->setSize(Vector2(0.0f, 24.0f));
    m_value->setHorizontalPolicy(Widget::Expanding);
    m_value->setVerticalPolicy(Widget::Fixed);
    m_value->setEnabled(false);
    layout->addWidget(m_value);

    m_select = Widget::createWidget<Button>("SelectReference", container);
    m_select->setIcon(Engine::loadResource<Sprite>(".editor/properties.png/Target"));
    m_select->setSize(Vector2(24.0f, 24.0f));
    m_select->setHorizontalPolicy(Widget::Fixed);
    m_select->setVerticalPolicy(Widget::Fixed);
    layout->addWidget(m_select);
    connect(m_select, _SIGNAL(clicked()), this, _SLOT(onSelectClicked()));
}

ReferencePropertyEditor::~ReferencePropertyEditor() = default;

void ReferencePropertyEditor::setReferenceType(uint32_t type, bool resource) {
    m_type = type;
    m_resource = resource;
    if(m_icon) {
        m_icon->setVisible(m_resource);
    }
    if(type >= MetaType::USERTYPE || type == MetaType::OBJECT) {
        const char *name = MetaType::name(type);
        m_referenceType = name ? name : "";
        m_referenceType = m_referenceType.trimmed();
        if(!m_referenceType.isEmpty() && m_referenceType.back() == '*') {
            m_referenceType.removeLast();
            m_referenceType = m_referenceType.trimmed();
        }
    }
}

void ReferencePropertyEditor::setObjects(const Object::ObjectList &objects, const TString &property) {
    PropertyEdit::setObjects(objects, property);
    Object *object = editedObject();
    m_scene = dynamic_cast<Scene *>(object);
    if(Actor *actor = dynamic_cast<Actor *>(object)) {
        m_scene = actor->scene();
    } else if(Component *component = dynamic_cast<Component *>(object)) {
        m_scene = component->scene();
    }
    if(object && !property.isEmpty()) {
        m_type = object->property(property.data()).userType();
    }
    const TString hintedType = PropertyEdit::propertyHint(m_hint, "type=");
    if(!hintedType.isEmpty()) {
        m_referenceType = hintedType;
    }
    if(m_referenceType.isEmpty() && object) {
        const int index = object->metaObject()->indexOfProperty(property.data());
        if(index >= 0) {
            m_referenceType = object->metaObject()->property(index).type().name();
            m_referenceType = m_referenceType.trimmed();
            if(!m_referenceType.isEmpty() && m_referenceType.back() == '*') {
                m_referenceType.removeLast();
                m_referenceType = m_referenceType.trimmed();
            }
        }
    }
    auto factory = System::metaFactory(m_referenceType);
    if(factory) {
        m_resource = factory->first->canCastTo("Resource");
    }
    if(m_icon) {
        m_icon->setVisible(m_resource);
    }
}

void ReferencePropertyEditor::setEditorHint(const TString &hint) {
    m_hint = hint;
    const TString editor = PropertyEdit::propertyHint(hint, "editor=");
    if(editor == "Asset") {
        m_resource = true;
    } else if(editor == "Component") {
        m_resource = false;
    }
    TString typeName = PropertyEdit::propertyHint(hint, "type=");
    if(!typeName.isEmpty()) {
        typeName = typeName.trimmed();
        if(typeName.back() == '*') {
            typeName.removeLast();
            typeName = typeName.trimmed();
        }
        m_referenceType = typeName;
    }
    auto factory = System::metaFactory(m_referenceType);
    if(factory && editor != "Asset" && editor != "Component") {
        m_resource = factory->first->canCastTo("Resource");
    }
    if(m_icon) {
        m_icon->setVisible(m_resource);
    }
}

Variant ReferencePropertyEditor::data() const {
    return m_data;
}

void ReferencePropertyEditor::setData(const Variant &data) {
    if(m_data != data) {
        m_data = data;
    }

    if(m_resource) {
        setTemplateData(data);
    } else {
        setObjectData(data);
    }
}

void ReferencePropertyEditor::setObjectData(const Variant &data) {
    TString name("None");

    Object *object = nullptr;
    if(data.userType() == MetaType::INTEGER) {
        object = Engine::findObject(static_cast<uint32_t>(data.toInt()));
    } else {
        object = (data.data() == nullptr) ? nullptr : *(reinterpret_cast<Object **>(data.data()));
    }

    Actor *actor = dynamic_cast<Actor *>(object);
    if(actor) {
        name = actor->name().data();
    } else {
        Component *component = dynamic_cast<Component *>(object);
        if(component) {
            name = component->actor()->name().data();
        }
    }

    m_value->setText(TString("%1 (%2)").arg(name, m_referenceType));
}

void ReferencePropertyEditor::setTemplateData(const Variant &data) {
    TString name("None");

    TString uuid;
    if(data.type() == MetaType::STRING) {
        uuid = data.toString();
    } else {
        Object *object = (data.data() == nullptr) ? nullptr : *(reinterpret_cast<Object **>(data.data()));
        uuid = Engine::reference(object);
    }

    if(!uuid.isEmpty() && Editor::assets()) {
        TString path = Editor::assets()->uuidToPath(uuid);
        name = Url(path).baseName().data();
        AssetConverterSettings *settings = Editor::assets()->fetchSettings(path);
        if(settings) {
            setAssetIcon(settings->icon(settings->destination()));
        } else {
            setAssetIcon(AssetConverterSettings::documentIcon(m_referenceType));
        }
    } else {
        setAssetIcon(AssetConverterSettings::documentIcon(m_referenceType));
    }

    m_value->setText(TString("%1 (%2)").arg(name, m_referenceType));
}

void ReferencePropertyEditor::setAssetIcon(Sprite *sprite) {
    if(!m_icon) {
        return;
    }
    m_icon->setVisible(m_resource);
    m_icon->setSprite(sprite);
}

void ReferencePropertyEditor::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    if(m_value && mixed) {
        m_value->setText(TString());
        m_value->setPlaceholderText("Multiple Values");
    }
    if(m_select) {
        m_select->setEnabled(!mixed);
    }
}

bool ReferencePropertyEditor::onDrop(const TString &mimeType, const TString &data, int x, int y) {
    A_UNUSED(x);
    A_UNUSED(y);
    if(data.isEmpty() || m_mixedValue) {
        return false;
    }

    if(mimeType == kContentMimeType && m_resource && Editor::assets()) {
        for(const TString &path : data.split(';')) {
            if(path.isEmpty()) {
                continue;
            }
            AssetConverterSettings *settings = Editor::assets()->fetchSettings(path);
            if(settings && setSelectedObject(settings)) {
                return true;
            }
        }
    } else if(mimeType == kObjectMimeType && !m_resource) {
        for(const TString &entry : data.split(';')) {
            const int separator = entry.indexOf(':');
            if(separator <= 0) {
                aWarning() << "Ignoring malformed object drag data.";
                continue;
            }

            const TString id = entry.left(separator);
            bool validIdentifier = true;
            for(int i = 0; i < id.length(); ++i) {
                if(id.at(i) < '0' || id.at(i) > '9') {
                    validIdentifier = false;
                    break;
                }
            }
            if(!validIdentifier) {
                aWarning() << "Ignoring malformed object drag data.";
                continue;
            }

            size_t parsedUuid = 0;
            try {
                parsedUuid = id.toLong();
            } catch(const std::invalid_argument &) {
                aWarning() << "Ignoring malformed object drag data.";
                continue;
            } catch(const std::out_of_range &) {
                aWarning() << "Ignoring object drag data with an out-of-range identifier.";
                continue;
            }
            if(parsedUuid > std::numeric_limits<uint32_t>::max()) {
                aWarning() << "Ignoring object drag data with an out-of-range identifier.";
                continue;
            }

            Object *object = Engine::findObject(static_cast<uint32_t>(parsedUuid));
            if(object && setSelectedObject(object)) {
                return true;
            }
        }
    }
    return false;
}

bool ReferencePropertyEditor::setSelectedObject(Object *object) {
    if(!object || !m_value || m_type == MetaType::INVALID ||
       (m_resource && m_type == MetaType::INTEGER)) {
        return false;
    }
    if(m_resource) {
        AssetConverterSettings *settings = dynamic_cast<AssetConverterSettings *>(object);
        if(!settings || !Editor::assets()) {
            return false;
        }
        auto factory = System::metaFactory(settings->info().type);
        if(!m_referenceType.isEmpty() &&
           (!factory || !factory->first->canCastTo(m_referenceType.data()))) {
            return false;
        }
        if(m_type == MetaType::STRING) {
            m_data = Variant(settings->destination());
        } else {
            Resource *resource = Engine::loadResource<Resource>(settings->destination());
            if(!resource) {
                return false;
            }
            m_data = Variant(m_type, &resource);
        }
    } else {
        Actor *actor = dynamic_cast<Actor *>(object);
        if(actor && !m_referenceType.isEmpty()) {
            TString actorType = actor->typeName();
            if(actorType.isEmpty()) {
                actorType = actor->metaObject()->name();
            }
            auto actorFactory = System::metaFactory(actorType);
            if(!actorFactory) {
                actorFactory = System::metaFactory(actor->metaObject()->name());
            }
            if(!actorFactory || !actorFactory->first->canCastTo(m_referenceType.data())) {
                auto requiredFactory = System::metaFactory(m_referenceType);
                if(!requiredFactory || !requiredFactory->first->canCastTo("Component")) {
                    return false;
                }
                object = actor->component(m_referenceType);
                if(!object) {
                    return false;
                }
            }
        }
        TString actualType = object->typeName();
        if(actualType.isEmpty()) {
            actualType = object->metaObject()->name();
        }
        auto actualFactory = System::metaFactory(actualType);
        if(!m_referenceType.isEmpty() &&
           (!actualFactory || !actualFactory->first->canCastTo(m_referenceType.data()))) {
            return false;
        }
        if(m_type == MetaType::INTEGER) {
            m_data = Variant(static_cast<int>(object->uuid()));
        } else {
            m_data = Variant(m_type, &object);
        }
    }
    setData(m_data);
    editFinished();
    return true;
}

void ReferencePropertyEditor::onSelectClicked() {
    ObjectPicker *picker = ObjectPicker::instance();
    if(picker) {
        disconnect(picker, _SIGNAL(objectSelected(Object *)), nullptr, nullptr);
        disconnect(picker, _SIGNAL(clearRequested()), nullptr, nullptr);

        connect(picker, _SIGNAL(objectSelected(Object *)), this, _SLOT(onObjectSelected(Object *)));
        connect(picker, _SIGNAL(clearRequested()), this, _SLOT(onClearRequested()));

        if(!picker->open(m_select, m_resource, m_referenceType, m_scene)) {
            aWarning() << "Unable to open object picker for" << propertyName();
        }
    }
}

void ReferencePropertyEditor::onObjectSelected(Object *object) {
    if(!setSelectedObject(object)) {
        aWarning() << "Selected object is not compatible with property" << propertyName();
    }
}

void ReferencePropertyEditor::onClearRequested() {
    if(m_type == MetaType::STRING) {
        setData(Variant(TString()));
    } else if(m_type == MetaType::INTEGER) {
        setData(Variant(0));
    } else {
        Object *object = nullptr;
        setData(Variant(m_type, &object));
    }
    editFinished();
}

PropertyEdit *ReferencePropertyEditor::createEditor(uint32_t type, const TString &editor) {
    if(editor == "Asset") {
        ReferencePropertyEditor *result = new ReferencePropertyEditor();
        result->setReferenceType(type, true);
        return result;
    } else if(editor == "Component") {
        ReferencePropertyEditor *result = new ReferencePropertyEditor();
        result->setReferenceType(type, false);
        return result;
    }
    return nullptr;
}

/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "arrayedit.h"

#include <button.h>
#include <frame.h>
#include <layout.h>
#include <label.h>

#include <log.h>
#include <metatype.h>
#include <system.h>

#include <algorithm>
#include <iterator>
#include <vector>

ArrayPropertyEditor::ArrayPropertyEditor() : PropertyEdit() {
    setSize(Vector2(0.0f, 0.0f));
    setVerticalPolicy(Widget::Preferred);
    editorLayout()->setCrossAlignment(Layout::CrossStart);
    m_itemsArea = Widget::createWidget<Frame>("ArrayItems", this);
    if(m_itemsArea) {
        m_itemsArea->setHorizontalPolicy(Widget::Expanding);
        m_itemsArea->setVerticalPolicy(Widget::Preferred);
        m_itemsLayout = new Layout;
        m_itemsLayout->setOrientation(Widget::Vertical);
        m_itemsLayout->setSpacing(1);
        m_itemsArea->setLayout(m_itemsLayout);
        editorLayout()->addWidget(m_itemsArea);
    }
    m_addButton = Widget::createWidget<Button>("AddArrayItem", this);
    if(m_addButton) {
        m_addButton->setIcon(Engine::loadResource<Sprite>(".engine/ui.png/Plus"));
        m_addButton->setIconSize(Vector2(12.0f));
        m_addButton->setSize(Vector2(24.0f));
        m_addButton->setHorizontalPolicy(Widget::Fixed);
        m_addButton->setVerticalPolicy(Widget::Fixed);
        editorLayout()->addWidget(m_addButton);
        connect(m_addButton, _SIGNAL(clicked()), this, _SLOT(onAddItem()));
    }
}

void ArrayPropertyEditor::setObjects(const Object::ObjectList &objects, const TString &property) {
    PropertyEdit::setObjects(objects, property);
    Object *object = editedObject();
    const int index = object ? object->metaObject()->indexOfProperty(property.data()) : -1;
    if(index >= 0) {
        TString typeName = object->metaObject()->property(index).type().name();
        if(typeName.size() >= 2 && typeName.right(2) == "[]") {
            typeName = typeName.left(typeName.length() - 2).trimmed();
            if(!typeName.isEmpty() && typeName.back() == '*') {
                typeName.removeLast();
                typeName = typeName.trimmed();
                const uint32_t baseType = MetaType::type(typeName.data());
                m_itemType = baseType == MetaType::INVALID ? MetaType::INVALID : baseType + 1;
            } else {
                m_itemType = MetaType::type(typeName.data());
            }
        }
    }
}

void ArrayPropertyEditor::setEditorHint(const TString &hint) {
    m_hint = hint;
    const TString itemEditor = PropertyEdit::propertyHint(hint, "itemEditor=");
    if(m_label) {
        m_label->setSize(Vector2(itemEditor.isEmpty() ? 144.0f : 70.0f, 24.0f));
    }
    TString typeName = PropertyEdit::propertyHint(hint, "type=");
    typeName = typeName.trimmed();
    if(!typeName.isEmpty() && typeName.back() == '*') {
        typeName.removeLast();
        typeName = typeName.trimmed();
        const uint32_t baseType = MetaType::type(typeName.data());
        m_itemType = baseType == MetaType::INVALID ? MetaType::INVALID : baseType + 1;
    } else if(!typeName.isEmpty()) {
        m_itemType = MetaType::type(typeName.data());
    }
}

Variant ArrayPropertyEditor::data() const {
    VariantList values;
    for(const PropertyEdit *control : m_items) {
        Variant value = control->data();
        if(!value.isValid()) {
            return Variant();
        }
        values.push_back(value);
    }
    return Variant(values);
}

void ArrayPropertyEditor::setData(const Variant &data) {
    clearItems();
    const VariantList values = data.toList();
    if(!values.empty()) {
        m_itemType = values.front().userType();
    }
    for(const Variant &value : values) {
        addItem(value);
    }
}

void ArrayPropertyEditor::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    if(m_addButton) {
        m_addButton->setEnabled(!mixed);
    }
    for(Button *button : m_removeButtons) {
        button->setEnabled(!mixed);
    }
    for(PropertyEdit *control : m_items) {
        control->setMixedValue(mixed);
    }
}

TString ArrayPropertyEditor::itemEditorName() const {
    const TString editor = PropertyEdit::propertyHint(m_hint, "itemEditor=");
    if(!editor.isEmpty()) {
        return editor;
    }
    if(!PropertyEdit::propertyHint(m_hint, "enum=").isEmpty()) {
        return "Enum";
    }
    switch(m_itemType) {
        case MetaType::BOOLEAN: return "Boolean";
        case MetaType::INTEGER: return "Integer";
        case MetaType::FLOAT: return "Float";
        case MetaType::STRING: return "String";
        case MetaType::VECTOR2: return "Vector2";
        case MetaType::VECTOR3: return "Vector3";
        case MetaType::VECTOR4: return "Vector4";
        default: break;
    }
    const char *name = MetaType::name(m_itemType);
    TString typeName = name ? name : "";
    typeName = typeName.trimmed();
    if(!typeName.isEmpty() && typeName.back() == '*') {
        typeName.removeLast();
        typeName = typeName.trimmed();
    }
    auto factory = System::metaFactory(typeName);
    if(factory) {
        return factory->first->canCastTo("Resource") ? TString("Asset") : TString("Component");
    }
    return TString();
}

Variant ArrayPropertyEditor::defaultValue() const {
    if(m_itemType == MetaType::BOOLEAN) {
        return Variant(false);
    }
    if(m_itemType == MetaType::INTEGER) {
        return Variant(0);
    }
    if(m_itemType == MetaType::FLOAT) {
        return Variant(0.0f);
    }
    if(m_itemType == MetaType::STRING) {
        return Variant(TString());
    }
    if(m_itemType == MetaType::VECTOR2) {
        return Variant(Vector2());
    }
    if(m_itemType == MetaType::VECTOR3) {
        return Variant(Vector3());
    }
    if(m_itemType == MetaType::VECTOR4) {
        return Variant(Vector4());
    }
    if(m_itemType > MetaType::USERTYPE) {
        Object *object = nullptr;
        return Variant(m_itemType, &object);
    }
    return Variant();
}

void ArrayPropertyEditor::addItem(const Variant &value) {
    if(!m_itemsArea || !m_itemsLayout) {
        return;
    }
    Frame *row = Widget::createWidget<Frame>("ArrayItem", m_itemsArea);
    row->setHorizontalPolicy(Widget::Expanding);
    row->setVerticalPolicy(Widget::Preferred);
    Layout *layout = new Layout;
    layout->setOrientation(Widget::Horizontal);
    layout->setSpacing(1);
    row->setLayout(layout);

    const TString editorName = itemEditorName();
    PropertyEdit *control = PropertyEdit::constructEditor(value.userType(), editorName);
    if(!control) {
        delete control;
        row->deleteLater();
        aWarning() << "No array item editor is registered for" << editorName << "on" << propertyName();
        return;
    }
    layout->addWidget(control);
    Button *remove = Widget::createWidget<Button>("RemoveArrayItem", row);
    if(!remove) {
        aError() << "Unable to create an array item remove button for" << propertyName();
        delete control;
        row->deleteLater();
        return;
    }
    Object::ObjectList objects;
    if(Object *object = editedObject()) {
        objects.push_back(object);
    }
    control->setObjects(objects, TString());
    control->setEditorHint(m_hint);
    control->setData(value);
    control->setMixedValue(m_mixedValue);
    connect(control, _SIGNAL(dataChanged()), this, _SLOT(onItemFinished()));
    connect(control, _SIGNAL(editFinished()), this, _SLOT(onItemFinished()));
    m_items.push_back(control);

    remove->setIcon(Engine::loadResource<Sprite>(".engine/ui.png/Minus"));
    remove->setIconSize(Vector2(12.0f));
    remove->setSize(Vector2(24.0f));
    remove->setHorizontalPolicy(Widget::Fixed);
    remove->setVerticalPolicy(Widget::Fixed);
    layout->addWidget(remove);
    m_removeButtons.push_back(remove);
    connect(remove, _SIGNAL(clicked()), this, _SLOT(onRemoveItem()));
    m_itemsLayout->addWidget(row);
}

void ArrayPropertyEditor::clearItems() {
    if(!m_itemsArea || !m_itemsLayout) {
        return;
    }
    std::vector<Widget *> rows(m_itemsArea->childWidgets().begin(),
                               m_itemsArea->childWidgets().end());
    for(Widget *row : rows) {
        m_itemsLayout->removeWidget(row);
        row->setParent(nullptr);
        row->deleteLater();
    }
    m_items.clear();
    m_removeButtons.clear();
}

void ArrayPropertyEditor::onAddItem() {
    Variant value = defaultValue();
    if(!value.isValid() && itemEditorName().isEmpty()) {
        aWarning() << "Array element type is not supported for property" << propertyName();
        return;
    }
    addItem(value);
    editFinished();
}

void ArrayPropertyEditor::onRemoveItem() {
    Button *button = dynamic_cast<Button *>(sender());
    auto it = std::find(m_removeButtons.begin(), m_removeButtons.end(), button);
    if(it == m_removeButtons.end()) {
        return;
    }
    const size_t index = static_cast<size_t>(std::distance(m_removeButtons.begin(), it));
    Widget *row = button->parentWidget();
    m_itemsLayout->removeWidget(row);
    row->setParent(nullptr);
    row->deleteLater();
    m_items.erase(m_items.begin() + index);
    m_removeButtons.erase(it);
    editFinished();
}

void ArrayPropertyEditor::onItemFinished() {
    PropertyEdit *control = dynamic_cast<PropertyEdit *>(sender());
    if(control && !control->data().isValid()) {
        aWarning() << "Invalid array item value for property" << propertyName();
        return;
    }
    editFinished();
}

PropertyEdit *ArrayPropertyEditor::createEditor(uint32_t type, const TString &editor) {
    if(type == MetaType::VARIANTLIST || editor == "Array") {
        return new ArrayPropertyEditor();
    }
    return nullptr;
}

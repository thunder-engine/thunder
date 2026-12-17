/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "vector4edit.h"

#include <components/lineedit.h>
#include <components/layout.h>
#include <components/label.h>

#include <log.h>
#include <metatype.h>

#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>

Vector4Edit::Vector4Edit() :
        PropertyEdit(),
        m_type(MetaType::INVALID),
        m_exactValues{} {
    if(m_editorLayout) {
        m_editorLayout->setSpacing(0);
    }
    if(m_label) {
        m_label->setMargin(Vector4(0.0f, 4.0f, 0.0f, 0.0f));
    }

    static const Vector4 colors[] = {
        Vector4(0.776f, 0.157f, 0.157f, 1.0f),
        Vector4(0.18f, 0.49f, 0.2f, 1.0f),
        Vector4(0.0f, 0.47f, 0.74f, 1.0f),
        Vector4(1.0f),
    };
    static const char *names[] = {
        "VectorX",
        "VectorY",
        "VectorZ",
        "VectorW"
    };
    for(int i = 0; i < 4; ++i) {
        LineEdit *value = Widget::createWidget<LineEdit>(names[i], this);
        if(value) {
            value->setSize(Vector2(0.0f, 24.0f));
            value->setSelectAllOnFocus(true);
            value->setBorder(Vector4(0.0f, 0.0f, 0.0f, 4.0f));
            value->setBorderColor(colors[i]);

            addEditor(value);
            connect(value, _SIGNAL(focusOut()), this, _SLOT(onValueFocusOut()));
            connect(value, _SIGNAL(editingFinished()), this, _SLOT(onEditingFinished()));
            connect(value, _SIGNAL(focusIn()), this, _SLOT(onValueFocusIn()));
            m_values.push_back(value);
        }
    }

    setComponents(MetaType::VECTOR2);
}

Variant Vector4Edit::data() const {
    if(m_values.size() != 4) {
        return Variant();
    }
    const int count = m_type == MetaType::VECTOR2 ? 2 :
                      (m_type == MetaType::VECTOR3 ? 3 :
                       (m_type == MetaType::VECTOR4 ? 4 : 0));
    if(count == 0) {
        return Variant();
    }
    float values[4] = {};
    for(int i = 0; i < count; ++i) {
        const size_t index = static_cast<size_t>(i);
        const TString displayValue(formatVectorValue(m_exactValues[index], false));
        if(Widget::focusWidget() == m_values[index] ||
           m_values[index]->text() != displayValue) {
            if(!parseFloat(m_values[index]->text(), values[i])) {
                return Variant();
            }
        } else {
            values[i] = m_exactValues[index];
        }
    }
    switch(m_type) {
        case MetaType::VECTOR2: return Variant(Vector2(values[0], values[1]));
        case MetaType::VECTOR3: return Variant(Vector3(values[0], values[1], values[2]));
        case MetaType::VECTOR4: return Variant(Vector4(values[0], values[1], values[2], values[3]));
        default: break;
    }
    return Variant();
}

void Vector4Edit::setData(const Variant &data) {
    if(!data.isValid() || m_values.size() != 4) {
        return;
    }
    setComponents(data.userType());
    float values[4] = {};
    if(m_type == MetaType::VECTOR2) {
        const Vector2 value = data.toVector2();
        values[0] = value.x;
        values[1] = value.y;
    } else if(m_type == MetaType::VECTOR3) {
        const Vector3 value = data.toVector3();
        values[0] = value.x;
        values[1] = value.y;
        values[2] = value.z;
    } else if(m_type == MetaType::VECTOR4) {
        const Vector4 value = data.toVector4();
        values[0] = value.x;
        values[1] = value.y;
        values[2] = value.z;
        values[3] = value.w;
    } else {
        return;
    }
    for(size_t i = 0; i < m_values.size(); ++i) {
        m_exactValues[i] = values[i];
        setValueText(i, Widget::focusWidget() == m_values[i]);
    }
}

void Vector4Edit::setComponents(uint32_t type) {
    if(m_type == type) {
        return;
    }
    m_type = type;
    const size_t visibleCount = type == MetaType::VECTOR2 ? 2 :
                                (type == MetaType::VECTOR3 ? 3 :
                                 (type == MetaType::VECTOR4 ? 4 : 0));
    for(size_t i = 0; i < m_values.size(); ++i) {
        m_values[i]->setVisible(i < visibleCount);
    }
    for(LineEdit *value : m_values) {
        value->setStyle("border-radius: 0px;");
    }
    if(!m_values.empty()) {
        m_values.front()->setStyle("border-radius: 4px 0px 0px 4px;");
    }
    if(visibleCount > 0) {
        m_values[visibleCount - 1]->setStyle(
            visibleCount == 1 ? "border-radius: 4px;" : "border-radius: 0px 4px 4px 0px;");
    }
}

void Vector4Edit::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    for(LineEdit *value : m_values) {
        value->setPlaceholderText(mixed ? "Multiple Values" : TString());
        if(mixed) {
            value->setText(TString());
        }
    }
}

void Vector4Edit::onEditingFinished() {
    if(!data().isValid()) {
        aWarning() << "Invalid vector value for property" << propertyName();
        return;
    }
    editFinished();
}

void Vector4Edit::setValueText(size_t index, bool precise) {
    if(index < m_values.size()) {
        const TString text(formatVectorValue(m_exactValues[index], precise));
        if(m_values[index]->text() != text) {
            m_values[index]->setText(text);
        }
    }
}

void Vector4Edit::onValueFocusIn() {
    Widget *focused = Widget::focusWidget();
    for(size_t i = 0; i < m_values.size(); ++i) {
        if(focused == m_values[i] &&
           m_values[i]->text() == formatVectorValue(m_exactValues[i], false)) {
            setValueText(i, true);
            return;
        }
    }
}

void Vector4Edit::updateValueFromText(size_t index) {
    float value = 0.0f;
    if(index < m_values.size() && parseFloat(m_values[index]->text(), value)) {
        m_exactValues[index] = value;
        setValueText(index, false);
    }
}

void Vector4Edit::onValueFocusOut() {
    LineEdit *value = dynamic_cast<LineEdit *>(sender());
    for(size_t i = 0; i < m_values.size(); ++i) {
        if(m_values[i] == value) {
            updateValueFromText(i);
            return;
        }
    }
}

PropertyEdit *Vector4Edit::createEditor(uint32_t type, const TString &editor) {
    if(type == MetaType::VECTOR2 || type == MetaType::VECTOR3 || type == MetaType::VECTOR4) {
        return new Vector4Edit();
    }
    return nullptr;
}

TString Vector4Edit::formatVectorValue(float value, bool precise) {
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    if(precise) {
        stream << std::setprecision(std::numeric_limits<float>::max_digits10) << value;
    } else {
        stream << std::fixed << std::setprecision(2) << value;
    }

    std::string text = stream.str();
    if(!precise) {
        while(!text.empty() && text.back() == '0') {
            text.pop_back();
        }
        if(!text.empty() && text.back() == '.') {
            text.pop_back();
        }
        if(text == "-0") {
            text = "0";
        }
    }
    return TString(text);
}

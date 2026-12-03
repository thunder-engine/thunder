/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "localeedit.h"

#include <components/button.h>
#include <components/menu.h>
#include <log.h>

#include <vector>

namespace {

struct LocaleChoice {
    const char *code;
    const char *label;
};

const LocaleChoice kLocales[] = {
    {"en", "English"},
    {"fr", "French"},
    {"de", "German"},
    {"ru", "Russian"},
    {"zh-Hans", "Chinese (Simplified)"},
    {"zh-Hant", "Chinese (Traditional)"}
};

}

LocalePropertyEditor::LocalePropertyEditor() : PropertyEdit() {
    m_button = Widget::createWidget<Button>("LocaleValue", this);
    if(!m_button) {
        aError() << "Unable to create the locale property editor button.";
        return;
    }
    m_menu = Widget::createWidget<Menu>("LocaleChoices", m_button);
    if(!m_menu) {
        aError() << "Unable to create the locale property editor menu.";
        return;
    }
    m_button->setSize(Vector2(0.0f, 24.0f));
    m_button->setSubWidget(m_menu);
    addEditor(m_button);
    for(const LocaleChoice &locale : kLocales) {
        m_menu->addAction(locale.label);
        m_values.push_back(locale.code);
    }
    connect(m_button, _SIGNAL(clicked()), this, _SLOT(onButtonClicked()));
    connect(m_menu, _SIGNAL(triggered(int)), this, _SLOT(onMenuTriggered(int)));
}

Variant LocalePropertyEditor::data() const {
    return Variant(m_value);
}

void LocalePropertyEditor::setData(const Variant &data) {
    if(data.isValid()) {
        m_value = data.toString();
        if(m_value.isEmpty()) {
            m_value = "en";
        }
        updateLabel();
    }
}

void LocalePropertyEditor::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    updateLabel();
}

void LocalePropertyEditor::updateLabel() {
    if(!m_button) {
        return;
    }
    if(m_mixedValue) {
        m_button->setText("Multiple Values");
        return;
    }
    for(size_t i = 0; i < m_values.size(); ++i) {
        if(m_values[i] == m_value || m_value.startsWith(m_values[i] + "-")) {
            m_button->setText(kLocales[i].label);
            return;
        }
    }
    m_button->setText(m_value);
}

void LocalePropertyEditor::onButtonClicked() {
    if(m_menu) {
        m_menu->show(Vector2());
    }
}

void LocalePropertyEditor::onMenuTriggered(int index) {
    if(index >= 0 && static_cast<size_t>(index) < m_values.size()) {
        m_value = m_values[static_cast<size_t>(index)];
        updateLabel();
        editFinished();
    }
}

PropertyEdit *LocalePropertyEditor::createEditor(uint32_t type, const TString &editor) {
    if(editor == "Locale") {
        return new LocalePropertyEditor();
    }
    return nullptr;
}

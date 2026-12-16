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
#include "agenttypeedit.h"

#include <combobox.h>
#include <menu.h>

#include <navigationsystem.h>

AgentTypePropertyEdit::AgentTypePropertyEdit() :
        PropertyEdit(),
        m_button(Widget::createWidget<ComboBox>("AgentTypeValue", this)),
        m_menu(m_button ? m_button->findChild<Menu *>() : nullptr),
        m_value(0) {
    if(m_button && m_menu) {
        m_button->setSize(Vector2(0.0f, 24.0f));
        addEditor(m_button);
        m_menu->clear();
        connect(m_menu, _SIGNAL(triggered(int)), this, _SLOT(onMenuTriggered(int)));
    }
}

Variant AgentTypePropertyEdit::data() const {
    return Variant(m_value);
}

void AgentTypePropertyEdit::setData(const Variant &data) {
    if(data.isValid()) {
        m_value = data.toInt();
        updateLabel();
    }
}

void AgentTypePropertyEdit::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    updateLabel();
}

void AgentTypePropertyEdit::setObjects(const Object::ObjectList &objects, const TString &property) {
    PropertyEdit::setObjects(objects, property);
    if(!m_menu) {
        return;
    }

    m_menu->clear();
    const int count = NavigationSystem::agentTypeCount();
    for(int i = 0; i < count; ++i) {
        m_menu->addAction(NavigationSystem::agentType(i).name);
        m_menu->setItemState(i, true, true, i == m_value);
    }
    if(m_button) {
        m_button->setEnabled(count > 0);
    }
    updateLabel();
}

void AgentTypePropertyEdit::updateLabel() {
    if(!m_button) {
        return;
    }
    if(m_mixedValue) {
        m_button->setText("Multiple Values");
    } else if(m_value >= 0 && m_value < NavigationSystem::agentTypeCount()) {
        m_button->setText(NavigationSystem::agentType(m_value).name);
    } else {
        m_button->setText("Invalid Agent Type");
    }

    if(m_menu) {
        const int count = NavigationSystem::agentTypeCount();
        for(int i = 0; i < count; ++i) {
            m_menu->setItemState(i, true, true, !m_mixedValue && i == m_value);
        }
    }
}

void AgentTypePropertyEdit::onMenuTriggered(int index) {
    if(index < 0 || index >= NavigationSystem::agentTypeCount() || index == m_value) {
        return;
    }

    m_value = index;
    updateLabel();
    editFinished();
}

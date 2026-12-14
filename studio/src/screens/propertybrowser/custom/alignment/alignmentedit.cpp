/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "alignmentedit.h"

#include <components/button.h>
#include <components/layout.h>

#include <algorithm>
#include <iterator>

AlignmentPropertyEditor::AlignmentPropertyEditor() {
    static const char *names[] = {"L", "C", "R", "T", "M", "B"};
    static const int bits[] = {1, 2, 4, 16, 32, 64};
    for(size_t i = 0; i < 6; ++i) {
        Button *button = Widget::createWidget<Button>("PropertyFlag", this);
        if(!button) {
            continue;
        }
        button->setText(names[i]);
        button->setCheckable(true);
        button->setSize(Vector2(26.0f, 24.0f));
        button->setHorizontalPolicy(Widget::Fixed);
        button->setVerticalPolicy(Widget::Fixed);
        editorLayout()->addWidget(button);
        m_buttons.push_back(button);
        m_bits.push_back(bits[i]);
        connect(button, _SIGNAL(toggled(bool)), this, _SLOT(onToggled(bool)));
    }
}

Variant AlignmentPropertyEditor::data() const {
    return Variant(m_value);
}

void AlignmentPropertyEditor::setData(const Variant &data) {
    if(!data.isValid()) {
        return;
    }
    m_value = data.toInt();
    for(size_t i = 0; i < m_buttons.size(); ++i) {
        m_buttons[i]->blockSignals(true);
        m_buttons[i]->setChecked((m_value & m_bits[i]) != 0);
        m_buttons[i]->blockSignals(false);
    }
}

void AlignmentPropertyEditor::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    for(Button *button : m_buttons) {
        button->setEnabled(!mixed);
    }
}

void AlignmentPropertyEditor::onToggled(bool checked) {
    Button *button = dynamic_cast<Button *>(sender());
    auto it = std::find(m_buttons.begin(), m_buttons.end(), button);
    if(it == m_buttons.end()) {
        return;
    }
    const size_t index = static_cast<size_t>(std::distance(m_buttons.begin(), it));
    if(checked) {
        const size_t groupStart = index < 3 ? 0 : 3;
        for(size_t i = groupStart; i < groupStart + 3; ++i) {
            if(i != index) {
                m_buttons[i]->blockSignals(true);
                m_buttons[i]->setChecked(false);
                m_buttons[i]->blockSignals(false);
            }
        }
    }
    m_value = 0;
    for(size_t i = 0; i < m_buttons.size(); ++i) {
        if(m_buttons[i]->isChecked()) {
            m_value |= m_bits[i];
        }
    }
    editFinished();
}

PropertyEdit *AlignmentPropertyEditor::createEditor(uint32_t type, const TString &editor) {
    if(editor == "Alignment") {
        return new AlignmentPropertyEditor();
    }
    return nullptr;
}

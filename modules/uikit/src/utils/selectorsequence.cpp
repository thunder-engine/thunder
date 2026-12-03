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
#include "utils/selectorsequence.h"

SequenceSelector::SequenceSelector() {
    m_selectorType = Selector::SelectorSequence;
    m_stateIndex = 0;
}

SequenceSelector::~SequenceSelector() {
    for(auto it : m_selectors) {
        delete it;
    }
}

void SequenceSelector::appendSelector(Selector *s) {
    if(!s) {
        return;
    }
    m_selectors.push_back(s);
}

bool SequenceSelector::isMeet(Widget *widget) const {
    m_stateIndex = 0;
    for(const auto &s : m_selectors) {
        if(!s->isMeet(widget)) {
            return false;
        } else {
            if(m_stateIndex == 0) {
                m_stateIndex = s->stateIndex();
            }
        }
    }
    return true;
}

bool SequenceSelector::isBaseSelector() const {
    return false;
}

SelectorWeight SequenceSelector::weight() const {
    SelectorWeight weight;
    for(const auto &selector : m_selectors) {
        weight += selector->weight();
    }
    return weight;
}

int SequenceSelector::stateIndex() const {
    return m_stateIndex;
}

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
#include "utils/attributeselector.h"

#include "components/widget.h"

#include <sstream>

AttributeSelector::AttributeSelector(const TString &key, const TString &value, AttributeFilterRule rule) {
    m_key = key;
    m_value = value;
    m_filterRule = rule;
    m_selectorType = Selector::AttributeSelector;
}

bool AttributeSelector::isMeet(Widget *widget) const {
    TString key = m_key;

    if(key.isEmpty()) {
        return false;
    }

    const MetaObject *meta = widget->metaObject();

    int32_t index = meta->indexOfProperty(key.data());
    if(index < 0) {
        return false;
    }

    TString propertyValue = meta->property(index).read(widget).toString();

    switch(m_filterRule) {
        case AttributeSelector::Equal: return (propertyValue == m_value);
        case AttributeSelector::DashMatch: {
            if(propertyValue == m_value) {
                return true;
            }
            return propertyValue.size() > m_value.size() &&
                    propertyValue.indexOf(m_value) == 0 &&
                    propertyValue[m_value.size()] == '-';
        }
        case AttributeSelector::Prefix:
            return !m_value.isEmpty() && propertyValue.indexOf(m_value) == 0;
        case AttributeSelector::Suffix: {
            if(m_value.isEmpty()) {
                return false;
            }
            const int index = propertyValue.lastIndexOf(m_value);
            return index >= 0 && index + m_value.length() == propertyValue.length();
        }
        case AttributeSelector::Include: {
            if(m_value.isEmpty()) {
                return false;
            }

            std::istringstream stream(propertyValue.toStdString());
            const std::string expected = m_value.toStdString();
            std::string token;
            while(stream >> token) {
                if(token == expected) {
                    return true;
                }
            }
            return false;
        }
        case AttributeSelector::Substring:
            return !m_value.isEmpty() && propertyValue.indexOf(m_value) != -1;
        case AttributeSelector::NoRule: return true;
        default: return false;
    }
}

bool AttributeSelector::isBaseSelector() const {
    return true;
}

SelectorWeight AttributeSelector::weight() const {
    return {0, 1, 0};
}

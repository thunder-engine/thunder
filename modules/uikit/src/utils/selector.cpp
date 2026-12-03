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
#include "utils/selector.h"

Selector::Selector() {
}

Selector::~Selector() {
}

inline const TString &Selector::ruleData() const {
    return m_ruleData;
}

void Selector::setRuleData(const TString &data) {
    m_ruleData = data;
    m_ruleDataMap.clear();
}

std::map<TString, TString> &Selector::ruleDataMap() {
    if(m_ruleDataMap.empty()) {
        m_ruleData = m_ruleData.trimmed();

        auto keyValues = splitButSkipBrackets(m_ruleData.toStdString(), ';');

        for(const auto &pair : keyValues) {
            auto keyAndValue = splitButSkipBrackets(pair.toStdString(), ':');

            if(keyAndValue.size() < 2) {
                continue;
            }
            m_ruleDataMap[keyAndValue[0].trimmed()] = keyAndValue[1].trimmed();
        }
    }

    return m_ruleDataMap;
}

Selector::SelectorType Selector::type() {
    return m_selectorType;
}

const TString &Selector::hostCSSFilePath() const {
    return m_hostCSSFilePath;
}

void Selector::setHostCSSFilePath(const TString &path) {
    m_hostCSSFilePath = path;
}

int Selector::stateIndex() const {
    return 0;
}

std::vector<TString> Selector::splitButSkipBrackets(const std::string &s, char separator) {
    std::vector<TString> container;
    size_t length = s.length();
    size_t i = 0, start = 0;
    size_t bracketDepth = 0;
    char quote = 0;
    bool escaped = false;

    for (; i < length; i++) {
        const char c = s[i];
        if(quote) {
            if(escaped) {
                escaped = false;
            } else if(c == '\\') {
                escaped = true;
            } else if(c == quote) {
                quote = 0;
            }
            continue;
        }

        if(c == '"' || c == '\'') {
            quote = c;
        } else if(c == '(' || c == '[' || c == '{') {
            ++bracketDepth;
        } else if((c == ')' || c == ']' || c == '}') && bracketDepth) {
            --bracketDepth;
        } else if(c == separator && bracketDepth == 0) {
            container.push_back(s.substr(start, i - start));
            start = i + 1;
        }
    }

    container.push_back(s.substr(start));
    return container;
}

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
#ifndef SELECTOR_H
#define SELECTOR_H

#include <cstdint>
#include <map>
#include <astring.h>

class Widget;

struct SelectorWeight {
    std::uint64_t ids;
    std::uint64_t classes;
    std::uint64_t types;
    bool inlineStyle;

    SelectorWeight(std::uint64_t idCount = 0, std::uint64_t classCount = 0, std::uint64_t typeCount = 0, bool isInline = false) :
            ids(idCount),
            classes(classCount),
            types(typeCount),
            inlineStyle(isInline) {
    }

    SelectorWeight &operator+=(const SelectorWeight &other) {
        ids += other.ids;
        classes += other.classes;
        types += other.types;
        inlineStyle = inlineStyle || other.inlineStyle;
        return *this;
    }

    bool operator>(const SelectorWeight &other) const {
        if(inlineStyle != other.inlineStyle) {
            return inlineStyle;
        }
        if(ids != other.ids) {
            return ids > other.ids;
        }
        if(classes != other.classes) {
            return classes > other.classes;
        }
        return types > other.types;
    }
};

class Selector {
public:
	enum SelectorType {
		TypeSelector,
		IDSelector,
		ClassSelector,
		UniversalSelector,
		AttributeSelector,
		PseudoSelector,
        SelectorSequence,
		CombineSelector,
		SelectorGroup,
		SignSelector
	};

public:
	Selector();
	virtual ~Selector();

    inline const TString &ruleData() const;
    void setRuleData(const TString &data);

    std::map<TString, TString> &ruleDataMap();

    SelectorType type();

    void setHostCSSFilePath(const TString &path);

    const TString &hostCSSFilePath() const;

    virtual bool isMeet(Widget *) const = 0;
    virtual bool isBaseSelector() const = 0;
    virtual SelectorWeight weight() const = 0;
    virtual int stateIndex() const;

    static std::vector<TString> splitButSkipBrackets(const std::string &s, char separator);

protected:
    TString m_hostCSSFilePath;
    TString m_ruleData;
	SelectorType m_selectorType;

    std::map<TString, TString> m_ruleDataMap;

private:
    friend class CombineSelector;

};

#endif /* SELECTOR_H */

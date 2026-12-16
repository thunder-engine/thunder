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
#ifndef AGENTTYPEPROPERTYEDIT_H
#define AGENTTYPEPROPERTYEDIT_H

#include <editor/propertyedit.h>

class ComboBox;
class Menu;

class AgentTypePropertyEdit : public PropertyEdit {
    A_OBJECT(AgentTypePropertyEdit, PropertyEdit, Editor)
    A_METHODS(
        A_SLOT(AgentTypePropertyEdit::onMenuTriggered)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    AgentTypePropertyEdit();

    Variant data() const override;
    void setData(const Variant &data) override;
    void setMixedValue(bool mixed) override;
    void setObjects(const Object::ObjectList &objects, const TString &property) override;

private:
    void updateLabel();
    void onMenuTriggered(int index);

private:
    ComboBox *m_button;
    Menu *m_menu;
    int m_value;
};

#endif // AGENTTYPEPROPERTYEDIT_H

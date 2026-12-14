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
#ifndef EDITORTOOL_H
#define EDITORTOOL_H

#include <editor.h>

#include <QWidget>

class Widget;

class EDITOR_EXPORT EditorTool {
public:
    EditorTool();
    virtual ~EditorTool();

    virtual void update(bool center, bool local, bool snap);

    virtual void beginControl();
    virtual void endControl();
    virtual void cancelControl();

    virtual TString image() const = 0;
    virtual TString icon() const;
    virtual TString name() const = 0;
    virtual TString toolTip() const;
    virtual TString shortcut() const;

    virtual TString component() const;

    virtual bool blockSelection() const;

    virtual QWidget *panel();
    virtual Widget *panel(Widget *parent);

protected:
    VariantList m_propertiesCache;

};

#endif // EDITORTOOL_H

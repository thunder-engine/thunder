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
#include "uikit.h"

#include <cstring>

#include "uisystem.h"

#ifdef SHARED_DEFINE
Module *moduleCreate(Engine *engine) {
    return new UiKit(engine);
}
#endif

static const char *meta = \
"{"
"   \"module\": \"UiKit\","
"   \"version\": \"1.0\","
"   \"description\": \"UiKit Module\","
"   \"author\": \"Evgeniy Prikazchikov\","
"   \"objects\": {"
"       \"UiSystem\": \"system\""
"   },"
"   \"components\": ["
"       \"AbstractButton\","
"       \"Action\","
"       \"AbstractScrollArea\","
"       \"AbstractSlider\","
"       \"Button\","
"       \"Canvas\","
"       \"CheckBox\","
"       \"FloatInput\","
"       \"Foldout\","
"       \"Frame\","
"       \"Image\","
"       \"Label\","
"       \"LineEdit\","
"       \"ListView\","
"       \"ListViewDelegate\","
"       \"TreeView\","
"       \"Menu\","
"       \"MenuBar\","
"       \"ProgressBar\","
"       \"ScrollBar\","
"       \"Slider\","
"       \"Spacer\","
"       \"Splitter\","
"       \"Switch\","
"       \"TabBar\","
"       \"TabWidget\","
"       \"ComboBox\","
"       \"Widget\""
"   ]"
"}";

/*!
    \module Gui

    \title Graphical User Interface for Thunder Engine

    \brief Contains classes related to Graphical User Interfaces.
*/
/*!
    \class UiKit
    \brief The UiKit class provides the UiKit module.
    \since Thunder 1.0
    \inmodule Gui

    UiKit is the module class for the UiKit library.

    \sa Module
 */
UiKit::UiKit(Engine *engine) :
        Module(engine) {

}
/*!
    Destroys the UiKit module.
 */
UiKit::~UiKit() {

}
/*!
    Returns the meta information.
 */
const char *UiKit::metaInfo() const {
    return meta;
}
/*!
    Returns the object with the given \a name.
 */
void *UiKit::getObject(const char *name) {
    if(strcmp(name, "UiSystem") == 0) {
        return new UiSystem;
    }
    return nullptr;
}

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
#include "components/dialog.h"

/*!
    \class Dialog
    \brief The Dialog class provides a dialog window.
    \since Thunder 1.0
    \inmodule Gui

    Dialog is a top-most window that appears above other windows. It is
    typically used for modal dialogs that require user interaction.

    \sa TopMost
 */
Dialog::Dialog() {
    setLevel(TopMost::DialogLevel);
}

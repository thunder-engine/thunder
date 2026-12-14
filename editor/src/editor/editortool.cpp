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
#include "editor/editortool.h"

/*!
    \class EditorTool
    \brief The EditorTool class is an abstract base class that defines the interface for editor tools in the application.
    \inmodule Editor

    The EditorTool class is an abstract base class that defines the interface for editor tools in the application.
    It provides common functionality and virtual methods that must be implemented by specific tool implementations.

    Example:
    \code
        class MoveTool : public EditorTool {
        public:
            TString image() const override {
                return ":/Images/editor/Move.png";
            }

            TString name() const override {
                return "Move Tool";
            }

            TString toolTip() const override {
                return "Moves selected objects";
            }

            TString shortcut() const override {
                return "Shift+T";
            }

            void update(bool center, bool local, bool snap) override {
                // Implement move tool logic
            }

            // ... other overrides as needed
        };
    \endcode
*/

EditorTool::EditorTool() {

}

EditorTool::~EditorTool() {

}
/*!
    Returns the tool icon path.
*/
TString EditorTool::icon() const {
    return TString();
}
/*!
    Returns the tooltip text for the tool (default implementation returns empty string).
*/
TString EditorTool::toolTip() const {
    return TString();
}
/*!
    Returns the keyboard shortcut for the tool (default implementation returns empty string).
*/
TString EditorTool::shortcut() const {
    return TString();
}
/*!
    Returns the associated component type for the tool (default implementation returns empty string).
*/
TString EditorTool::component() const {
    return TString();
}
/*!
    Determines whether the tool blocks regular selection behavior (default returns false).
*/
bool EditorTool::blockSelection() const {
    return false;
}
/*!
    Returns a custom panel widget for tool options (default implementation returns nullptr).
*/
QWidget *EditorTool::panel() {
    return nullptr;
}
/*!
    Returns a custom engine widget for tool options (default implementation returns nullptr).
*/
Widget *EditorTool::panel(Widget *parent) {
    A_UNUSED(parent);
    return nullptr;
}
/*!
    Updates the controled Component state and performs any necessary operations.
    Parameter \a center used for center-based or origin-based transformations.
    Parameter \a local used for local space or world space coordinates.
    Parameter \a snap enables stepping transform operations.
*/
void EditorTool::update(bool center, bool local, bool snap) {
    A_UNUSED(center);
    A_UNUSED(local);
    A_UNUSED(snap);
}

/*!
    Called when the tool begins active control.
    Can be used to store the initial state of controlled Component.
*/
void EditorTool::beginControl() {

}
/*!
    Called when the tool ends active control.
    Can be used to store current operation to Undo/Redo system.
*/
void EditorTool::endControl() {

}
/*!
    Cancels the current control operation.
    Can be used to restore the state of contolled Component.

    \sa EditorTool::beginControl()
*/
void EditorTool::cancelControl() {

}

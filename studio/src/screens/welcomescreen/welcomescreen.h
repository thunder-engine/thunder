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
#ifndef WELCOMESCREEN_H
#define WELCOMESCREEN_H

#include <components/dialog.h>

#include <utility>
#include <vector>
#include <set>

class AbstractScrollArea;
class Button;
class Widget;

class WelcomeScreen : public Dialog {
    A_OBJECT(WelcomeScreen, Dialog, Editor)

    A_METHODS(
        A_SIGNAL(WelcomeScreen::createProjectRequested),
        A_SIGNAL(WelcomeScreen::importProjectRequested),
        A_SIGNAL(WelcomeScreen::openProjectRequested),
        A_SLOT(WelcomeScreen::onCreateProject),
        A_SLOT(WelcomeScreen::onImportProject),
        A_SLOT(WelcomeScreen::onRecentProjectSelected)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    WelcomeScreen();
    ~WelcomeScreen() override;

    void addRecentProject(const TString &path);
    void showWelcomeScreen();
    void hide() override;

    void createProjectRequested();
    void importProjectRequested();
    void openProjectRequested(const TString &path);

protected:
    void composeComponent() override;

private:
    void onCreateProject();
    void onImportProject();
    void onRecentProjectSelected();

    void refreshRecentProjectButtons();
    void loadRecentProjects();
    void saveRecentProjects() const;

private:
    std::vector<std::pair<Button *, TString>> m_recentProjectButtons;
    std::set<TString> m_recentProjects;

    Dialog *m_backdrop;

    Widget *m_left;
    Widget *m_right;

};

#endif // WELCOMESCREEN_H

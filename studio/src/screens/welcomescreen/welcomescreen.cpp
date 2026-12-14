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
#include "welcomescreen.h"

#include <abstractscrollarea.h>
#include <button.h>
#include <canvas.h>
#include <image.h>
#include <label.h>
#include <layout.h>
#include <spacer.h>
#include <widget.h>
#include <resources/texture.h>

#include <file.h>
#include <json.h>
#include <log.h>
#include <url.h>
#include <standardpaths.h>

#include <algorithm>

namespace {
    const TString kRecentProjectsFile("/recent_projects.json");
}

WelcomeScreen::WelcomeScreen() :
        m_backdrop(nullptr),
        m_left(nullptr),
        m_right(nullptr) {

    Layout *layout = new Layout;
    layout->setOrientation(Widget::Vertical);
    setLayout(layout);

    Image *placeholderImage = new Image;
    placeholderImage->setSize(Vector2(598, 280));
    placeholderImage->setParent(this);
    Texture *placeholderTexture = Engine::loadResource<Texture>(".editor/welcome.png");
    if(placeholderTexture) {
        placeholderImage->setTexture(placeholderTexture);
    }

    Label *version = Widget::createWidget<Label>("EditorVersion", placeholderImage);
    if(!version) {
        aError() << "Unable to create the editor version label.";
    } else {
        TString versionText(SDK_VERSION);
        versionText += " rev ";
        versionText += TString(REVISION).left(7);
        version->setText(versionText);
        version->setAlign(Alignment::Left | Alignment::Middle);
        version->setColor(Vector4(0.9f, 0.9f, 0.9f, 1.0f));
        version->setAnchors(Vector2(0.0f), Vector2(1.0f, 0.0f));
        version->setPivot(Vector2(0.0f));
        version->setSize(Vector2(0.0f, 16.0f));
        const float bottomInset = 10.0f;
        const float yOffset = bottomInset - placeholderImage->size().y;
        version->setMargin(Vector4(0.0f, bottomInset, yOffset, bottomInset));
        version->setHorizontalPolicy(Widget::Fixed);
        version->setVerticalPolicy(Widget::Fixed);
    }

    Widget *panel = new Widget;
    panel->setHorizontalPolicy(Widget::Expanding);
    panel->setVerticalPolicy(Widget::Expanding);
    panel->setParent(this);
    panel->setMargin(10.0f);

    Layout *horizontal = new Layout;
    horizontal->setOrientation(Widget::Horizontal);
    horizontal->setSpacing(5);
    panel->setLayout(horizontal);

    m_left = new Widget;
    m_left->setHorizontalPolicy(Widget::Expanding);
    m_left->setVerticalPolicy(Widget::Expanding);
    m_left->setParent(panel);

    Layout *leftLayout = new Layout;
    leftLayout->setOrientation(Widget::Vertical);
    m_left->setLayout(leftLayout);

    m_right = new Widget;
    m_right->setHorizontalPolicy(Widget::Expanding);
    m_right->setVerticalPolicy(Widget::Expanding);
    m_right->setParent(panel);

    Layout *rightLayout = new Layout;
    rightLayout->setOrientation(Widget::Vertical);
    m_right->setLayout(rightLayout);

    Label *newProjectTitle = Widget::createWidget<Label>("NewProjectsLabel", m_left);
    newProjectTitle->setHorizontalPolicy(Widget::Expanding);
    newProjectTitle->setVerticalPolicy(Widget::Fixed);
    newProjectTitle->setSize(Vector2(0.0f, 16.0f));
    newProjectTitle->setMargin(Vector4(20.0f, 0.0f, 0.0f, 0.0f));
    newProjectTitle->setText("New Project");

    Label *recentTitle = Widget::createWidget<Label>("RecentProjectsLabel", m_right);
    recentTitle->setHorizontalPolicy(Widget::Expanding);
    recentTitle->setVerticalPolicy(Widget::Fixed);
    recentTitle->setSize(Vector2(0.0f, 16.0f));
    recentTitle->setMargin(Vector4(20.0f, 0.0f, 0.0f, 0.0f));
    recentTitle->setText("Recent Projects");
}

WelcomeScreen::~WelcomeScreen() = default;

void WelcomeScreen::addRecentProject(const TString &path) {
    m_recentProjects.insert(path);
    saveRecentProjects();
    refreshRecentProjectButtons();
}

void WelcomeScreen::showWelcomeScreen() {
    Canvas *root = canvas();
    if(root) {
        if(m_backdrop) {
            root->showTopMost(m_backdrop);
        }
        root->showTopMost(this);
    }
}

void WelcomeScreen::hide() {
    Dialog::hide();
    if(m_backdrop) {
        m_backdrop->hide();
    }
}

void WelcomeScreen::createProjectRequested() {
    emitSignal(_SIGNAL(createProjectRequested()));
}

void WelcomeScreen::importProjectRequested() {
    emitSignal(_SIGNAL(importProjectRequested()));
}

void WelcomeScreen::openProjectRequested(const TString &path) {
    emitSignal(_SIGNAL(openProjectRequested(TString)), path);
}

void WelcomeScreen::composeComponent() {
    Dialog::composeComponent();
    loadRecentProjects();

    Canvas *root = canvas();
    if(root) {
        m_backdrop = Widget::createWidget<Dialog>("WelcomeBackdrop", root);
        if(m_backdrop) {
            m_backdrop->setAnchors(Vector2(0.0f), Vector2(1.0f));
            m_backdrop->setBackgroundColor(Vector4(0.0f, 0.0f, 0.0f, 0.58f));
        }
    }

    refreshRecentProjectButtons();

    Button *emptyProject = Widget::createWidget<Button>("EmptyProject", m_left);
    emptyProject->setText("Empty");
    emptyProject->setHorizontalPolicy(Widget::Expanding);
    emptyProject->setVerticalPolicy(Widget::Fixed);
    connect(emptyProject, _SIGNAL(clicked()), this, _SLOT(onCreateProject()));

    Spacer *spacer = new Spacer;
    spacer->setParent(m_left);

    Button *importProject = Widget::createWidget<Button>("ImportProject", m_left);
    importProject->setText("Import");
    importProject->setHorizontalPolicy(Widget::Expanding);
    importProject->setVerticalPolicy(Widget::Fixed);
    connect(importProject, _SIGNAL(clicked()), this, _SLOT(onImportProject()));
}

void WelcomeScreen::onCreateProject() {
    hide();
    createProjectRequested();
}

void WelcomeScreen::onImportProject() {
    hide();
    importProjectRequested();
}

void WelcomeScreen::onRecentProjectSelected() {
    Button *button = dynamic_cast<Button *>(sender());
    auto it = std::find_if(m_recentProjectButtons.begin(), m_recentProjectButtons.end(),
                           [button](const std::pair<Button *, TString> &entry) {
        return entry.first == button;
    });
    if(it == m_recentProjectButtons.end()) {
        return;
    }
    const TString path = it->second;
    if(path.isEmpty()) {
        return;
    }
    if(!File::exists(path)) {
        m_recentProjects.erase(path);
        saveRecentProjects();
        refreshRecentProjectButtons();
        return;
    }
    hide();
    openProjectRequested(path);
}

void WelcomeScreen::refreshRecentProjectButtons() {
    for(const std::pair<Button *, TString> &entry : m_recentProjectButtons) {
        delete entry.first;
    }
    m_recentProjectButtons.clear();

    size_t index = 0;
    for(const TString &path : m_recentProjects) {
        Button *button = Widget::createWidget<Button>(TString("RecentProject") + TString::number(static_cast<int>(index)), m_right);
        button->setText(Url(path).baseName());
        button->setHorizontalPolicy(Widget::Expanding);
        button->setVerticalPolicy(Widget::Fixed);
        connect(button, _SIGNAL(clicked()), this, _SLOT(onRecentProjectSelected()));
        m_recentProjectButtons.emplace_back(button, path);
        ++index;
    }
}

void WelcomeScreen::loadRecentProjects() {
    const TString configDirectory = StandardPaths::appendOrganizationAndApp(
        StandardPaths::writableLocation(StandardPaths::ConfigLocation),
        COMPANY_NAME,
        EDITOR_NAME);

    File file(configDirectory + kRecentProjectsFile);
    if(file.open(File::Read)) {
        Variant value = Json::load(TString(file.readAll()));
        file.close();
        if(value.isValid()) {
            for(const Variant &entry : value.toList()) {
                const TString path = entry.toString();
                if(!path.isEmpty() && File::exists(path)) {
                    m_recentProjects.insert(path);
                }
            }
        }
    }
}

void WelcomeScreen::saveRecentProjects() const {
    const TString configDirectory = StandardPaths::appendOrganizationAndApp(
        StandardPaths::writableLocation(StandardPaths::ConfigLocation),
        COMPANY_NAME,
        EDITOR_NAME);

    File file(configDirectory + kRecentProjectsFile);
    if(file.open(File::Write)) {
        VariantList projects;
        for(const TString &path : m_recentProjects) {
            projects.push_back(Variant(path));
        }

        file.write(Json::save(Variant(projects), 0));
        file.close();
    }
}

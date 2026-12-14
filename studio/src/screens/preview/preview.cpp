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
#include "preview.h"

#include <components/button.h>
#include <components/frame.h>
#include <components/layout.h>
#include <components/menu.h>
#include <engine.h>
#include <log.h>
#include <sprite.h>
#include <timer.h>
#include <viewport/viewport.h>
#include <world.h>

Preview::Preview() :
        m_renderMode(nullptr),
        m_renderMenu(nullptr),
        m_viewport(nullptr) {
    setIcon(Engine::loadResource<Sprite>(".editor/composer.png/Show"));
}

void Preview::composeComponent() {
    Widget::composeComponent();

    Layout *rootLayout = new Layout;
    rootLayout->setOrientation(Widget::Vertical);
    rootLayout->setSpacing(2);
    setLayout(rootLayout);

    Frame *toolbar = Widget::createWidget<Frame>("PreviewToolbar", this);
    if(!toolbar) {
        aError() << "Unable to create the Preview toolbar.";
        return;
    }
    toolbar->setSize(Vector2(400.0f, 26.0f));
    toolbar->setVerticalPolicy(Widget::Fixed);
    toolbar->setHorizontalPolicy(Widget::Expanding);

    Layout *toolbarLayout = new Layout;
    toolbarLayout->setOrientation(Widget::Horizontal);
    toolbar->setLayout(toolbarLayout);
    rootLayout->addWidget(toolbar);

    m_renderMode = Widget::createWidget<Button>("Render", toolbar);
    if(!m_renderMode) {
        aError() << "Unable to create the Preview render menu button.";
        return;
    }
    m_renderMode->setIcon(Engine::loadResource<Sprite>(".editor/composer.png/Show"));
    m_renderMode->setSize(Vector2(24.0f, 24.0f));
    toolbarLayout->addWidget(m_renderMode);
    connect(m_renderMode, _SIGNAL(clicked()), this, _SLOT(onRenderModeClicked()));

    m_renderMenu = Widget::createWidget<Menu>("RenderMenu", m_renderMode);
    if(!m_renderMenu) {
        aError() << "Unable to create the Preview render menu.";
        return;
    }
    m_renderMenu->setAnchors(Vector2(0.0f), Vector2(0.0f));
    m_renderMode->setSubWidget(m_renderMenu);

}

void Preview::createViewport() {
    if(m_viewport) {
        return;
    }

    m_viewport = Widget::createWidget<Viewport>("PreviewViewport", this);
    if(!m_viewport) {
        aError() << "Unable to create the Preview viewport.";
        return;
    }
    m_viewport->setHorizontalPolicy(Widget::Expanding);
    m_viewport->setVerticalPolicy(Widget::Expanding);
    m_viewport->setWorld(Engine::world());
    m_viewport->setGameView(true);
    m_viewport->setGridEnabled(false);
    m_viewport->setOutlineEnabled(false);
    m_viewport->setGizmoEnabled(false);
    if(Layout *rootLayout = layout()) {
        rootLayout->addWidget(m_viewport);
    }
    m_viewport->createMenu(m_renderMenu);
}

void Preview::onActivate() {
    createViewport();
    Timer::reset();
}

bool Preview::isPaused() const {
    return m_viewport && m_viewport->isGamePaused();
}

void Preview::setPaused(bool pause) {
    if(m_viewport) {
        m_viewport->setGamePaused(pause);
    }
}

void Preview::onRenderModeClicked() {
    if(m_renderMenu) {
        m_renderMenu->show(Vector2());
    }
}

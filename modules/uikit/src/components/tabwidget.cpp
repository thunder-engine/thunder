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
#include "tabwidget.h"

#include "frame.h"
#include "layout.h"
#include "tabbar.h"

#include "stylesheet.h"

/*!
    \class TabWidget
    \brief A widget that provides a tab bar and a stack of pages, allowing users to switch between different content areas.
    \inmodule Gui

    The TabWidget class is a container widget that organizes multiple pages into a tabbed interface.
    Each tab has a label and can contain any widget as its content.
*/

TabWidget::TabWidget() :
        m_currentIndex(-1),
        m_tabBar(nullptr),
        m_contentArea(nullptr),
        m_tabBarHeight(22.0f),
        m_closeOnRequest(true),
        m_composingComponent(false) {

}

void TabWidget::onTabCloseRequested(int index) {
    if(m_closeOnRequest) {
        removeTab(index);
    } else {
        emitSignal(_SIGNAL(tabCloseRequested(int)), index);
    }
}

TabWidget::~TabWidget() {

}

/*!
    Adds a new tab with the specified \a title and returns its index.
    The \a content widget will be displayed when this tab is selected.
*/
int TabWidget::addTab(const TString &title, Widget *content) {
    return insertTab(-1, title, content);
}
/*!
    Adds a new tab with the specified \a title, \a icon and returns its index.
    The \a content widget will be displayed when this tab is selected.
*/
int TabWidget::addTab(const TString &title, Sprite *icon, Widget *content) {
    return insertTab(-1, title, icon, content);
}
/*!
    Removes the tab at the specified \a index.
*/
void TabWidget::removeTab(int index) {
    Widget *content = takeTab(index);
    if(content) {
        content->deleteLater();
    }
}

Widget *TabWidget::takeTab(int index) {
    if(index < 0 || index >= static_cast<int>(m_tabs.size())) {
        return nullptr;
    }

    const int oldCurrentIndex = m_currentIndex;
    if(oldCurrentIndex >= 0) {
        auto current = m_tabs.begin();
        std::advance(current, oldCurrentIndex);
        if(current != m_tabs.end() && *current) {
            Widget *currentWidget = *current;
            currentWidget->setEnabled(false);
            currentWidget->setVisible(false);
        }
    }

    // Remove tab button
    m_tabBar->blockSignals(true);
    m_tabBar->removeTab(index);
    m_tabBar->blockSignals(false);

    auto it = m_tabs.begin();
    std::advance(it, index);

    // Remove content from layout
    Widget *widget = *it;
    m_tabs.erase(it);

    if(widget) {
        m_contentArea->layout()->removeWidget(widget);
        widget->setParent(nullptr);
    }

    int nextIndex = -1;
    if(!m_tabs.empty()) {
        if(oldCurrentIndex < 0) {
            nextIndex = 0;
        } else if(index < oldCurrentIndex) {
            nextIndex = oldCurrentIndex - 1;
        } else if(index == oldCurrentIndex) {
            nextIndex = index < static_cast<int>(m_tabs.size()) ?
                        index : static_cast<int>(m_tabs.size()) - 1;
        } else {
            nextIndex = oldCurrentIndex;
        }
    }
    m_currentIndex = -1;
    setCurrentIndex(nextIndex);

    return widget;
}
/*!
    Returns the number of tabs.
*/
int TabWidget::count() const {
    return m_tabs.size();
}
/*!
    Returns the index of the currently selected tab, or -1 if no tab is selected.
*/
int TabWidget::currentIndex() const {
    return m_currentIndex;
}
/*!
    Sets the currently selected tab by \a index.
    Emits currentChanged signal if the selection changes.
*/
void TabWidget::setCurrentIndex(int index) {
    if(index < -1 || index >= static_cast<int>(m_tabs.size())) {
        return;
    }

    // Hide current content
    if(m_currentIndex >= 0) {
        auto it = m_tabs.begin();
        std::advance(it, m_currentIndex);
        Widget *actor = (*it);
        actor->setEnabled(false);
        actor->setVisible(false);
    }

    m_currentIndex = index;

    // Show new content
    if(m_currentIndex >= 0) {
        auto it = m_tabs.begin();
        std::advance(it, m_currentIndex);
        Widget *actor = (*it);
        actor->setEnabled(true);
        actor->setVisible(true);
        m_contentArea->layout()->invalidate();
    }

    m_tabBar->blockSignals(true);
    m_tabBar->setCurrentIndex(m_currentIndex);
    m_tabBar->blockSignals(false);

    currentChanged(m_currentIndex);
    repaint();
}
/*!
    Returns the title of the tab at the specified \a index.
*/
TString TabWidget::tabTitle(int index) const {
    return m_tabBar->tabTitle(index);
}
/*!
    Sets the \a title of the tab at the specified \a index.
*/
void TabWidget::setTabTitle(int index, const TString &title) {
    m_tabBar->setTabTitle(index, title);
}
/*!
    Returns true if tabs can be closed.
*/
bool TabWidget::tabsClosable() const {
    return m_tabBar->tabsClosable();
}
/*!
    Sets whether tabs can be closed by the user.
    Use parameter \a closeable true if tabs can be closed, false otherwise.
*/
void TabWidget::setTabsClosable(bool closeable) {
    m_tabBar->setTabsClosable(closeable);
}

bool TabWidget::isMovable() const {
    return m_tabBar && m_tabBar->isMovable();
}

void TabWidget::setMovable(bool movable) {
    if(m_tabBar) {
        m_tabBar->setMovable(movable);
    }
}

void TabWidget::setCloseOnRequest(bool enabled) {
    m_closeOnRequest = enabled;
}
/*!
    Returns the content widget of the tab at the specified \a index.
*/
Widget *TabWidget::tabContent(int index) const {
    if (index < 0 || index >= static_cast<int>(m_tabs.size())) {
        return nullptr;
    }
    auto it = m_tabs.begin();
    std::advance(it, index);
    return *it;
}
/*!
    Sets the tab \a bar associated with TabWidget.
*/
void TabWidget::setTabBar(TabBar *bar) {
    setSubWidget(bar);

    m_tabBar = bar;
    if(m_tabBar) {
        m_tabBar->setSize(Vector2(m_tabBar->size().x, m_tabBarHeight));
        m_tabBar->setHorizontalPolicy(Widget::Expanding);
        m_tabBar->setVerticalPolicy(Widget::Fixed);

        connect(m_tabBar, _SIGNAL(currentChanged(int)), this, _SLOT(setCurrentIndex(int)));
        connect(m_tabBar, _SIGNAL(tabCloseRequested(int)), this, _SLOT(onTabCloseRequested(int)));
        connect(m_tabBar, _SIGNAL(tabMoved(int,int)), this, _SLOT(onTabMoved(int,int)));
    }
}
/*!
    Sets the content \a area associated with TabWidget.
*/
void TabWidget::setContentArea(Frame *area) {
    Widget *oldArea = m_contentArea;
    setSubWidget(area);

    m_contentArea = area;
    if(m_contentArea && !m_contentArea->layout()) {
        m_contentArea->setHorizontalPolicy(Widget::Expanding);
        m_contentArea->setVerticalPolicy(Widget::Expanding);

        Layout *contentLayout = new Layout();
        contentLayout->setOrientation(Widget::Vertical);
        m_contentArea->setLayout(contentLayout);
    }

    if(oldArea && oldArea != m_contentArea && layout()) {
        const int index = layout()->indexOf(oldArea);
        layout()->removeWidget(oldArea);
        layout()->removeWidget(m_contentArea);
        layout()->insertWidget(index >= 0 ? index : -1, m_contentArea);
    }
}

void TabWidget::updateContentVisibility() {
    int idx = 0;
    for(auto &tab : m_tabs) {
        if(tab) {
            tab->setEnabled(idx == m_currentIndex);
        }
        idx++;
    }
    repaint();
}

void TabWidget::onTabClicked(int index) {
    if(m_currentIndex != index) {
        setCurrentIndex(index);
    }
}

void TabWidget::onTabMoved(int from, int to) {
    const int tabCount = static_cast<int>(m_tabs.size());
    if(from < 0 || from >= tabCount || to < 0 || to >= tabCount || from == to) {
        return;
    }

    Widget *currentContent = tabContent(m_currentIndex);
    auto fromIt = m_tabs.begin();
    std::advance(fromIt, from);
    Widget *content = *fromIt;
    m_tabs.erase(fromIt);

    auto toIt = m_tabs.begin();
    std::advance(toIt, to);
    m_tabs.insert(toIt, content);

    m_currentIndex = -1;
    int index = 0;
    for(Widget *tab : m_tabs) {
        if(tab == currentContent) {
            m_currentIndex = index;
        }
        tab->setEnabled(tab == currentContent);
        tab->setVisible(tab == currentContent);
        ++index;
    }
    if(m_contentArea && m_contentArea->layout()) {
        m_contentArea->layout()->invalidate();
    }
    repaint();
}
/*!
    \internal
    Internal method called to compose the tab widget component.
*/
void TabWidget::composeComponent() {
    m_composingComponent = true;

    // Create tab bar container
    Widget *tabBarActor = Widget::createWidget<TabBar>("tabBar", this);
    setTabBar(dynamic_cast<TabBar *>(tabBarActor));

    // Create content area
    Widget *contentAreaActor = Widget::createWidget<Frame>("contentArea", this);
    setContentArea(dynamic_cast<Frame *>(contentAreaActor));

    // Need to call it after sub widgets creation
    Widget::composeComponent();

    // Set up layout for the main widget
    Layout *mainLayout = new Layout();
    mainLayout->setOrientation(Widget::Vertical);

    setLayout(mainLayout);

    mainLayout->addWidget(m_tabBar);
    mainLayout->addWidget(m_contentArea);

    setSize(Vector2(200.0f, 200.0f));
    m_composingComponent = false;
}
/*!
    \internal
*/
void TabWidget::childAdded(Widget *widget) {
    if(!widget || m_composingComponent || widget == m_tabBar || widget == m_contentArea ||
       widget->isSubWidget() || dynamic_cast<TabBar *>(widget)) {
        return;
    }

    for(auto it : m_tabs) {
        if(it == widget) {
            return;
        }
    }

    insertTab(-1, widget->name(), widget);
}
/*!
    Inserts a new tab at the specified \a index with the given \a title and \a content.
*/
int TabWidget::insertTab(int index, const TString &title, Widget *content) {
    return insertTab(index, title, nullptr, content);
}

int TabWidget::insertTab(int index, const TString &title, Sprite *icon, Widget *content) {
    if(!content) {
        return -1;
    }

    connect(content, _SIGNAL(objectNameChanged(TString)), this, _SLOT(onObjectNameChanged(TString)));
    if(m_currentIndex != -1) {
        content->setEnabled(false);
        content->setVisible(false);
    }

    m_tabBar->insertTab(index, title, icon);

    // Calculate insertion position
    auto it = m_tabs.begin();
    if(index >= 0 && index < static_cast<int>(m_tabs.size())) {
        std::advance(it, index);
        m_tabs.insert(it, content);
    } else {
        m_tabs.push_back(content);
        index = m_tabs.size() - 1;
    }

    content->setHorizontalPolicy(Widget::Expanding);
    content->setVerticalPolicy(Widget::Expanding);
    m_contentArea->layout()->addWidget(content);

    // If this is the first tab, select it
    if(m_currentIndex == -1) {
        setCurrentIndex(0);
    }
    repaint();

    return index;
}

/*!
    \internal
*/
void TabWidget::onObjectNameChanged(const TString &objectName) {
    Widget *actor = dynamic_cast<Widget *>(sender());
    if(actor) {
        Widget *rect = actor;
        int idx = 0;
        for(auto &tab : m_tabs) {
            if(tab == rect) {
                m_tabBar->setTabTitle(idx, objectName);
                return;
            }
            idx++;
        }
    }
}

/*!
    This signal is emitted when the current tab changes.
    The new current has the given \a index, or -1 if there isn't a new one
*/
void TabWidget::currentChanged(int index) {
    emitSignal(_SIGNAL(currentChanged(int)), index);
}

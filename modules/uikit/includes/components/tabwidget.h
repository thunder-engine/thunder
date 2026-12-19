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
#ifndef TABWIDGET_H
#define TABWIDGET_H

#include <widget.h>

#include <list>

class Frame;
class TabBar;

class UIKIT_EXPORT TabWidget : public Widget {
    A_OBJECT(TabWidget, Widget, UI)

    A_PROPERTIES(
        A_PROPERTY(bool, tabsClosable, TabWidget::tabsClosable, TabWidget::setTabsClosable),
        A_PROPERTY(bool, movable, TabWidget::isMovable, TabWidget::setMovable)
    )
    A_METHODS(
        A_SLOT(TabWidget::removeTab),
        A_SLOT(TabWidget::setCurrentIndex),
        A_SLOT(TabWidget::onObjectNameChanged),
        A_SIGNAL(TabWidget::tabCloseRequested),
        A_SIGNAL(TabWidget::currentChanged),
        A_SLOT(TabWidget::onTabCloseRequested),
        A_SLOT(TabWidget::onTabMoved)
    )
    A_NOENUMS()

public:
    TabWidget();
    ~TabWidget();

    int addTab(const TString &title, Widget *content);
    int addTab(const TString &title, Sprite *icon, Widget *content);
    int insertTab(int index, const TString &title, Widget *content);
    int insertTab(int index, const TString &title, Sprite *icon, Widget *content);
    void removeTab(int index);
    Widget *takeTab(int index);

    int count() const;

    int currentIndex() const;
    void setCurrentIndex(int index);

    TString tabTitle(int index) const;
    void setTabTitle(int index, const TString &title);

    bool tabsClosable() const;
    void setTabsClosable(bool closeable);
    bool isMovable() const;
    void setMovable(bool movable);
    void setCloseOnRequest(bool enabled);

    Widget *tabContent(int index) const;

    void setTabBar(TabBar *bar);
    void setContentArea(Frame *area);

public: // signals
    void tabCloseRequested(int index);
    void currentChanged(int index);

protected:
    void composeComponent() override;

    void childAdded(Widget *rect) override;

    void onObjectNameChanged(const TString &objectName);

private:
    void updateContentVisibility();
    void onTabClicked(int index);
    void onTabMoved(int from, int to);
    void onTabCloseRequested(int index);

    std::list<Widget *> m_tabs;

    TabBar *m_tabBar;
    Widget *m_contentArea;

    int m_currentIndex;

    float m_tabBarHeight;
    bool m_closeOnRequest;
    bool m_composingComponent;
};

#endif // TABWIDGET_H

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
#ifndef ABSTRACTSCROLLAREA_H
#define ABSTRACTSCROLLAREA_H

#include <frame.h>
#include <scrollbar.h>

class UIKIT_EXPORT AbstractScrollArea : public Frame {
    A_OBJECT(AbstractScrollArea, Frame, General)

    A_PROPERTIES(
        A_PROPERTYEX(ScrollBar *, verticalScrollBar, AbstractScrollArea::verticalScrollBar, AbstractScrollArea::setVerticalScrollBar, "editor=Component"),
        A_PROPERTYEX(ScrollBar *, horizontalScrollBar, AbstractScrollArea::horizontalScrollBar, AbstractScrollArea::setHorizontalScrollBar, "editor=Component")
    )
    A_METHODS(
        A_SLOT(AbstractScrollArea::onVScrollChanged),
        A_SLOT(AbstractScrollArea::onHScrollChanged)
    )
    A_NOENUMS()

public:
    AbstractScrollArea();
    ~AbstractScrollArea();

    Widget *content() const;
    void setContent(Widget *content);

    ScrollBar *verticalScrollBar() const;
    void setVerticalScrollBar(ScrollBar *bar);

    ScrollBar *horizontalScrollBar() const;
    void setHorizontalScrollBar(ScrollBar *bar);

protected:
    bool onMouseWheel(int delta, bool horizontal) override;
    void composeComponent() override;
    void boundChanged(const Vector2 &size) override;

    void drawSub() override;

    Vector4 viewportClipRegion() const;

    virtual void onVScrollChanged(int value);
    virtual void onHScrollChanged(int value);

    void updateScrollRange();

protected:
    Widget *m_content;
    Vector2 m_contentInset;

    ScrollBar *m_vScroll;
    ScrollBar *m_hScroll;

};

#endif // ABSTRACTSCROLLAREA_H

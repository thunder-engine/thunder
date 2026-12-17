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
#include "listview.h"

#include "scrollbar.h"
#include "itemviewdelegate.h"

#include <abstractitemmodel.h>
#include <lineedit.h>
#include <algorithm>
#include <input.h>

ListView::ListView() :
        m_gridSize(100, 115),
        m_delegate(nullptr),
        m_rowHeight(20),
        m_viewMode(ListMode),
        m_firstVisibleIndex(0),
        m_cachedColumns(1),
        m_cachedRows(1),
        m_isPressed(false),
        m_dirtyItems(true) {

}

ListView::~ListView() {
    delete m_delegate;
}

void ListView::setModel(AbstractItemModel *model) {
    AbstractItemView::setModel(model);
    setRootIndex(ModelIndex());
    updateRendererItems();
}

void ListView::setRootIndex(const ModelIndex &index) {
    AbstractItemView::setRootIndex(index);
    clearSelection();
    m_hoveredIndex = ModelIndex();
    m_firstVisibleIndex = 0;
    if(m_content) {
        m_content->setPosition(Vector3(0.0f, 0.0f, 0.0f));
    }
    if(m_vScroll) {
        m_vScroll->setValue(m_vScroll->minimum());
    }
    if(m_hScroll) {
        m_hScroll->setValue(m_hScroll->minimum());
    }
    m_dirtyItems = true;
}

void ListView::refresh() {
    m_dirtyItems = true;
    if(m_content) {
        rebuildItems();
        m_dirtyItems = false;
    }
}

bool ListView::edit(const ModelIndex &index) {
    if(!m_model || !index.isValid() || index.model() != m_model || index.column() != 0 ||
       index.parent() != m_rootIndex) {
        return false;
    }

    if(m_editor) {
        m_editor->setAlignment(m_viewMode == IconMode ? Alignment::Center | Alignment::Middle :
                                                        Alignment::Left | Alignment::Middle);
    }

    scrollToItem(index.row());
    if(m_content) {
        rebuildItems();
        m_dirtyItems = false;
    }
    return m_delegate && m_delegate->beginEditing(this, index);
}

int ListView::viewMode() const {
    return m_viewMode;
}

void ListView::setViewMode(int mode) {
    if(m_viewMode == mode) {
        return;
    }

    m_viewMode = mode;
    m_dirtyItems = true;
    calculateGridParams();
    repaint();
}

int ListView::rowHeight() const {
    return m_rowHeight;
}

void ListView::setRowHeight(int height) {
    m_rowHeight = std::max(1, height);
    if(m_vScroll) {
        m_vScroll->setSingleStep((m_viewMode == ListMode) ? m_rowHeight : m_gridSize.y);
    }
    if(m_hScroll) {
        m_hScroll->setSingleStep((m_viewMode == ListMode) ? m_rowHeight : m_gridSize.x);
    }
    m_dirtyItems = true;
}

Vector2 ListView::gridSize() const {
    return m_gridSize;
}

void ListView::setGridSize(const Vector2 &size) {
    m_gridSize = size;
    if(m_vScroll) {
        m_vScroll->setSingleStep((m_viewMode == ListMode) ? m_rowHeight : m_gridSize.y);
    }
    if(m_hScroll) {
        m_hScroll->setSingleStep((m_viewMode == ListMode) ? m_rowHeight : m_gridSize.x);
    }
    m_dirtyItems = true;
}

ItemViewDelegate *ListView::delegate() const {
    return m_delegate;
}

void ListView::setDelegate(ItemViewDelegate *delegate) {
    if(!delegate) {
        delegate = Widget::createWidget<ItemViewDelegate>("delegate");
    }
    if(m_delegate == delegate) {
        return;
    }
    if(m_delegate) {
        delete m_delegate;
    }
    m_delegate = delegate;
    if(m_delegate) {
        m_delegate->setView(this);
    }
    attachDelegate();
    m_dirtyItems = true;
}

void ListView::composeComponent() {
    AbstractItemView::composeComponent();

    setContent(Widget::createWidget<Widget>("content", this));
    if(!m_delegate) {
        setDelegate(nullptr);
    } else {
        attachDelegate();
    }

    setRowHeight(m_rowHeight);
}

bool ListView::onMouseDown(int x, int y) {
    Widget::setFocusWidget(this);
    if(!m_model || m_model->rowCount(m_rootIndex) == 0) {
        return false;
    }

    int index = indexAtPosition(Vector2(x, y));
    if(index >= 0 && index < m_model->rowCount(m_rootIndex)) {
        m_isPressed = true;
        handleItemClick(index);
        prepareDrag(m_model->index(index, 0, m_rootIndex));
        return true;
    }

    if(!m_selected.empty()) {
        clearSelection();
        updateDelegatesStates();
        repaint();
    }

    return false;
}

bool ListView::onMouseUp(int x, int y) {
    if(!m_isPressed) {
        Widget::cancelDragCandidate(this);
        return false;
    }

    m_isPressed = false;

    int index = indexAtPosition(Vector2(x, y));
    if(index >= 0 && index < m_model->rowCount(m_rootIndex)) {
        ModelIndex idx = m_model->index(index, 0, m_rootIndex);
        if(idx.isValid()) {
            clicked(idx);
            Widget::cancelDragCandidate(this);
            return true;
        }
    }

    Widget::cancelDragCandidate(this);
    return false;
}

bool ListView::onMouseMove(int x, int y) {
    if(!m_model || m_model->rowCount(m_rootIndex) == 0) {
        return false;
    }

    int newHighlight = indexAtPosition(Vector2(x, y));
    m_hoveredIndex = (newHighlight >= 0) ? m_model->index(newHighlight, 0, m_rootIndex) : ModelIndex();
    updateDelegatesStates();

    repaint();

    return true;
}

bool ListView::onMouseDoubleClick(int x, int y) {
    if(!m_model || m_model->rowCount(m_rootIndex) == 0) {
        return false;
    }

    int index = indexAtPosition(Vector2(x, y));
    if(index >= 0 && index < m_model->rowCount(m_rootIndex)) {
        handleItemDoubleClick(index);
        return true;
    }

    return false;
}

bool ListView::onMouseWheel(int delta, bool horizontal) {
    if(m_viewMode == IconMode && horizontal) {
        ScrollBar *hbar = horizontalScrollBar();
        if(hbar && hbar->isEnabled()) {
            int newValue = hbar->value() - delta;
            hbar->setValue(std::max(hbar->minimum(), std::min(hbar->maximum(), newValue)));
            return true;
        }
        return false;
    }
    return AbstractScrollArea::onMouseWheel(delta, horizontal);
}

bool ListView::onKeyPress(KeyEvent *event) {
    if(!m_model || m_model->rowCount(m_rootIndex) == 0) {
        return false;
    }

    int totalItems = m_model->rowCount(m_rootIndex);
    int columns = (m_viewMode == IconMode) ? m_cachedColumns : 1;
    int current = m_currentIndex.isValid() ? m_currentIndex.row() : -1;
    if (current < 0 && totalItems > 0) {
        current = 0;
    }
    if (current < 0 || current >= totalItems) {
        return false;
    }

    int newIndex = -1;
    bool needScroll = false;

    switch(event->keyCode()) {
        case Input::KEY_UP: {
            if (current >= columns) {
                newIndex = current - columns;
                needScroll = true;
            }
        } break;
        case Input::KEY_DOWN: {
            if(current + columns < totalItems) {
                newIndex = current + columns;
                needScroll = true;
            }
        } break;
        case Input::KEY_LEFT: {
            if(current > 0 && (current % columns) > 0) {
                newIndex = current - 1;
                needScroll = true;
            }
        } break;
        case Input::KEY_RIGHT: {
            if(current < totalItems - 1 && (current % columns) < columns - 1) {
                newIndex = current + 1;
                needScroll = true;
            }
        } break;
        case Input::KEY_HOME: {
            if(totalItems > 0) {
                newIndex = 0;
                needScroll = true;
            }
        } break;
        case Input::KEY_END: {
            if(totalItems > 0) {
                newIndex = totalItems - 1;
                needScroll = true;
            }
        } break;
        case Input::KEY_PAGE_UP: {
            int step = (m_viewMode == ListMode) ? m_rowHeight : m_gridSize.y;
            ScrollBar* vbar = verticalScrollBar();
            if(vbar) {
                int newValue = vbar->value() - step * columns;
                vbar->setValue(std::max(vbar->minimum(), std::min(vbar->maximum(), newValue)));
                return true;
            }
        } break;
        case Input::KEY_PAGE_DOWN: {
            int step = (m_viewMode == ListMode) ? m_rowHeight : m_gridSize.y;
            ScrollBar* vbar = verticalScrollBar();
            if(vbar) {
                int newValue = vbar->value() + step * columns;
                vbar->setValue(std::max(vbar->minimum(), std::min(vbar->maximum(), newValue)));
                return true;
            }
            break;
        }
        case Input::KEY_ENTER: {
            activateCurrentItem();
            return true;
        }
        case Input::KEY_F2: {
            return m_currentIndex.isValid() && edit(m_currentIndex);
        }
        case Input::KEY_ESCAPE: {
            clearSelection();
            updateDelegatesStates();
            repaint();
            return true;
        }
        default: break;
    }

    if(newIndex >= 0 && newIndex < totalItems) {
        ModelIndex idx = m_model->index(newIndex, 0, m_rootIndex);
        if(idx.isValid()) {
            if(event->isShiftPressed() && m_currentIndex.isValid()) {
                selectRange(m_currentIndex, idx);
            } else if(event->isControlPressed()) {
                toggleSelection(idx);
            } else {
                selectItem(idx);
            }
            m_currentIndex = idx;
        }

        updateDelegatesStates();
        repaint();

        if(needScroll) {
            scrollToItem(newIndex);
        }

        return true;
    }

    return false;
}

void ListView::update(const Vector2 &pos) {
    AbstractItemView::update(pos);

    if(m_isPressed && !Widget::isMouseButtonPressed(Input::MOUSE_LEFT)) {
        m_isPressed = false;
        Widget::cancelDragCandidate(this);
    }

    if(m_dirtyItems) {
        rebuildItems();
        m_dirtyItems = false;
    }
}

void ListView::updateSelectionVisuals() {
    updateDelegatesStates();
    repaint();
}

Vector2 ListView::viewportSize() {
    Vector2 result(size());
    Vector4 inset(padding() + border());
    result.x = std::max(0.0f, result.x - inset.w - inset.y);
    result.y = std::max(0.0f, result.y - inset.x - inset.z);
    return result;
}

void ListView::calculateGridParams() {
    if(m_viewMode != IconMode || !m_model) {
        return;
    }

    if(m_gridSize.x <= 0 || m_gridSize.y <= 0) {
        m_cachedColumns = 1;
        m_cachedRows = 1;
        return;
    }

    int totalItems = m_model->rowCount(m_rootIndex);
    if(totalItems <= 0) {
        m_cachedColumns = 1;
        m_cachedRows = 1;
        return;
    }

    Vector2 viewportSize(ListView::viewportSize());
    m_cachedColumns = std::max(1, static_cast<int>(viewportSize.x / m_gridSize.x));
    m_cachedColumns = std::max(1, std::min(m_cachedColumns, totalItems));
    m_cachedRows = std::max(1, (totalItems + m_cachedColumns - 1) / m_cachedColumns);
}

void ListView::boundChanged(const Vector2 &size) {
    AbstractItemView::boundChanged(size);

    m_dirtyItems = true;
}

void ListView::onVScrollChanged(int value) {
    AbstractItemView::onVScrollChanged(value);

    int visibleIndex = m_firstVisibleIndex;

    if(m_viewMode == ListMode) {
        int visibleStep = m_rowHeight > 0 ? m_rowHeight : 1;
        visibleIndex = value / visibleStep;
    } else {
        calculateGridParams();
        if(m_cachedColumns > 0 && m_gridSize.y > 0.0f) {
            int row = static_cast<int>(value / m_gridSize.y);
            visibleIndex = std::max(0, row * m_cachedColumns);
        }
    }

    if(visibleIndex != m_firstVisibleIndex) {
        m_firstVisibleIndex = visibleIndex;
        m_dirtyItems = true;
    }
}

Vector2 ListView::cellSize() const {
    Vector2 size(m_gridSize);
    if(m_viewMode == ListMode) {
        size.x = m_rowHeight;
        size.y = m_rowHeight;
    }
    return size;
}

void ListView::activateCurrentItem() {
    if(!m_currentIndex.isValid()) {
        return;
    }

    ModelIndex idx = m_currentIndex;
    if(idx.isValid()) {
        AbstractItemView::activateCurrentItem();
    }
}

void ListView::rebuildItems() {
    if(m_model && m_content) {
        int totalItemCount = 0;
        Vector2 viewportSize(ListView::viewportSize());
        if(m_viewMode == ListMode) {
            totalItemCount = m_rowHeight > 0 ? static_cast<int>(viewportSize.y / m_rowHeight) + 2 : 0;
        } else {
            totalItemCount = (m_gridSize.x > 0.0f && m_gridSize.y > 0.0f) ?
                             static_cast<int>(viewportSize.x / m_gridSize.x) *
                             (static_cast<int>(viewportSize.y / m_gridSize.y) + 1) : 0;
        }

        float maxWidth = 0;
        int rowCount = MIN(m_model->rowCount(m_rootIndex), m_firstVisibleIndex + totalItemCount);
        for(int i = m_firstVisibleIndex; i < rowCount; ++i) {
            maxWidth = MAX(maxWidth, (m_viewMode == ListMode) ? viewportSize.x : m_gridSize.x);
        }

        float totalHeight;
        if(m_viewMode == ListMode) {
            totalHeight = m_model->rowCount(m_rootIndex) * m_rowHeight;
        } else {
            calculateGridParams();
            totalHeight = m_cachedRows * m_gridSize.y;
        }
        m_content->setSize(Vector2(std::max(maxWidth, viewportSize.x), totalHeight));
        if(m_delegate) {
            m_delegate->setSize(m_content->size());
            const float itemHeight = (m_viewMode == ListMode) ? m_rowHeight : m_gridSize.y;
            m_delegate->setPosition(Vector3(0.0f, m_content->size().y - itemHeight, 0.0f));
        }

        updateDelegatesStates();
        updateScrollRange();
    }
}

void ListView::updateDelegatesStates() {
    updateRendererItems();
}

void ListView::updateRendererItems() {
    m_renderItems.clear();
    if(!m_model || !m_delegate) {
        if(m_delegate) {
            m_delegate->setItems(m_renderItems);
        }
        return;
    }

    int totalItemCount = 0;
    const Vector2 viewport = viewportSize();
    if(m_viewMode == ListMode) {
        totalItemCount = m_rowHeight > 0 ? static_cast<int>(viewport.y / m_rowHeight) + 2 : 0;
    } else if(m_gridSize.x > 0.0f && m_gridSize.y > 0.0f) {
        totalItemCount = static_cast<int>(viewport.x / m_gridSize.x) *
                         (static_cast<int>(viewport.y / m_gridSize.y) + 1);
    }

    const int rowCount = std::min(m_model->rowCount(m_rootIndex), m_firstVisibleIndex + totalItemCount);
    for(int row = m_firstVisibleIndex; row < rowCount; ++row) {
        ItemViewDelegate::Item item;
        item.index = m_model->index(row, 0, m_rootIndex);
        item.position = positionAtIndex(row);
        item.size = (m_viewMode == ListMode) ? Vector2(viewport.x, m_rowHeight) : m_gridSize;
        item.selected = isIndexSelected(item.index);
        item.hovered = item.index == m_hoveredIndex;
        item.iconMode = m_viewMode == IconMode;
        m_delegate->updateItem(item);
        m_renderItems.push_back(item);
    }
    m_delegate->setItems(m_renderItems);
}

void ListView::attachDelegate() {
    if(!m_content || !m_delegate) {
        return;
    }
    m_delegate->setParent(m_content, -1, true);
    m_delegate->setAnchors(Vector2(0.0f, 1.0f), Vector2(0.0f, 1.0f));
    m_delegate->setPivot(Vector2(0.0f, 1.0f));
    const float itemHeight = (m_viewMode == ListMode) ? m_rowHeight : m_gridSize.y;
    m_delegate->setPosition(Vector3(0.0f, m_content->size().y - itemHeight, 0.0f));
    m_delegate->setSize(m_content->size());
    m_content->setSubWidget(m_delegate);
}

void ListView::handleItemDoubleClick(int index) {
    if(index < 0 || index >= m_model->rowCount(m_rootIndex)) {
        return;
    }

    ModelIndex idx = m_model->index(index, 0, m_rootIndex);
    if(!idx.isValid()) {
        return;
    }

    handleItemClick(index);
    activateCurrentItem();
}

void ListView::handleItemClick(int index) {
    if(index < 0 || index >= m_model->rowCount(m_rootIndex)) {
        return;
    }

    ModelIndex idx = m_model->index(index, 0, m_rootIndex);
    if(!idx.isValid()) {
        return;
    }

    selectItem(idx);
    updateDelegatesStates();
    repaint();

    pressed(idx);
}

ModelIndex ListView::modelIndexAtPosition(const Vector2 &position) {
    int row = indexAtPosition(position);
    return (m_model && row >= 0) ? m_model->index(row, 0, m_rootIndex) : ModelIndex();
}

void ListView::onDragFinished(bool dropped) {
    AbstractItemView::onDragFinished(dropped);
    m_isPressed = false;
}

int ListView::indexAtPosition(const Vector2 &pos) {
    if(!m_model || m_model->rowCount(m_rootIndex) == 0) {
        return -1;
    }

    Vector2 localPos(pos);
    if(m_content) {
        localPos += m_content->position();
    }

    if(localPos.x < 0 || localPos.y < 0) {
        return -1;
    }

    int index = -1;
    if(m_viewMode == ListMode) {
        index = static_cast<int>(localPos.y / m_rowHeight);
    } else {
        calculateGridParams();

        int col = static_cast<int>(localPos.x / m_gridSize.x);
        int row = static_cast<int>(localPos.y / m_gridSize.y);

        if(col >= 0 && col < m_cachedColumns && row >= 0) {
            index = row * m_cachedColumns + col;
        }
    }

    if(index >= m_firstVisibleIndex && index < m_model->rowCount(m_rootIndex)) {
        return index;
    }

    return -1;
}

Vector2 ListView::positionAtIndex(int index) {
    if(m_viewMode == ListMode) {
        return Vector2(0.0f, index * -m_rowHeight);
    } else {
        calculateGridParams();

        int row = index / m_cachedColumns;
        int col = index % m_cachedColumns;

        return Vector2(col * m_gridSize.x, row * -m_gridSize.y);
    }
}

void ListView::scrollToItem(int index) {
    if(index < 0 || index >= m_model->rowCount(m_rootIndex)) {
        return;
    }

    Vector2 pos = positionAtIndex(index);
    float targetY = -pos.y;

    ScrollBar *vbar = verticalScrollBar();
    if(!vbar) {
        return;
    }

    float viewportHeight = viewportSize().y;
    float itemHeight = (m_viewMode == ListMode) ? m_rowHeight : m_gridSize.y;
    float scrollPos = targetY - viewportHeight / 2 + itemHeight / 2;
    float maxScroll = m_content->size().y - viewportHeight;
    scrollPos = std::max(0.0f, std::min(scrollPos, maxScroll));

    vbar->setValue(static_cast<int>(scrollPos));
}

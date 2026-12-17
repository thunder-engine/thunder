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
#include "treeview.h"

#include "itemviewdelegate.h"
#include "scrollbar.h"

#include <input.h>

#include <abstractitemmodel.h>

#include <algorithm>

TreeView::TreeView() :
        m_delegate(nullptr),
        m_rowHeight(20),
        m_indentation(16),
        m_firstVisibleIndex(0),
        m_dropIndicator(ItemViewDelegate::NoDropIndicator),
        m_isPressed(false),
        m_dirtyItems(true) {
}

TreeView::~TreeView() {
    delete m_delegate;
}

void TreeView::setModel(AbstractItemModel *model) {
    AbstractItemView::setModel(model);

    m_itemsData.clear();
    m_expandedIndexes.clear();
    m_dropTargetIndex = ModelIndex();
    m_dropIndicator = ItemViewDelegate::NoDropIndicator;
    m_hoveredIndex = ModelIndex();
    m_renderItems.clear();
    if(m_delegate) {
        m_delegate->setItems(m_renderItems);
    }
    m_firstVisibleIndex = 0;
    m_dirtyItems = true;
}

void TreeView::refresh() {
    m_dirtyItems = true;
}

bool TreeView::edit(const ModelIndex &index) {
    if(!m_model || !index.isValid() || index.model() != m_model || index.column() != 0) {
        return false;
    }

    expandToIndex(index);
    if(!m_content) {
        return false;
    }

    rebuildItems();
    m_dirtyItems = false;
    for(size_t row = 0; row < m_itemsData.size(); ++row) {
        if(m_itemsData[row].index == index) {
            scrollToItem(static_cast<int>(row));
            rebuildItems();
            m_dirtyItems = false;
            return m_delegate && m_delegate->beginEditing(this, index);
        }
    }
    return false;
}

void TreeView::expandToDepth(int depth) {
    if(!m_model || depth < 0) {
        return;
    }
    auto expand = [this, depth](const auto &self, const ModelIndex &parent, int level) -> void {
        const int count = m_model->rowCount(parent);
        for(int row = 0; row < count; ++row) {
            ModelIndex index = m_model->index(row, 0, parent);
            if(!index.isValid()) {
                continue;
            }
            if(level <= depth && m_model->rowCount(index) > 0) {
                setExpanded(index, true);
            }
            if(level < depth) {
                self(self, index, level + 1);
            }
        }
    };
    expand(expand, m_rootIndex, 0);
}

void TreeView::expandToIndex(const ModelIndex &index) {
    if(!m_model || !index.isValid() || index.model() != m_model) {
        return;
    }
    std::vector<ModelIndex> ancestors;
    ModelIndex ancestor = index.parent();
    while(ancestor.isValid()) {
        ancestors.push_back(ancestor);
        ancestor = ancestor.parent();
    }
    for(auto it = ancestors.rbegin(); it != ancestors.rend(); ++it) {
        setExpanded(*it, true);
    }
}

void TreeView::scrollToIndex(const ModelIndex &index) {
    if(!m_model || !index.isValid() || index.model() != m_model || !m_content) {
        return;
    }

    expandToIndex(index);
    rebuildItems();
    m_dirtyItems = false;
    for(size_t row = 0; row < m_itemsData.size(); ++row) {
        if(m_itemsData[row].index == index) {
            scrollToItem(static_cast<int>(row));
            rebuildItems();
            m_dirtyItems = false;
            return;
        }
    }
}

int TreeView::rowHeight() const {
    return m_rowHeight;
}

void TreeView::setRowHeight(int height) {
    m_rowHeight = std::max(1, height);
    if(m_vScroll) {
        m_vScroll->setSingleStep(m_rowHeight);
    }
    m_dirtyItems = true;
}

int TreeView::indentation() const {
    return m_indentation;
}

void TreeView::setIndentation(int indentation) {
    m_indentation = std::max(0, indentation);
    m_dirtyItems = true;
}

ItemViewDelegate *TreeView::delegate() const {
    return m_delegate;
}

void TreeView::setDelegate(ItemViewDelegate *delegate) {
    if(!delegate) {
        delegate = Widget::createWidget<ItemViewDelegate>("delegate");
    }
    if(m_delegate == delegate) {
        return;
    }
    delete m_delegate;
    m_delegate = delegate;
    if(m_delegate) {
        m_delegate->setView(this);
    }
    attachDelegate();
    m_dirtyItems = true;
}

ItemViewDelegate::DropIndicator TreeView::dropIndicator() const {
    return m_dropIndicator;
}

ModelIndex TreeView::dropTargetIndex() const {
    return m_dropTargetIndex;
}

void TreeView::setDropIndicatorMimeType(const TString &mimeType) {
    if(m_dropIndicatorMimeType != mimeType) {
        m_dropIndicatorMimeType = mimeType;
        updateDelegatesStates();
        repaint();
    }
}

void TreeView::composeComponent() {
    AbstractItemView::composeComponent();

    setContent(Widget::createWidget<Widget>("content", this));
    if(!m_delegate) {
        setDelegate(nullptr);
    } else {
        attachDelegate();
    }

    setRowHeight(m_rowHeight);

}

void TreeView::appendVisible(const ModelIndex &parent) {
    if(!m_model) {
        return;
    }
    int count = m_model->rowCount(parent);
    for(int row = 0; row < count; ++row) {
        ModelIndex index = m_model->index(row, 0, parent);
        if(!index.isValid()) continue;
        m_itemsData.push_back(ItemData(index));
        if(isExpanded(index)) {
            appendVisible(index);
        }
    }
}

bool TreeView::isExpanded(const ModelIndex &index) const {
    return std::find(m_expandedIndexes.begin(), m_expandedIndexes.end(), index) != m_expandedIndexes.end();
}

void TreeView::setExpanded(const ModelIndex &index, bool expanded) {
    auto it = std::find(m_expandedIndexes.begin(), m_expandedIndexes.end(), index);
    if(expanded && it == m_expandedIndexes.end()) {
        m_expandedIndexes.push_back(index);
    }
    if(!expanded && it != m_expandedIndexes.end()) {
        m_expandedIndexes.erase(it);
    }
    m_dirtyItems = true;
}

void TreeView::toggleExpanded(int row) {
    ItemData *data = getItemData(row);
    if(!data) {
        return;
    }
    if(m_model->rowCount(data->index) > 0) {
        setExpanded(data->index, !isExpanded(data->index));
    }
}

TreeView::ItemData* TreeView::getItemData(int row) {
    if(row < 0 || row >= static_cast<int>(m_itemsData.size())) {
        return nullptr;
    }
    return &m_itemsData[row];
}

const TreeView::ItemData* TreeView::getItemData(int row) const {
    if(row < 0 || row >= static_cast<int>(m_itemsData.size())) {
        return nullptr;
    }
    return &m_itemsData[row];
}

void TreeView::rebuildItems() {
    if(!m_model || !m_content) {
        m_renderItems.clear();
        if(m_delegate) {
            m_delegate->setItems(m_renderItems);
        }
        return;
    }

    m_itemsData.clear();
    appendVisible(m_rootIndex);

    if(m_itemsData.empty()) {
        m_content->setSize(Vector2(viewportSize().x, 0));
        if(m_delegate) {
            m_delegate->setSize(m_content->size());
        }
        updateRendererItems();
        updateScrollRange();
        return;
    }

    m_firstVisibleIndex = std::min(m_firstVisibleIndex, std::max(0, static_cast<int>(m_itemsData.size()) - 1));

    m_content->setSize(Vector2(viewportSize().x, m_itemsData.size() * m_rowHeight));
    if(m_delegate) {
        m_delegate->setSize(m_content->size());
        m_delegate->setPosition(Vector3(0.0f, m_content->size().y - m_rowHeight, 0.0f));
    }

    updateDelegatesStates();
    updateScrollRange();
    repaint();
}

void TreeView::updateDelegatesStates() {
    updateRendererItems();
}

void TreeView::updateRendererItems() {
    m_renderItems.clear();
    if(m_delegate && m_model) {
        const int visibleCount = std::max(1, static_cast<int>(viewportSize().y / m_rowHeight) + 2);
        const int end = std::min(static_cast<int>(m_itemsData.size()), m_firstVisibleIndex + visibleCount);
        m_renderItems.reserve(std::max(0, end - m_firstVisibleIndex));
        for(int row = m_firstVisibleIndex; row < end; ++row) {
            const ModelIndex index = m_itemsData[row].index;
            ItemViewDelegate::Item item;
            item.index = index;
            item.position = positionAtIndex(row);
            item.size = Vector2(viewportSize().x, m_rowHeight);
            item.selected = isIndexSelected(index);
            item.hovered = index == m_hoveredIndex;
            item.dropIndicator = (index == m_dropTargetIndex) ? m_dropIndicator :
                                 ItemViewDelegate::NoDropIndicator;
            item.hasChildren = m_model->rowCount(index) > 0;
            item.expanded = isExpanded(index);
            ModelIndex parent = index.parent();
            while(parent.isValid() && parent != m_rootIndex) {
                ++item.depth;
                parent = parent.parent();
            }
            item.indentation = m_indentation;
            m_delegate->updateItem(item);
            m_renderItems.push_back(item);
        }
    }
    if(m_delegate) {
        m_delegate->setItems(m_renderItems);
    }
}

void TreeView::attachDelegate() {
    if(!m_content || !m_delegate) {
        return;
    }
    m_delegate->setParent(m_content, -1, true);
    m_delegate->setAnchors(Vector2(0.0f, 1.0f), Vector2(0.0f, 1.0f));
    m_delegate->setPivot(Vector2(0.0f, 1.0f));
    m_delegate->setPosition(Vector3(0.0f, m_content->size().y - m_rowHeight, 0.0f));
    m_delegate->setSize(m_content->size());
    m_content->setSubWidget(m_delegate);
}

void TreeView::updateSelectionVisuals() {
    updateDelegatesStates();
    repaint();
}

int TreeView::indexAtPosition(const Vector2 &pos) const {
    Vector2 local(pos);
    if(m_content) {
        local += m_content->position();
    }
    int row = static_cast<int>(local.y / m_rowHeight);
    return row >= 0 && row < static_cast<int>(m_itemsData.size()) ? row : -1;
}

Vector2 TreeView::positionAtIndex(int row) const {
    return Vector2(0, -row * m_rowHeight);
}

Vector2 TreeView::viewportSize() {
    Vector2 result(size());
    Vector4 inset(padding() + border());
    result.x = std::max(0.0f, result.x - inset.w - inset.y);
    result.y = std::max(0.0f, result.y - inset.x - inset.z);
    return result;
}

void TreeView::handleItemClick(const ModelIndex &index) {
    if(!index.isValid()) {
        return;
    }
    selectItem(index);
    m_currentIndex = index;
    updateDelegatesStates();
    repaint();
    pressed(index);
}

void TreeView::handleItemDoubleClick(int row) {
    ItemData *data = getItemData(row);
    if(!data) {
        return;
    }
    const ModelIndex index = data->index;
    handleItemClick(index);
    activateCurrentItem();
}

bool TreeView::onMouseDown(int x, int y) {
    Widget::setFocusWidget(this);
    Vector2 mousePos(x, y);
    int row = indexAtPosition(mousePos);

    if(row < 0) {
        if(!m_selected.empty()) {
            clearSelection();
            updateDelegatesStates();
            repaint();
        }
        return false;
    }

    ItemData *data = getItemData(row);
    if(!data) {
        return false;
    }
    const ModelIndex index = data->index;
    if(m_delegate) {
        auto item = std::find_if(m_renderItems.begin(), m_renderItems.end(), [&index](const ItemViewDelegate::Item &entry) {
            return entry.index == index;
        });
        if(item != m_renderItems.end()) {
            TString area = m_delegate->hitTest(*item, Vector2(mousePos.x, m_rowHeight * 0.5f));
            if(!area.isEmpty()) {
                onDelegateAreaClicked(index, area);
                return true;
            }
        }
    }

    m_isPressed = true;
    handleItemClick(index);
    prepareDrag(index);
    return true;
}

void TreeView::onDelegateAreaClicked(const ModelIndex &index, const TString &area) {
    if(area == "Expand") {
        for(size_t row = 0; row < m_itemsData.size(); ++row) {
            if(m_itemsData[row].index == index) {
                toggleExpanded(static_cast<int>(row));
                break;
            }
        }
    }
    AbstractItemView::onDelegateAreaClicked(index, area);
}

bool TreeView::onMouseUp(int x, int y) {
    if(!m_isPressed) {
        Widget::cancelDragCandidate(this);
        return false;
    }
    m_isPressed = false;
    int row = indexAtPosition(Vector2(x, y));
    if(row >= 0 && row < static_cast<int>(m_itemsData.size())) {
        clicked(m_itemsData[row].index);
        Widget::cancelDragCandidate(this);
        return true;
    }
    Widget::cancelDragCandidate(this);
    return false;
}

bool TreeView::onMouseMove(int x, int y) {
    if(Widget::isDragActive()) {
        updateDropTarget(Vector2(static_cast<float>(x), static_cast<float>(y)), Widget::dragMimeType());
    }
    int row = indexAtPosition(Vector2(x, y));
    m_hoveredIndex = (row >= 0) ? m_itemsData[row].index : ModelIndex();
    updateDelegatesStates();
    repaint();
    return true;
}

ModelIndex TreeView::modelIndexAtPosition(const Vector2 &position) {
    int row = indexAtPosition(position);
    const ItemData *data = getItemData(row);
    return data ? data->index : ModelIndex();
}

void TreeView::onDragFinished(bool dropped) {
    AbstractItemView::onDragFinished(dropped);
    m_isPressed = false;
    m_dropTargetIndex = ModelIndex();
    m_dropIndicator = ItemViewDelegate::NoDropIndicator;
    updateDelegatesStates();
}

bool TreeView::onDrop(const TString &mimeType, const TString &data, int x, int y) {
    return AbstractItemView::onDrop(mimeType, data, x, y);
}

bool TreeView::onMouseDoubleClick(int x, int y) {
    int row = indexAtPosition(Vector2(x, y));
    if(row < 0) {
        return false;
    }

    ItemData *data = getItemData(row);
    if(data == nullptr) {
        return false;
    }
    handleItemDoubleClick(row);
    return true;
}

bool TreeView::onKeyPress(KeyEvent *event) {
    if(m_itemsData.empty()) {
        return false;
    }

    int current = -1;
    for(size_t i = 0; i < m_itemsData.size(); ++i) {
        if(m_itemsData[i].index == m_currentIndex) {
            current = i;
            break;
        }
    }
    if(current < 0) {
        current = 0;
        selectItem(m_itemsData[current].index);
        m_currentIndex = m_itemsData[current].index;
        updateDelegatesStates();
        repaint();
        return true;
    }

    int next = current;
    bool handled = true;

    switch(event->keyCode()) {
    case Input::KEY_UP: {
        if(current > 0) {
            next = current - 1;
            scrollToItem(next);
        } else {
            handled = false;
        }
    } break;

    case Input::KEY_DOWN: {
        if(current < static_cast<int>(m_itemsData.size()) - 1) {
            next = current + 1;
            scrollToItem(next);
        } else {
            handled = false;
        }
    } break;

    case Input::KEY_HOME: {
        if(!m_itemsData.empty()) {
            next = 0;
            scrollToItem(next);
        } else {
            handled = false;
        }
    } break;

    case Input::KEY_END: {
        if(!m_itemsData.empty()) {
            next = m_itemsData.size() - 1;
            scrollToItem(next);
        } else {
            handled = false;
        }
    } break;

    case Input::KEY_RIGHT: {
        if(m_model->rowCount(m_itemsData[current].index) > 0) {
            setExpanded(m_itemsData[current].index, true);

            ModelIndex child = m_model->index(0, 0, m_itemsData[current].index);
            if(child.isValid()) {
                for(size_t i = 0; i < m_itemsData.size(); ++i) {
                    if(m_itemsData[i].index == child) {
                        next = i;
                        break;
                    }
                }
            }
            scrollToItem(next);
        } else {
            if(current < static_cast<int>(m_itemsData.size()) - 1) {
                next = current + 1;
                scrollToItem(next);
            } else {
                handled = false;
            }
        }
    } break;

    case Input::KEY_LEFT: {
        if(isExpanded(m_itemsData[current].index)) {
            setExpanded(m_itemsData[current].index, false);
            next = current;
            scrollToItem(next);
        } else {
            ModelIndex parent = m_model->parent(m_itemsData[current].index);
            if(parent.isValid()) {
                for(size_t i = 0; i < m_itemsData.size(); ++i) {
                    if(m_itemsData[i].index == parent) {
                        next = i;
                        break;
                    }
                }
                scrollToItem(next);
            } else {
                handled = false;
            }
        }
    } break;

    case Input::KEY_ENTER: {
        if(m_currentIndex.isValid()) {
            activateCurrentItem();
            if(m_model->rowCount(m_currentIndex) > 0) {
                toggleExpanded(current);
            }
        }
        return true;
    }
    case Input::KEY_F2: {
        return edit(m_currentIndex);
    }

    default: {
        handled = false;
    } break;
    }

    if(handled && next >= 0 && next < static_cast<int>(m_itemsData.size())) {
        bool ctrlPressed = event->isControlPressed();
        bool shiftPressed = event->isShiftPressed();

        if(shiftPressed && m_currentIndex.isValid()) {
            selectRange(m_currentIndex, m_itemsData[next].index);
        } else if(ctrlPressed) {
            toggleSelection(m_itemsData[next].index);
        } else {
            selectItem(m_itemsData[next].index);
        }

        m_currentIndex = m_itemsData[next].index;
        updateDelegatesStates();
        repaint();
        return true;
    }

    return handled;
}

void TreeView::scrollToItem(int row) {
    if(!m_vScroll || row < 0 || row >= static_cast<int>(m_itemsData.size())) {
        return;
    }

    int top = row * m_rowHeight;
    int bottom = top + m_rowHeight;
    int value = m_vScroll->value();
    int height = static_cast<int>(viewportSize().y);

    if(top < value) {
        value = top;
    } else if(bottom > value + height) {
        value = bottom - height;
    }

    value = std::max(m_vScroll->minimum(), std::min(m_vScroll->maximum(), value));
    m_vScroll->setValue(value);
}

void TreeView::update(const Vector2 &pos) {
    AbstractItemView::update(pos);
    if(m_isPressed && !Widget::isMouseButtonPressed(Input::MOUSE_LEFT)) {
        m_isPressed = false;
        Widget::cancelDragCandidate(this);
    }
    if(m_dirtyItems) {
        rebuildItems();
        m_dirtyItems = false;
    }

    const Vector2 cursor = Widget::mousePosition();
    if(Widget::isDragActive() && isHovered(cursor)) {
        Vector2 localPosition = mapFromGlobal(cursor.x, cursor.y);
        localPosition.y = size().y - localPosition.y;
        updateDropTarget(localPosition, Widget::dragMimeType());
    } else {
        updateDropTarget(Vector2(-1.0f), TString());
    }

}

void TreeView::updateDropTarget(const Vector2 &position, const TString &mimeType) {
    ModelIndex dropTarget;
    ItemViewDelegate::DropIndicator dropIndicator = ItemViewDelegate::NoDropIndicator;
    const int row = mimeType.isEmpty() ? -1 : indexAtPosition(position);
    const ItemData *item = getItemData(row);
    if(item) {
        dropTarget = item->index;
        dropIndicator = ItemViewDelegate::DropOn;
        Vector2 contentPosition(position);
        if(m_content) {
            contentPosition += m_content->position();
        }
        int dropPosition = static_cast<int>(contentPosition.y) - row * m_rowHeight;
        if(mimeType == m_dropIndicatorMimeType) {
            if(dropPosition < DropIndicatorEdge) {
                dropIndicator = ItemViewDelegate::DropBefore;
            } else if(dropPosition >= m_rowHeight - DropIndicatorEdge) {
                dropIndicator = ItemViewDelegate::DropAfter;
            }
        }
    }

    const bool indicatorChanged = dropIndicator != m_dropIndicator;
    m_dropIndicator = dropIndicator;
    if(dropTarget != m_dropTargetIndex || indicatorChanged) {
        m_dropTargetIndex = dropTarget;
        updateDelegatesStates();
        repaint();
    }
}

void TreeView::boundChanged(const Vector2 &size) {
    AbstractItemView::boundChanged(size);
    m_dirtyItems = true;
}

void TreeView::onVScrollChanged(int value) {
    AbstractItemView::onVScrollChanged(value);

    if(m_vScroll && m_rowHeight > 0) {
        int oldFirstVisible = m_firstVisibleIndex;
        m_firstVisibleIndex = value / m_rowHeight;

        int maxIndex = std::max(0, static_cast<int>(m_itemsData.size()) - 1);
        m_firstVisibleIndex = std::min(m_firstVisibleIndex, maxIndex);

        if(oldFirstVisible != m_firstVisibleIndex) {
            m_dirtyItems = true;
            repaint();
        }
    }
}

Vector2 TreeView::cellSize() const {
    return Vector2(m_rowHeight);
}

void TreeView::activateCurrentItem() {
    if(m_currentIndex.isValid()) {
        AbstractItemView::activateCurrentItem();
    }
}

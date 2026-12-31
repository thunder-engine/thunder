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
#include "components/abstractitemview.h"

#include "components/lineedit.h"

#include <abstractitemmodel.h>
#include <algorithm>

/*!
    \class AbstractItemView
    \brief The AbstractItemView class provides a base interface for item-based views.
    \since Thunder 1.0
    \inmodule Gui

    AbstractItemView is a base class for views that display data from an
    AbstractItemModel. It provides selection, editing, drag-and-drop, and
    context menu support. Concrete views like ListView and TreeView inherit
    from this class.

    \sa ListView, TreeView, ItemViewDelegate, AbstractItemModel
 */
/*!
    Constructs a new abstract item view.
 */
AbstractItemView::AbstractItemView() :
        m_model(nullptr),
        m_rootIndex(),
        m_selectionMode(SingleSelection),
        m_iconPosition(TextBesideIcon),
        m_dragDataRole(AbstractItemModel::UserRole),
        m_dragOperation(Widget::DragMove),
        m_dragEnabled(false),
        m_acceptDrops(false),
        m_editor(nullptr),
        m_editing(false) {
}
/*!
    Destroys the abstract item view.
 */
AbstractItemView::~AbstractItemView() {
}
/*!
    Sets the \a model for the view.
 */
void AbstractItemView::setModel(AbstractItemModel *model) {
    cancelEditing();
    m_model = model;
}
/*!
    Returns the current model.
 */
AbstractItemModel *AbstractItemView::model() const {
    return m_model;
}
/*!
    Refreshes the view by repainting it.
 */
void AbstractItemView::refresh() {
    repaint();
}
/*!
    Starts editing the item at the given \a index.
    Returns true if editing was started; otherwise returns false.
 */
bool AbstractItemView::edit(const ModelIndex &index) {
    A_UNUSED(index);
    return false;
}
/*!
    Begins editing the item at the given \a index at the specified \a position and \a size.
    Returns true if editing was started; otherwise returns false.
 */
bool AbstractItemView::beginEditing(const ModelIndex &index, const Vector2 &position, const Vector2 &size) {
    if(m_editing || !m_model || !m_editor || !m_content ||
       !isIndexValid(index) || !(m_model->flags(index) & AbstractItemModel::ItemIsEditable)) {
        return false;
    }

    Vector3 worldPosition = m_content->worldTransform() * Vector3(position, 0.0f);
    Vector2 localPosition = m_content->mapFromGlobal(worldPosition.x, worldPosition.y);
    m_editor->setParent(m_content, -1, true);
    m_editor->setAnchors(Vector2(0.0f), Vector2(0.0f));
    m_editor->setPivot(Vector2(0.0f));
    m_editor->setPosition(Vector3(localPosition, 0.0f));
    m_editor->setSize(size);

    Variant value = m_model->data(index, AbstractItemModel::EditRole);
    if(!value.isValid()) {
        value = m_model->data(index, AbstractItemModel::DisplayRole);
    }
    m_editor->setText(value.toString());
    m_editor->selectAll();
    m_editingIndex = index;
    m_editing = true;
    m_editor->setVisible(true);
    Widget::setFocusWidget(m_editor);
    return true;
}
/*!
    Cancels the current editing operation.
 */
void AbstractItemView::cancelEditing() {
    if(!m_editing) {
        return;
    }

    m_editing = false;
    m_editingIndex = ModelIndex();
    if(m_editor) {
        m_editor->setVisible(false);
    }
    Widget::setFocusWidget(this);
}
/*!
    Handles the editing finished event.
 */
void AbstractItemView::onEditingFinished() {
    if(!m_editing) {
        return;
    }

    ModelIndex index = m_editingIndex;
    m_editing = false;
    m_editingIndex = ModelIndex();
    m_editor->setVisible(false);
    Widget::setFocusWidget(this);

    if(isIndexValid(index)) {
        m_model->setData(index, Variant(m_editor->text()), AbstractItemModel::EditRole);
        refresh();
    }
}
/*!
    Handles the editing canceled event.
 */
void AbstractItemView::onEditingCanceled() {
    cancelEditing();
}
/*!
    Composes the component by creating the editor widget.
 */
void AbstractItemView::composeComponent() {
    AbstractScrollArea::composeComponent();

    Widget *editorActor = Widget::createWidget<LineEdit>("editor", this);
    m_editor = dynamic_cast<LineEdit *>(editorActor);
    if(m_editor) {
        connect(m_editor, _SIGNAL(editingFinished()), this, _SLOT(onEditingFinished()));
        connect(m_editor, _SIGNAL(focusOut()), this, _SLOT(onEditingFinished()));
        connect(m_editor, _SIGNAL(editingCanceled()), this, _SLOT(onEditingCanceled()));
        m_editor->setVisible(false);
        m_editor->setAnchors(Vector2(0.0f), Vector2(0.0f));
    }
}
/*!
    Handles the delegate area clicked event.
 */
void AbstractItemView::onDelegateAreaClicked(const ModelIndex &index, const TString &area) {
    delegateAreaClicked(index, area);
}
/*!
    Sets the \a root index for the view.
 */
void AbstractItemView::setRootIndex(const ModelIndex &index) {
    cancelEditing();
    m_rootIndex = index;
}
/*!
    Returns the root index.
 */
ModelIndex AbstractItemView::rootIndex() const {
    return m_rootIndex;
}
/*!
    Returns the selection mode.
 */
int AbstractItemView::selectionMode() const {
    return m_selectionMode;
}
/*!
    Sets the selection \a mode.
 */
void AbstractItemView::setSelectionMode(int mode) {
    m_selectionMode = mode;
    if(mode == NoSelection) {
        clearSelection();
    }
}
/*!
    Selects the item at the given \a index.
 */
void AbstractItemView::selectItem(const ModelIndex &index) {
    if(!isIndexValid(index)) {
        return;
    }

    switch(m_selectionMode) {
    case NoSelection: return;
    case SingleSelection: {
        if(!m_selected.empty() && m_selected.front() == index) {
            return;
        }
        m_selected = {index};
        m_currentIndex = index;
        selectionChanged();
        break;
    }
        case MultiSelection: {
            auto it = std::find(m_selected.begin(), m_selected.end(), index);
            if(it != m_selected.end()) {
                if(m_selected.size() > 1) {
                    m_selected.erase(it);
                    selectionChanged();
                }
            } else {
                m_selected.push_back(index);
                m_currentIndex = index;
                selectionChanged();
            }
        } break;
        case ExtendedSelection: {
            selectItemWithModifiers(index);
        } break;
    }
}
/*!
    Selects the item at the given \a index with modifier keys (Ctrl, Shift).
 */
void AbstractItemView::selectItemWithModifiers(const ModelIndex &index) {
    if(!isIndexValid(index)) {
        return;
    }

    bool ctrlPressed = Widget::isControlPressed();
    bool shiftPressed = Widget::isShiftPressed();

    if(ctrlPressed) {
        toggleSelection(index);
    } else if (shiftPressed && m_currentIndex.isValid()) {
        selectRange(m_currentIndex, index);
    } else {
        if(!m_selected.empty() && m_selected.front() == index) {
            return;
        }
        m_selected = {index};
        m_currentIndex = index;
        selectionChanged();
    }
}
/*!
    Toggles the selection state of the item at the given \a index.
 */
void AbstractItemView::toggleSelection(const ModelIndex &index) {
    if(!isIndexValid(index)) {
        return;
    }

    auto it = std::find(m_selected.begin(), m_selected.end(), index);
    if(it != m_selected.end()) {
        if(m_selected.size() > 1) {
            m_selected.erase(it);
            selectionChanged();
        }
    } else {
        m_selected.push_back(index);
        m_currentIndex = index;
        selectionChanged();
    }
}
/*!
    Selects the range of items from \a from to \a to.
 */
void AbstractItemView::selectRange(const ModelIndex &from, const ModelIndex &to) {
    if(!isIndexValid(from) || !isIndexValid(to)) {
        return;
    }

    int fromRow = from.row();
    int toRow = to.row();
    if(fromRow > toRow) {
        std::swap(fromRow, toRow);
    }

    if(m_selectionMode == SingleSelection) {
        selectItem(to);
        return;
    }

    m_selected.clear();
    for(int row = fromRow; row <= toRow; ++row) {
        ModelIndex idx = m_model->index(row, 0, m_rootIndex);
        if (idx.isValid()) {
            m_selected.push_back(idx);
        }
    }
    m_currentIndex = to;
    selectionChanged();
}
/*!
    Selects all items in the view.
 */
void AbstractItemView::selectAll() {
    if(!m_model || m_selectionMode == NoSelection) {
        return;
    }

    m_selected.clear();
    int count = m_model->rowCount(m_rootIndex);
    for(int i = 0; i < count; ++i) {
        ModelIndex idx = m_model->index(i, 0, m_rootIndex);
        if(idx.isValid()) {
            m_selected.push_back(idx);
        }
    }
    if(!m_selected.empty()) {
        m_currentIndex = m_selected.back();
    }
    selectionChanged();
}
/*!
    Returns true if the item at the given \a index is selected; otherwise returns false.
 */
bool AbstractItemView::isIndexSelected(const ModelIndex &index) const {
    if(!index.isValid()) {
        return false;
    }
    return std::find(m_selected.begin(), m_selected.end(), index) != m_selected.end();
}
/*!
    Sets the current index to the given \a index.
 */
void AbstractItemView::setCurrentIndex(const ModelIndex &index) {
    if(!isIndexValid(index)) {
        return;
    }
    m_currentIndex = index;
}
/*!
    Clears the current selection.
 */
void AbstractItemView::clearSelection() {
    m_selected.clear();
    m_currentIndex = ModelIndex();
    selectionChanged();
}
/*!
    Returns the list of selected indexes.
 */
std::list<ModelIndex> AbstractItemView::selectedIndexes() const {
    return m_selected;
}
/*!
    Sets the selected indexes to the given \a indexes.
 */
void AbstractItemView::setSelectedIndexes(const std::list<ModelIndex> &indexes) {
    m_selected.clear();
    for(const ModelIndex &index : indexes) {
        if(isIndexValid(index) &&
           std::find(m_selected.begin(), m_selected.end(), index) == m_selected.end()) {
            m_selected.push_back(index);
        }
    }
    m_currentIndex = m_selected.empty() ? ModelIndex() : m_selected.back();
    selectionChanged();
}
/*!
    Sets whether drag is \a enabled.
 */
void AbstractItemView::setDragEnabled(bool enabled) {
    m_dragEnabled = enabled;
}
/*!
    Sets whether drops are \a enabled.
 */
void AbstractItemView::setAcceptDrops(bool enabled) {
    m_acceptDrops = enabled;
}
/*!
    Sets the drag MIME \a type.
 */
void AbstractItemView::setDragMimeType(const TString &mimeType) {
    m_dragMimeType = mimeType;
}
/*!
    Sets the drag data \a role.
 */
void AbstractItemView::setDragDataRole(int role) {
    m_dragDataRole = role;
}
/*!
    Sets the drag \a operation.
 */
void AbstractItemView::setDragOperation(Widget::DragOperation operation) {
    m_dragOperation = operation;
}
/*!
    Sets the drop MIME \a types.
 */
void AbstractItemView::setDropMimeTypes(const StringList &mimeTypes) {
    m_dropMimeTypes = mimeTypes;
}
/*!
    Prepares a drag operation for the item at the given \a index.
 */
void AbstractItemView::prepareDrag(const ModelIndex &index) {
    if(!m_dragEnabled || !m_model || !index.isValid() || m_dragMimeType.isEmpty()) {
        return;
    }

    std::list<ModelIndex> indexes = selectedIndexes();
    if(std::find(indexes.begin(), indexes.end(), index) == indexes.end()) {
        indexes.push_back(index);
    }

    TString data;
    for(const ModelIndex &selected : indexes) {
        TString value = m_model->data(selected, m_dragDataRole).toString();
        if(value.isEmpty()) {
            continue;
        }
        if(!data.isEmpty()) {
            data += ';';
        }
        data += value;
    }
    Widget::setDragCandidate(this, m_dragMimeType, data, m_dragOperation);
}
/*!
    Handles a drop event with the given MIME \a type and \a data at position (\a x, \a y).
    Returns true if the drop was accepted; otherwise returns false.
 */
bool AbstractItemView::onDrop(const TString &mimeType, const TString &data, int x, int y) {
    if(!m_acceptDrops || data.isEmpty() ||
       std::find(m_dropMimeTypes.begin(), m_dropMimeTypes.end(), mimeType) == m_dropMimeTypes.end()) {
        return false;
    }
    dropped(mimeType, data, modelIndexAtPosition(Vector2(static_cast<float>(x), static_cast<float>(y))));
    return true;
}
/*!
    Returns the model index at the given \a position.
 */
ModelIndex AbstractItemView::modelIndexAtPosition(const Vector2 &position) {
    A_UNUSED(position);
    return ModelIndex();
}
/*!
    Dispatches a context menu event at the given \a pos.
    Returns true if the event was accepted; otherwise returns false.
 */
bool AbstractItemView::dispatchContextMenuEvent(const Vector2 &pos) {
    if(!isEnabled() || !isVisible() || !isHovered(pos)) {
        return false;
    }

    resetContextMenuEvent();

    Vector2 localPosition = mapFromGlobal(pos.x, pos.y);
    Vector2 eventPosition(localPosition.x, size().y - localPosition.y);
    onContextMenuRequested(eventPosition);
    ModelIndex index = modelIndexAtPosition(eventPosition);
    if(index.isValid()) {
        setCurrentIndex(index);
    }
    contextMenuRequested(localPosition);
    return isContextMenuEventAccepted();
}
/*!
    Handles a context menu requested event at the given \a position.
 */
void AbstractItemView::onContextMenuRequested(const Vector2 &position) {
    if(!m_model) {
        return;
    }

    ModelIndex index = modelIndexAtPosition(position);
    if(index.isValid()) {
        selectItem(index);
    } else if(!m_selected.empty()) {
        clearSelection();
    }

    updateSelectionVisuals();
}
/*!
    Updates the selection visuals by repainting the view.
 */
void AbstractItemView::updateSelectionVisuals() {
    repaint();
}
/*!
    Handles the drag finished event. The \a dropped parameter indicates whether the drag was dropped.
 */
void AbstractItemView::onDragFinished(bool dropped) {
    A_UNUSED(dropped);
}
/*!
    Returns the cell size.
 */
Vector2 AbstractItemView::cellSize() const {
    return Vector2();
}
/*!
    Activates the current item.
 */
void AbstractItemView::activateCurrentItem() {
    if(m_currentIndex.isValid()) {
        activated(m_currentIndex);
    }
}
/*!
    Returns the icon position.
 */
AbstractItemView::IconPosition AbstractItemView::iconPosition() const {
    return m_iconPosition;
}
/*!
    Returns true if the given \a index is valid; otherwise returns false.
 */
bool AbstractItemView::isIndexValid(const ModelIndex &index) const {
    return index.isValid() && index.model() == m_model;
}
/*!
    Emits the activated signal for the item at the given \a index.
 */
void AbstractItemView::activated(const ModelIndex &index) {
    emitSignal(_SIGNAL(activated(ModelIndex)), index);
}
/*!
    Emits the clicked signal for the item at the given \a index.
 */
void AbstractItemView::clicked(const ModelIndex &index) {
    emitSignal(_SIGNAL(clicked(ModelIndex)), index);
}
/*!
    Emits the pressed signal for the item at the given \a index.
 */
void AbstractItemView::pressed(const ModelIndex &index) {
    emitSignal(_SIGNAL(pressed(ModelIndex)), index);
}
/*!
    Emits the delegate area clicked signal for the item at the given \a index and \a area.
 */
void AbstractItemView::delegateAreaClicked(const ModelIndex &index, const TString &area) {
    emitSignal(_SIGNAL(delegateAreaClicked(ModelIndex,TString)), index, area);
}
/*!
    Emits the selection changed signal.
 */
void AbstractItemView::selectionChanged() {
    emitSignal(_SIGNAL(selectionChanged()));
}
/*!
    Emits the dropped signal with the given MIME \a type, \a data, and \a index.
 */
void AbstractItemView::dropped(const TString &mimeType, const TString &data, const ModelIndex &index) {
    emitSignal(_SIGNAL(dropped(TString,TString,ModelIndex)), mimeType, data, index);
}

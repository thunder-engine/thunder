#include "createwidget.h"

#include "components/widget.h"
#include "../uiedit.h"

CreateWidget::CreateWidget(const TString &type, UiEdit *editor, UndoCommand *group) :
        UndoCommand(TString("Create ") + type, group),
        m_type(type),
        m_editor(editor) {

}

void CreateWidget::undo() {
    for(auto uuid : m_objects) {
        Object *object = Engine::findObject(uuid);
        if(object) {
            delete object;
        }
    }

    m_editor->setSelection(nullptr);
    for(auto uuid : m_selected) {
        Object *object = Engine::findObject(uuid);
        if(object) {
            m_editor->setSelection(object);
        }
    }

    m_editor->selectionChanged();
}

void CreateWidget::redo() {
    m_objects.clear();
    m_selected.clear();

    for(auto it : m_editor->selected()) {
        m_selected.push_back(it->uuid());
    }

    Widget *root = m_editor->m_documentRoot;
    Object *parent = root;
    if(!m_editor->selected().empty()) {
        parent = m_editor->selected().front();        
    }

    Object *object = Widget::createWidget(m_type, m_type, parent);
    if(object) {
        m_objects.push_back(object->uuid());
    }

    m_editor->setSelection(object);

    m_editor->selectionChanged();
}
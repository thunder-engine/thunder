#ifndef CREATEWIDGET_H
#define CREATEWIDGET_H

#include <editor/undostack.h>

class UiEdit;

class CreateWidget : public UndoCommand {
public:
    CreateWidget(const TString &type, UiEdit *editor, UndoCommand *group = nullptr);
    void undo() override;
    void redo() override;

protected:
    std::list<uint32_t> m_objects;
    std::list<uint32_t> m_selected;

    TString m_type;
    UiEdit *m_editor;

};

#endif // CREATEWIDGET_H
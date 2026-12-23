#ifndef DELETENODES_H
#define DELETENODES_H

#include <editor/undostack.h>
#include "../graphcontrollerbase.h"

#include <pugixml.hpp>

class DeleteNodes : public UndoCommand {
public:
    DeleteNodes(const std::list<int32_t> &selection, GraphControllerBase *ctrl, const TString &name = "Delete Node", UndoCommand *parent = nullptr);

    void undo() override;
    void redo() override;

private:
    std::list<int32_t> m_indices;
    pugi::xml_document m_document;

    GraphControllerBase *m_controller;

};

#endif // DELETENODES_H

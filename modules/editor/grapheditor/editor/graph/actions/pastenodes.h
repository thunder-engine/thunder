#ifndef PASTENODES_H
#define PASTENODES_H

#include <editor/undostack.h>
#include "../graphcontrollerbase.h"

#include <pugixml.hpp>

class PasteNodes : public UndoCommand {
public:
    PasteNodes(const std::string &data, int x, int y, GraphControllerBase *ctrl, const TString &name = "Paste Node", UndoCommand *parent = nullptr);

    void undo() override;
    void redo() override;

private:
    GraphControllerBase *m_controller;

    pugi::xml_document m_document;
    std::list<int32_t> m_list;
    std::list<int32_t> m_lastSelect;

    Vector2 m_pos;

};

#endif // PASTENODES_H

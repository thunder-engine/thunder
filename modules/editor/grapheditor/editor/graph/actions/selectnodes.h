#ifndef SELECTNODES_H
#define SELECTNODES_H

#include <editor/undostack.h>
#include "../graphcontrollerbase.h"

class SelectNodes : public UndoCommand {
public:
    SelectNodes(const std::list<int32_t> &nodes, const std::list<int32_t> &links, GraphControllerBase *ctrl, const TString &name = "Select Node", UndoCommand *parent = nullptr);

    void undo() override;
    void redo() override;

private:
    std::list<int32_t> m_nodes;
    std::list<int32_t> m_links;

    GraphControllerBase *m_controller;

};

#endif // SELECTNODES_H

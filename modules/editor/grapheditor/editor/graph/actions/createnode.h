#ifndef CREATENODE_H
#define CREATENODE_H

#include <editor/undostack.h>
#include "../graphcontrollerbase.h"

class CreateNode : public UndoCommand {
public:
    CreateNode(const TString &type, int x, int y, GraphControllerBase *ctrl, int node = -1, int port = -1, bool out = false, const TString &name = "Create Node", UndoCommand *parent = nullptr);

    void undo() override;
    void redo() override;

private:
    std::list<int32_t> m_list;
    TString m_type;
    Vector2 m_point;

    GraphControllerBase *m_controller;

    int32_t m_node;

    int32_t m_linkIndex;
    int32_t m_fromNode;
    int32_t m_fromPort;

    bool m_out;

};

#endif // CREATENODE_H

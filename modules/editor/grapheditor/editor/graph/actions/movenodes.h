#ifndef MOVENODES_H
#define MOVENODES_H

#include <editor/undostack.h>

class GraphController;
class NodeWidget;

class MoveNodes : public UndoCommand {
public:
    MoveNodes(const std::list<NodeWidget *> &selection, GraphController *ctrl, const TString &name = "Move Node", UndoCommand *parent = nullptr);

    void undo() override;
    void redo() override;

private:
    GraphController *m_controller;

    std::vector<int32_t> m_indices;
    std::vector<Vector2> m_points;

};

#endif // MOVENODES_H

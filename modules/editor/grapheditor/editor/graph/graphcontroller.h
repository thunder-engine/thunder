#ifndef LEGACYGRAPHCONTROLLER_H
#define LEGACYGRAPHCONTROLLER_H

#include <object.h>
#include <editor/undostack.h>

#include <graph/abstractnodegraph.h>
#include <graph/graphcontrollerbase.h>

class GraphView;
class NodeWidget;
class PortWidget;

class GraphController : public Object {
    A_OBJECT(GraphController, Object, Editor)

    A_METHODS(
        A_SIGNAL(GraphController::copied)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    GraphController();
    void setView(GraphView *view);

    AbstractNodeGraph *graph();
    void setGraph(AbstractNodeGraph *graph);

    Object::ObjectList selected();
    void selectNodes(const std::list<int32_t> &nodes);

    std::list<int32_t> selectedLinks() const;
    void selectLinks(const std::list<int32_t> &links);

    void composeLinks();
    GraphControllerBase *commandContext() { return &m_commandContext; }
    int gridCell() const;
    bool isInputCaptured() const;
    void update();

    void copySelected();
    const std::string &copyData() const;

    void onSelectNodes(const std::list<int32_t> &nodes, bool additive = false);
    void onSelectLinks(const std::list<int32_t> &links, bool additive = false);

public: // signals
    void copied();

private:
    NodeWidget *hoveredNode(const Vector2 &pos);
    PortWidget *hoveredPort(const Vector2 &pos);
    int32_t hoveredLink(const Vector2 &pos);

    void zoomView(float delta);

    void rubberBandBehavior(const Vector2 &pos);
    void deleteNodes();
    void deleteLinks();

    void dragSelection(const Vector2 &position);
    void cancelDrag();
    void beginDrag(NodeWidget *hovered);
    void endDrag();

private:
    std::list<int32_t> m_selectedNodes;
    std::list<int32_t> m_softSelected;
    std::list<int32_t> m_selectedLinks;

    std::string m_copyData;

    Vector2 m_originMousePos;

    std::list<Vector2> m_selectedOrigins;
    std::list<Vector2> m_softOrigins;

    Vector2 m_mouseSaved;
    Vector2 m_mouseDelta;

    Widget *m_dragWidget;

    AbstractNodeGraph *m_graph;

    GraphView *m_view;

    int32_t m_zoom;
    bool m_isPanning;
    GraphControllerAdapter<GraphController> m_commandContext;

};

#endif // LEGACYGRAPHCONTROLLER_H

#ifndef LEGACYGRAPHCONTROLLER_H
#define LEGACYGRAPHCONTROLLER_H

#include <viewport/legacycameracontroller.h>
#include <editor/undostack.h>

#include <graph/abstractnodegraph.h>
#include <graph/graphcontrollerbase.h>

class LegacyGraphView;
class NodeWidget;
class PortWidget;

class LegacyGraphController : public LegacyCameraController {
    Q_OBJECT

public:
    LegacyGraphController();
    void setView(LegacyGraphView *view);

    AbstractNodeGraph *graph();
    void setGraph(AbstractNodeGraph *graph);

    Object::ObjectList selected() override;
    void selectNodes(const std::list<int32_t> &nodes);

    std::list<int32_t> selectedLinks() const;
    void selectLinks(const std::list<int32_t> &links);

    void composeLinks();
    GraphControllerBase *commandContext() { return &m_commandContext; }

    void copySelected();
    const std::string &copyData() const;

    void onSelectNodes(const std::list<int32_t> &nodes, bool additive = false);
    void onSelectLinks(const std::list<int32_t> &links, bool additive = false);

signals:
    void copied();

private:
    void update() override;

    NodeWidget *hoveredNode(const Vector2 &pos);
    PortWidget *hoveredPort(const Vector2 &pos);
    int32_t hoveredLink(const Vector2 &pos);

    void cameraMove(const Vector3 &delta) override;

    void cameraZoom(float delta) override;

    void resize(int32_t width, int32_t height) override;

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

    Widget *m_dragWidget;

    AbstractNodeGraph *m_graph;

    LegacyGraphView *m_view;

    int32_t m_zoom;
    GraphControllerAdapter<LegacyGraphController> m_commandContext;

};

#endif // LEGACYGRAPHCONTROLLER_H

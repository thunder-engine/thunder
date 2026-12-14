#include "graphcontroller.h"
#include "graphview.h"

#include "graphwidgets/nodewidget.h"
#include "graphwidgets/groupwidget.h"
#include "graphwidgets/portwidget.h"

#include "actions/movenodes.h"
#include "actions/selectnodes.h"
#include "actions/deletenodes.h"
#include "actions/deletelinks.h"

#include <input.h>
#include <canvas.h>

#include <viewport/handletools.h>

#include <pugixml.hpp>
#include <algorithm>
#include <sstream>

GraphController::GraphController() :
        m_mouseSaved(0.0f),
        m_mouseDelta(0.0f),
        m_dragWidget(nullptr),
        m_graph(nullptr),
        m_view(nullptr),
        m_zoom(1),
        m_isPanning(false),
        m_commandContext(this) {
}

void GraphController::setView(GraphView *view) {
    m_view = view;
}

AbstractNodeGraph *GraphController::graph() {
    return m_graph;
}

void GraphController::setGraph(AbstractNodeGraph *graph) {
    m_graph = graph;

    m_dragWidget = nullptr;

    m_selectedNodes.clear();
    m_softSelected.clear();

    GraphNode *defaultNode = m_graph->defaultNode();
    if(defaultNode) {
        selectNodes({ m_graph->node(defaultNode) });
    }
}

Object::ObjectList GraphController::selected() {
    Object::ObjectList result;
    for(auto it : m_selectedNodes) {
        result.push_back(m_graph->node(it));
    }
    if(result.empty()) {
        for(auto it : m_selectedLinks) {
            result.push_back(m_graph->link(it));
        }
    }
    if(result.empty()) {
        return {m_graph};
    }
    return result;
}

std::list<int32_t> GraphController::selectedLinks() const {
    return m_selectedLinks;
}

int GraphController::gridCell() const {
    if(!m_view) {
        return 1;
    }

    float scale = 1.1f - (static_cast<float>(m_zoom) / 10.0f);
    float gridSize = m_view->view().size().y / scale * 0.01f;
    int result = 1;
    while(result < gridSize) {
        result *= 10;
    }
    return result;
}

bool GraphController::isInputCaptured() const {
    return m_isPanning || m_dragWidget ||
           (m_view && m_view->rubberBand() && m_view->rubberBand()->isEnabled());
}

void GraphController::selectNodes(const std::list<int32_t> &nodes) {
    for(auto it : m_selectedNodes) {
        GraphNode *node = m_graph->node(it);
        if(node) {
            NodeWidget *widget = dynamic_cast<NodeWidget *>(node->widget());
            if(widget) {
                widget->setSelected(false);
            }
        }
    }
    m_selectedNodes = nodes;

    m_selectedLinks.clear();
    composeLinks();

    for(auto it : nodes) {
        GraphNode *node = m_graph->node(it);
        if(node) {
            NodeWidget *widget = dynamic_cast<NodeWidget *>(node->widget());
            if(widget) {
                widget->setSelected(true);
            }
        }
    }

    m_view->notifySelectionChanged();
}

void GraphController::selectLinks(const std::list<int32_t> &links) {
    for(auto it : m_selectedNodes) {
        GraphNode *node = m_graph->node(it);
        if(node) {
            NodeWidget *widget = dynamic_cast<NodeWidget *>(node->widget());
            if(widget) {
                widget->setSelected(false);
            }
        }
    }
    m_selectedNodes.clear();

    m_selectedLinks = links;
    composeLinks();

    m_view->notifySelectionChanged();
}

void GraphController::composeLinks() {
    m_view->composeLinks();
}

void GraphController::copySelected() {
    pugi::xml_document doc;

    pugi::xml_node nodesElement = doc.append_child("nodes");
    for(auto it : m_selectedNodes) {
        GraphNode *node = m_graph->node(it);
        if(node->isRemovable()) {
            pugi::xml_node element = nodesElement.append_child("node");
            node->toXml(element);
        }
    }

    std::stringstream stream;
    doc.save(stream);
    m_copyData = stream.str();

    emitSignal(_SIGNAL(copied()));
}

const std::string &GraphController::copyData() const {
    return m_copyData;
}

void GraphController::onSelectNodes(const std::list<int32_t> &nodes, bool additive) {
    if(nodes != m_selectedNodes || !m_selectedLinks.empty()) {
        std::list<int32_t> local = nodes;
        if(additive) {
            local.insert(local.end(), m_selectedNodes.begin(), m_selectedNodes.end());
        }

        m_view->undoRedo()->push(new SelectNodes(local, {}, commandContext()));
    }
}

void GraphController::onSelectLinks(const std::list<int32_t> &links, bool additive) {
    if(links != m_selectedLinks || !m_selectedNodes.empty()) {
        std::list<int32_t> local = links;
        if(additive) {
            local.insert(local.end(), m_selectedLinks.begin(), m_selectedLinks.end());
        }

        m_view->undoRedo()->push(new SelectNodes({}, links, commandContext()));
    }
}

void GraphController::rubberBandBehavior(const Vector2 &pos) {
    Vector2 topLeft(MIN(m_originMousePos.x, pos.x), MIN(m_originMousePos.y, pos.y));
    Vector2 bottomRight(MAX(m_originMousePos.x, pos.x), MAX(m_originMousePos.y, pos.y));

    Frame *rubberBand = m_view->rubberBand();
    rubberBand->setPosition(Vector3(topLeft, 0.0f));
    rubberBand->setSize(bottomRight - topLeft);

    std::list<int32_t> list;
    for(auto node : m_graph->nodes()) {
        NodeWidget *widget = static_cast<NodeWidget *>(node->widget());
        if(widget) {
            Vector2 nodeTopLeft(widget->position().x, widget->position().y - widget->size().y);
            Vector2 nodeBottomRight(nodeTopLeft + widget->size());

            bool intersects = topLeft.x <= nodeBottomRight.x && bottomRight.x >= nodeTopLeft.x &&
                              topLeft.y <= nodeBottomRight.y && bottomRight.y >= nodeTopLeft.y;
            if(intersects) {
                widget->setSelected(true);
                list.push_back(m_graph->node(node));
            } else {
                widget->setSelected(false);
            }
        }
    }

    if(Input::isMouseButtonUp(Input::MOUSE_LEFT) || m_view->isCreationLink()) {
        m_view->rubberBand()->setEnabled(false);
        m_view->rubberBand()->setVisible(false);
        if(list.empty()) {
            GraphNode *defaultNode = m_graph->defaultNode();
            if(defaultNode) {
                list.push_back(m_graph->node(defaultNode));
            }
            m_softSelected.clear();
        }
        onSelectNodes(list);
    }
}

void GraphController::deleteNodes() {
    std::list<int32_t> selection;
    for(auto it : m_selectedNodes) {
        if(m_graph->node(it)->isRemovable()) {
            selection.push_back(it);
        }
    }
    if(!selection.empty()) {
        m_view->undoRedo()->push(new DeleteNodes(selection, commandContext()));
    }
}

void GraphController::deleteLinks() {
    m_view->undoRedo()->push(new DeleteLinks(m_selectedLinks, commandContext()));
}

void GraphController::dragSelection(const Vector2 &position) {
    Vector2 deltaPos(position - m_originMousePos);

    int snap = m_view->gridCell();

    auto selectedOrigin = m_selectedOrigins.begin();
    for(auto it : m_selectedNodes) {
        GraphNode *node = m_graph->node(it);
        Widget *widget = node->widget();
        Vector2 newPos(*selectedOrigin + deltaPos);

        for(int n = 0; n < 2; n++) {
            newPos[n] = snap * int(newPos[n] / (float)snap);
        }

        widget->setPosition(Vector3(newPos, 0.0f));
        ++selectedOrigin;
    }

    auto softOrigin = m_softOrigins.begin();
    for(auto it : m_softSelected) {
        GraphNode *node = m_graph->node(it);
        Widget *widget = node->widget();
        Vector2 newPos(*softOrigin + deltaPos);

        for(int n = 0; n < 2; n++) {
            newPos[n] = snap * int(newPos[n] / (float)snap);
        }

        widget->setPosition(Vector3(newPos, 0.0f));
        ++softOrigin;
    }
    m_view->composeLinks();
}

void GraphController::cancelDrag() {
    auto selectedOrigin = m_selectedOrigins.begin();
    for(auto it : m_selectedNodes) {
        GraphNode *node = m_graph->node(it);
        Widget *widget = node->widget();
        widget->setPosition(Vector3(*selectedOrigin, 0.0f));
        ++selectedOrigin;
    }
    auto softOrigin = m_softOrigins.begin();
    for(auto it : m_softSelected) {
        GraphNode *node = m_graph->node(it);
        Widget *widget = node->widget();
        widget->setPosition(Vector3(*softOrigin, 0.0f));
        ++softOrigin;
    }
    m_view->composeLinks();
    m_softSelected.clear();
    m_dragWidget = nullptr;
}

void GraphController::beginDrag(NodeWidget *hovered) {
    m_softSelected.clear();

    GroupWidget *group = dynamic_cast<GroupWidget *>(hovered);
    if(group) {
        Widget *groupWidget = group;
        Vector2 groupTopLeft(groupWidget->position().x, groupWidget->position().y);
        Vector2 groupBottomRight(groupTopLeft + groupWidget->size());

        for(auto node : m_graph->nodes()) {
            NodeWidget *widget = static_cast<NodeWidget *>(node->widget());
            if(group == widget) {
                continue;
            }
            Vector2 nodeTopLeft(widget->position().x, widget->position().y);
            Vector2 nodeBottomRight(nodeTopLeft + widget->size());

            bool contains = nodeTopLeft.x >= groupTopLeft.x && nodeTopLeft.y >= groupTopLeft.y &&
                            nodeBottomRight.x <= groupBottomRight.x &&
                            nodeBottomRight.y <= groupBottomRight.y;
            if(contains && std::find(m_selectedNodes.begin(), m_selectedNodes.end(),
                                     m_graph->node(widget->node())) == m_selectedNodes.end()) {
                m_softSelected.push_back(m_graph->node(widget->node()));
            }
        }
    }

    m_selectedOrigins.clear();
    for(auto it : m_selectedNodes) {
        GraphNode *node = m_graph->node(it);
        NodeWidget *widget = static_cast<NodeWidget *>(node->widget());
        if(widget) {
            m_selectedOrigins.push_back(widget->position());
        }
    }

    m_softOrigins.clear();
    for(auto it : m_softSelected) {
        GraphNode *node = m_graph->node(it);
        NodeWidget *widget = static_cast<NodeWidget *>(node->widget());
        if(widget) {
            m_softOrigins.push_back(widget->position());
        }
    }

    m_dragWidget = hovered;
}

void GraphController::endDrag() {
    std::list<NodeWidget *> list;
    for(auto it : m_selectedNodes) {
        list.push_back(static_cast<NodeWidget *>(m_graph->node(it)->widget()));
    }
    for(auto it : m_softSelected) {
        list.push_back(static_cast<NodeWidget *>(m_graph->node(it)->widget()));
    }
    m_view->undoRedo()->push(new MoveNodes(list, commandContext()));

    m_dragWidget = nullptr;
}

void GraphController::update() {
    Vector4 inputMouse(Input::mousePosition());
    Vector2 mouse(inputMouse.x, inputMouse.y);
    if(Input::isMouseButtonDown(Input::MOUSE_RIGHT) ||
       Input::isMouseButtonDown(Input::MOUSE_MIDDLE)) {
        m_mouseSaved = mouse;
    }

    m_mouseDelta = mouse - m_mouseSaved;
    if(Input::isMouseButton(Input::MOUSE_RIGHT) ||
       Input::isMouseButton(Input::MOUSE_MIDDLE)) {
        if(m_mouseDelta != Vector2()) {
            Widget &view = m_view->view();
            view.setPosition(view.position() + Vector3(m_mouseDelta, 0.0f));
            m_isPanning = true;
        }
        m_mouseSaved = mouse;
    }
    if(Input::isMouseButtonUp(Input::MOUSE_RIGHT)) {
        if(!m_isPanning) {
            m_view->showMenu();
        }
        m_isPanning = false;
    }
    if(Input::isMouseButtonUp(Input::MOUSE_MIDDLE)) {
        m_isPanning = false;
    }

    float scrollDelta = Input::mouseScrollDelta();
    if(scrollDelta != 0.0f) {
        zoomView(scrollDelta);
    }

    Vector4 mousePosition(Input::mousePosition());

    Widget *parentRect = &m_view->view();
    Vector2 parentSize(parentRect->size());
    Vector2 contentMouse(mousePosition.x, mousePosition.y);
    if(Canvas *canvas = parentRect->canvas()) {
        contentMouse = canvas->mapToContent(contentMouse);
    }
    Vector2 localPos(parentRect->worldTransform().inverse() * Vector3(contentMouse, 0.0f));
    Vector2 pos(localPos.x - parentSize.x * 0.5f,
                localPos.y - parentSize.y * 0.5f);

    NodeWidget *hovered = hoveredNode(contentMouse);

    if(Input::isMouseButtonDown(Input::MOUSE_LEFT)) {
        if(hovered == nullptr && !m_view->isCreationLink()) {
            m_originMousePos = pos;
        }
    }

    Frame *rubberBand = m_view->rubberBand();

    if(rubberBand->isEnabled()) {
        rubberBandBehavior(pos);
    } else if(!m_view->isCreationLink()) {
        if(hovered && Input::isMouseButtonDown(Input::MOUSE_LEFT)) {
            m_originMousePos = pos;
        }

        if(Input::isMouseButtonUp(Input::MOUSE_LEFT)) {
            if(m_dragWidget) {
                endDrag();
                m_originMousePos = pos;
            } else if(hovered) {
                onSelectNodes({ m_graph->node(hovered->node()) }, Input::isKey(Input::KEY_LEFT_CONTROL));
                m_softSelected.clear();
            } else {
                int link = hoveredLink(localPos);
                if(link > -1) {
                    onSelectLinks({link});
                } else {
                    onSelectNodes({});
                }
            }
        }

        if(m_dragWidget) {
            if(Input::isMouseButton(Input::MOUSE_LEFT)) {
                dragSelection(pos);
            }

            if(Input::isMouseButtonDown(Input::MOUSE_RIGHT)) { // Cancel drag
                cancelDrag();
            }
        } else if(Input::isMouseButton(Input::MOUSE_LEFT) && (pos - m_originMousePos).length() > 5.0f) { // Drag sensor = 5.0f
            if(hovered) {
                if(m_selectedNodes.empty() || !hovered->isSelected()) { // Select on drag
                    onSelectNodes({ m_graph->node(hovered->node()) });
                }

                beginDrag(hovered);
            } else {
                rubberBand->setEnabled(true);
                rubberBand->setVisible(true);
                rubberBand->raise();
                rubberBand->setPosition(Vector3(m_originMousePos, 0.0f));
                rubberBand->setSize(Vector2(0.0f));
            }
        }

        if(Input::isKeyDown(Input::KEY_DELETE)) {
            if(!m_selectedNodes.empty()) {
                deleteNodes();
            }

            if(!m_selectedLinks.empty()) {
                deleteLinks();
            }
        }
    } else {
        if(Input::isMouseButtonUp(Input::MOUSE_LEFT)) {
            if(hovered) {
                m_view->cancelLinkCreation();
            } else {
                m_view->showMenu();
            }
        }
    }
}

NodeWidget *GraphController::hoveredNode(const Vector2 &pos) {
    NodeWidget *hovered = nullptr;

    for(auto node : m_graph->nodes()) {
        NodeWidget *widget = static_cast<NodeWidget *>(node->widget());
        if(widget) {
            if(widget->header()->isHovered(pos)) {
                hovered = widget;
            }
        }
    }

    return hovered;
}

PortWidget *GraphController::hoveredPort(const Vector2 &pos) {
    for(auto node : m_graph->nodes()) {
        for(auto &port : node->ports()) {
            PortWidget *widget = static_cast<PortWidget *>(port.m_widget);
            if(widget) {
                if(widget->isHovered(pos)) {
                    return widget;
                }
            }
        }
    }

    return nullptr;
}

int GraphController::hoveredLink(const Vector2 &pos) {
    Widget *parentTransform = &m_view->view();
    Matrix4 worlToView(parentTransform->worldTransform().inverse());

    for(auto it : m_graph->links()) {
        Vector3Vector points;
        if(it->iport) {
            Vector3 b, e;
            PortWidget *widget = static_cast<PortWidget *>(it->oport->m_widget);
            if(widget) {
                Widget *knob = widget->knob();
                b = worlToView * (knob->worldTransform() * Vector3(knob->size() * 0.5f, 0.0f));
            }

            widget = static_cast<PortWidget *>(it->iport->m_widget);
            if(widget) {
                Widget *knob = widget->knob();
                e = worlToView * (knob->worldTransform() * Vector3(knob->size() * 0.5f, 0.0f));
            }

            points = Mathf::pointsCurve(b, e, Vector3(b.x + 40.0f, b.y, b.z), Vector3(e.x - 40.0f, e.y, e.z), 10);
        } else {
            Widget *widget = it->sender->widget();
            points.push_back(worlToView * (widget->worldTransform() * Vector3(widget->size() * 0.5f, 0.0f)));

            widget = it->receiver->widget();
            points.push_back(worlToView * (widget->worldTransform() * Vector3(widget->size() * 0.5f, 0.0f)));
        }

        float distance = HandleTools::distanceToPath(Matrix4(), points, pos, false);
        if(distance < 10.0f) {
            return m_graph->link(it);
        }
    }

    return -1;
}

void GraphController::zoomView(float delta) {
    m_zoom += (delta > 0) ? -1 : 1;

    if(m_zoom >= 1 && m_zoom <= 10) {
        float scale = 1.1f - ((float)m_zoom / 10.0f);
        m_view->view().setScale(scale);
        m_view->setPortLabelsVisible(scale > 0.5f);
    } else {
        m_zoom = CLAMP(m_zoom, 1, 10);
    }
}

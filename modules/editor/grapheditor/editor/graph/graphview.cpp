#include "graphview.h"

#include <action.h>
#include <canvas.h>
#include <frame.h>
#include <input.h>
#include <log.h>
#include <menu.h>
#include <widget.h>
#include <resources/material.h>
#include <systems/rendersystem.h>

#include <editor/asseteditor.h>
#include <editor/editorsettings.h>

#include <graph/graphcontroller.h>
#include <graph/graphnode.h>
#include <graph/graphwidgets/groupwidget.h>
#include <graph/graphwidgets/linksrender.h>
#include <graph/graphwidgets/nodewidget.h>
#include <graph/graphwidgets/portwidget.h>
#include <graph/actions/changenodeproperty.h>
#include <graph/actions/createlink.h>
#include <graph/actions/createnode.h>
#include <graph/actions/deletelinks.h>
#include <graph/actions/deletenodes.h>
#include <graph/actions/pastenodes.h>

#include <string>
#include <vector>

namespace {
    const char *gLinksRender("LinksRender");
    const char *gFrame("Frame");
    const char *gGridColor("Viewport/Grid/Color");

    void registerGraphWidgets() {
        static bool registered = false;
        if(!registered) {
            NodeWidget::registerClassFactory(Engine::renderSystem());
            GroupWidget::registerClassFactory(Engine::renderSystem());
            PortWidget::registerClassFactory(Engine::renderSystem());
            LinksRender::registerClassFactory(Engine::renderSystem());
            registered = true;
        }
    }
}

class GraphGridWidget : public Widget {
public:
    explicit GraphGridWidget(GraphView *graphView) :
            m_graphView(graphView),
            m_material(nullptr) {
        Material *material = Engine::loadResource<Material>(".editor/grid.shader");
        if(material) {
            m_material = material->createInstance();

            const int32_t ortho = 1;
            const int32_t orientation = 1;
            const int32_t yOnly = 0;
            const int32_t gridMode = 1;

            Vector4 gridColor(0.4f, 0.4f, 0.4f, 0.8f);
            m_material->setVector4("mainColor", &gridColor);
            gridColor.w = MIN(gridColor.w * 1.25f, 1.0f);
            m_material->setVector4("gridColor", &gridColor);

            m_material->setInteger("ortho", &ortho);
            m_material->setInteger("yOnly", &yOnly);
            m_material->setInteger("orientation", &orientation);
            m_material->setInteger("gridMode", &gridMode);
        }
        if(!m_material) {
            aError() << "Unable to load the graph grid material.";
        }
    }

    ~GraphGridWidget() override {
        delete m_material;
    }

    void draw() override {
        Canvas *uiCanvas = canvas();
        if(m_material && uiCanvas && m_graphView) {
            Widget &content = m_graphView->view();
            if(content.size().x > 0.0f && content.size().y > 0.0f) {

                const float gridScale = static_cast<float>(m_graphView->gridCell()) *
                                        content.worldScale();
                const Vector3 gridOrigin = content.worldTransform() *
                        Vector3(content.size() * 0.5f, 0.0f);
                const Vector2 gridOffset(-gridOrigin.x, -gridOrigin.y);
                const float lineWidth = 1.0f /
                        MAX(uiCanvas->contentScale(), EPSILON);

                m_material->setFloat("scale", &gridScale);
                m_material->setVector2("gridOffset", &gridOffset);
                m_material->setFloat("width", &lineWidth);
                uiCanvas->drawRect(m_material, m_graphView);
            }
        }
        Widget::draw();
    }

private:
    GraphView *m_graphView;
    MaterialInstance *m_material;
};

class GraphViewProxy : public Object {
    A_OBJECT(GraphViewProxy, Object, Proxy)
    A_METHODS(
        A_SLOT(GraphViewProxy::onPortPressed),
        A_SLOT(GraphViewProxy::onPortReleased),
        A_SLOT(GraphViewProxy::onGraphUpdated),
        A_SLOT(GraphViewProxy::onGraphLoaded)
    )

public:
    void setView(GraphView *view) {
        m_view = view;
    }

    void onPortPressed(int port) {
        NodeWidget *node = dynamic_cast<NodeWidget *>(sender());
        if(node && m_view) {
            if(Input::isKey(Input::KEY_LEFT_ALT)) {
                m_view->deleteLink(node, port);
            } else {
                m_view->createLink(node, port);
            }
        }
    }

    void onPortReleased(int port) {
        NodeWidget *node = dynamic_cast<NodeWidget *>(sender());
        if(node && m_view) {
            m_view->buildLink(node, port);
        }
    }

    void onGraphUpdated() {
        if(m_view) {
            m_view->onGraphUpdated();
        }
    }

    void onGraphLoaded() {
        if(m_view) {
            m_view->onGraphLoaded();
        }
    }

private:
    GraphView *m_view = nullptr;
};

GraphView::GraphView() :
        m_graphController(new GraphController()),
        m_graph(nullptr),
        m_undoStack(nullptr),
        m_proxy(new GraphViewProxy),
        m_view(nullptr),
        m_createMenu(nullptr),
        m_linksRender(nullptr),
        m_rubberBand(nullptr),
        m_creationPosition(0.0f),
        m_portLabelsVisible(true),
        m_initialized(false),
        m_updateLinks(false),
        m_editor(nullptr) {

    m_graphController->setView(this);
    registerGraphWidgets();
    m_proxy->setView(this);
}

GraphView::~GraphView() {
    delete m_proxy;
    delete m_graphController;
}

void GraphView::initialize() {
    if(m_initialized) {
        return;
    }
    m_initialized = true;
    m_view = Widget::createWidget<Widget>("View", this);
    if(!m_view) {
        aError() << "Unable to create the graph widget root.";
        return;
    }
    m_view->setAnchors(Vector2(0.0f), Vector2(1.0f));

    GraphGridWidget *grid = new GraphGridWidget(this);
    grid->setName("GraphGrid");
    setSubWidget(grid);
    grid->setAnchors(Vector2(0.0f), Vector2(1.0f));
    grid->setEnabled(false);

    m_linksRender = Widget::createWidget<LinksRender>(gLinksRender, m_view);
    if(!m_linksRender) {
        aError() << "Unable to create the graph link renderer.";
        return;
    }

    m_rubberBand = Widget::createWidget<Frame>(gFrame, m_view);
    if(!m_rubberBand) {
        aError() << "Unable to create the graph selection frame.";
        return;
    }
    m_rubberBand->setBackgroundColor(Vector4(0.376f, 0.376f, 0.376f, 0.3f));
    m_rubberBand->setBorderColor(Vector4(0.6f, 0.6f, 0.6f, 1.0f));
    m_rubberBand->setPivot(Vector2(0.0f));
    m_rubberBand->setEnabled(false);
    m_rubberBand->setVisible(false);

    m_createMenu = Widget::createWidget<Menu>("CreateNodeMenu", this);
    if(!m_createMenu) {
        aError() << "Unable to create the graph node menu.";
        return;
    }
    m_createMenu->setAnchors(Vector2(0.0f), Vector2(0.0f));
    m_createMenu->setPivot(Vector2(0.0f, 1.0f));
    m_createSubmenus[""] = m_createMenu;
    connect(m_createMenu, _SIGNAL(actionTriggered(Action *)), this,
            _SLOT(onComponentSelected(Action *)));
}

void GraphView::setUndoStack(UndoStack *undoStack) {
    m_undoStack = undoStack;
}

void GraphView::setGraph(AbstractNodeGraph *graph) {
    m_graph = graph;
    if(!m_graph || !m_initialized || !m_createMenu) {
        return;
    }

    m_graphController->setGraph(m_graph);
    Object::connect(m_graph, _SIGNAL(graphUpdated()), m_proxy, _SLOT(onGraphUpdated()));
    Object::connect(m_graph, _SIGNAL(graphLoaded()), m_proxy, _SLOT(onGraphLoaded()));
    createNodeMenu();
    onGraphUpdated();
}

void GraphView::setPortLabelsVisible(bool visible) {
    m_portLabelsVisible = visible;
    if(!m_graph) {
        return;
    }

    for(GraphNode *node : m_graph->nodes()) {
        if(node) {
            for(NodePort &port : node->ports()) {
                PortWidget *widget = dynamic_cast<PortWidget *>(port.m_widget);
                if(widget) {
                    widget->setLabelVisible(visible);
                }
            }
        }
    }
}

AbstractNodeGraph *GraphView::graph() const {
    return m_graph;
}

void GraphView::createNodeMenu() {
    m_nodeActions.clear();
    m_createMenu->clear();
    m_createSubmenus.clear();
    m_createSubmenus[""] = m_createMenu;

    StringList types = m_graph->nodeList();
    types.sort();
    for(const TString &type : types) {
        addNodeMenu(type);
    }
}

void GraphView::addNodeMenu(const TString &type) {
    std::vector<TString> parts;
    std::string source(type.data());
    size_t start = 0;
    while(start < source.size()) {
        size_t end = source.find('/', start);
        if(end == std::string::npos) {
            end = source.size();
        }
        if(end > start) {
            parts.push_back(TString(source.substr(start, end - start)));
        }
        start = end + 1;
    }

    if(parts.empty()) {
        return;
    }

    Menu *menu = m_createMenu;
    TString path;
    for(size_t index = 0; index + 1 < parts.size(); ++index) {
        if(!path.isEmpty()) {
            path += TString("/");
        }
        path += parts[index];
        auto submenuIt = m_createSubmenus.find(path);
        if(submenuIt == m_createSubmenus.end()) {
            Menu *submenu = Widget::createWidget<Menu>(path, menu);
            if(!submenu) {
                return;
            }
            menu->addSubmenu(parts[index], submenu);
            connect(submenu, _SIGNAL(actionTriggered(Action *)), this,
                    _SLOT(onComponentSelected(Action *)));
            submenuIt = m_createSubmenus.insert(std::make_pair(path, submenu)).first;
        }
        menu = submenuIt->second;
    }

    Action *action = menu->addAction(parts.back());
    if(action) {
        m_nodeActions[action] = type;
    }
}

void GraphView::notifySelectionChanged() {
    emitSignal(_SIGNAL(selectionChanged()));
}

void GraphView::composeLinks() {
    if(!m_graph || !m_linksRender || !m_graphController) {
        return;
    }
    Object::ObjectList selectedLinks;
    for(int32_t index : m_graphController->selectedLinks()) {
        if(GraphLink *link = m_graph->link(index)) {
            selectedLinks.push_back(link);
        }
    }
    m_linksRender->setSelectedLinks(selectedLinks);
    m_linksRender->composeLinks();
}

Frame *GraphView::rubberBand() {
    return m_rubberBand;
}

Widget &GraphView::view() const {
    return *m_view;
}

void GraphView::draw() {
    Canvas *uiCanvas = canvas();
    if(uiCanvas) {
        uiCanvas->setClipRegion(clipRegion());
    }

    Widget::draw();

    if(uiCanvas) {
        uiCanvas->disableClip();
    }
}

void GraphView::showMenu() {
    if(!m_createMenu) {
        return;
    }
    Vector4 mouse(Input::mousePosition());
    m_creationPosition = graphPositionAtMouse();
    Vector2 localPosition = mapFromGlobal(mouse.x, mouse.y);
    m_createMenu->show(localPosition);
}

bool GraphView::isCreationLink() const {
    return m_linksRender && m_linksRender->creationLink();
}

void GraphView::cancelLinkCreation() {
    if(m_linksRender) {
        m_linksRender->setCreationLink(nullptr);
    }
}

UndoStack *GraphView::undoRedo() const {
    return m_undoStack;
}

int GraphView::gridCell() const {
    return m_graphController ? m_graphController->gridCell() : 1;
}

Object::ObjectList GraphView::selected() const {
    return m_graphController->selected();
}

bool GraphView::isCopyActionAvailable() const {
    return !m_graphController->selected().empty();
}

bool GraphView::isPasteActionAvailable() const {
    return !m_graphController->copyData().empty();
}

void GraphView::onCutAction() {
    onCopyAction();
    std::list<int32_t> nodes;
    for(Object *object : m_graphController->selected()) {
        GraphNode *node = dynamic_cast<GraphNode *>(object);
        if(node && node->isRemovable()) {
            nodes.push_back(m_graph->node(node));
        }
    }
    if(!nodes.empty() && undoRedo()) {
        undoRedo()->push(new DeleteNodes(nodes, m_graphController->commandContext(),
                                         Engine::translate("Cut Nodes")));
    }
}

void GraphView::onCopyAction() {
    m_graphController->copySelected();
    copied();
}

void GraphView::onPasteAction() {
    if(!undoRedo() || !isPasteActionAvailable()) {
        return;
    }
    Vector2 localPosition = graphPositionAtMouse();
    undoRedo()->push(new PasteNodes(m_graphController->copyData(), localPosition.x,
                                    localPosition.y, m_graphController->commandContext()));
}

void GraphView::onDeleteAction() {
    if(!undoRedo()) {
        return;
    }
    std::list<int32_t> nodes;
    std::list<int32_t> links;
    for(Object *object : m_graphController->selected()) {
        if(GraphNode *node = dynamic_cast<GraphNode *>(object)) {
            if(node->isRemovable()) {
                nodes.push_back(m_graph->node(node));
            }
        } else if(GraphLink *link = dynamic_cast<GraphLink *>(object)) {
            links.push_back(m_graph->link(link));
        }
    }
    if(!nodes.empty()) {
        undoRedo()->push(new DeleteNodes(nodes, m_graphController->commandContext()));
    }
    if(!links.empty()) {
        undoRedo()->push(new DeleteLinks(links, m_graphController->commandContext()));
    }
}

void GraphView::onObjectsChanged(const Object::ObjectList &objects,
                                          const TString &property, const Variant &value) {
    if(objects.empty() || !undoRedo()) {
        return;
    }
    TString name(Engine::translate("Change %1").arg(objects.front()->name()));
    undoRedo()->push(new ChangeNodeProperty(objects, property, value,
                                             m_graphController->commandContext(), name));
}

void GraphView::createLink(NodeWidget *node, int port) {
    if(!node || !m_linksRender) {
        return;
    }
    Widget *widget = node->node()->portWidget(port);
    m_linksRender->setCreationLink(widget ? widget : node);
}

void GraphView::buildLink(NodeWidget *node, int port) {
    Widget *creation = m_linksRender ? m_linksRender->creationLink() : nullptr;
    if(!node || !creation || !undoRedo()) {
        return;
    }

    PortWidget *portWidget = dynamic_cast<PortWidget *>(creation);
    if(portWidget) {
        NodePort *from = portWidget->port();
        GraphNode *source = from->m_node;
        GraphNode *target = node->node();
        if(source != target) {
            if(from->m_out) {
                undoRedo()->push(new CreateLink(m_graph->node(source),
                                                source->portPosition(from),
                                                m_graph->node(target), port,
                                                m_graphController->commandContext()));
            } else {
                undoRedo()->push(new CreateLink(m_graph->node(target), port,
                                                m_graph->node(source),
                                                source->portPosition(from),
                                                m_graphController->commandContext()));
            }
        }
    } else {
        NodeWidget *sourceWidget = dynamic_cast<NodeWidget *>(creation);
        if(sourceWidget && sourceWidget->node() != node->node()) {
            undoRedo()->push(new CreateLink(m_graph->node(sourceWidget->node()), -1,
                                            m_graph->node(node->node()), -1,
                                            m_graphController->commandContext()));
        }
    }
    cancelLinkCreation();
}

void GraphView::deleteLink(NodeWidget *node, int port) {
    if(!node || !undoRedo()) {
        return;
    }
    GraphNode *graphNode = node->node();
    NodePort *graphPort = graphNode->port(port);
    std::list<PortWidget *> portWidgets;
    std::list<int32_t> indices;
    if(port == -1) {
        for(GraphLink *link : m_graph->findLinks(graphNode)) {
            int32_t index = m_graph->link(link);
            if(index > -1) {
                indices.push_back(index);
            }
        }
    } else if(graphPort) {
        if(PortWidget *widget = dynamic_cast<PortWidget *>(graphPort->m_widget)) {
            portWidgets.push_back(widget);
        }
        for(GraphLink *link : m_graph->findLinks(graphPort)) {
            if(link->oport == graphPort && link->iport) {
                if(PortWidget *widget = dynamic_cast<PortWidget *>(link->iport->m_widget)) {
                    portWidgets.push_back(widget);
                }
            }
            int32_t index = m_graph->link(link);
            if(index > -1) {
                indices.push_back(index);
            }
        }
    }
    if(!indices.empty()) {
        undoRedo()->push(new DeleteLinks(indices, m_graphController->commandContext()));
        for(PortWidget *widget : portWidgets) {
            widget->portUpdate();
        }
    }
}

void GraphView::selectionChanged() {
    emitSignal(_SIGNAL(selectionChanged()));
}

void GraphView::copied() {
    emitSignal(_SIGNAL(copied()));
}

void GraphView::onGraphUpdated() {
    if(!m_graph || !m_view || !m_linksRender) {
        return;
    }
    m_linksRender->setGraph(m_graph);
    Object::ObjectList children = m_view->getChildren();
    for(auto it = children.begin(); it != children.end();) {
        Widget *widget = dynamic_cast<Widget *>(*it);
        if(!widget || widget == m_linksRender || widget == m_rubberBand) {
            it = children.erase(it);
        } else {
            ++it;
        }
    }

    for(GraphNode *node : m_graph->nodes()) {
        if(!node) {
            continue;
        }
        Widget *widget = node->widget();
        if(widget) {
            if(widget->parentWidget() != m_view) {
                widget->setParent(m_view);
                Object::connect(widget, _SIGNAL(portPressed(int)), m_proxy,
                                _SLOT(onPortPressed(int)));
                Object::connect(widget, _SIGNAL(portReleased(int)), m_proxy,
                                _SLOT(onPortReleased(int)));
            }
            widget->setPosition(Vector3(0.0f, 0.0f, 1.0f));
            widget->setPosition(Vector3(node->position(), 0.0f));
            children.remove(widget);
        }
    }
    setPortLabelsVisible(m_portLabelsVisible);
    for(Object *child : children) {
        delete child;
    }
    composeLinks();
}

void GraphView::onGraphLoaded() {
    m_graphController->setGraph(m_graphController->graph());
}

void GraphView::onComponentSelected(Action *action) {
    auto actionIt = m_nodeActions.find(action);
    if(actionIt == m_nodeActions.end() || !undoRedo()) {
        return;
    }
    const Vector2 &localPosition = m_creationPosition;
    const TString &type = actionIt->second;
    Widget *creation = m_linksRender->creationLink();
    if(PortWidget *portWidget = dynamic_cast<PortWidget *>(creation)) {
        NodePort *port = portWidget->port();
        GraphNode *node = port->m_node;
        undoRedo()->push(new CreateNode(type.toStdString(), localPosition.x,
                                        localPosition.y, m_graphController->commandContext(),
                                        m_graph->node(node), node->portPosition(port),
                                        port->m_out));
        cancelLinkCreation();
    } else if(NodeWidget *nodeWidget = dynamic_cast<NodeWidget *>(creation)) {
        undoRedo()->push(new CreateNode(type.toStdString(), localPosition.x,
                                        localPosition.y, m_graphController->commandContext(),
                                        m_graph->node(nodeWidget->node()), -1, true));
        cancelLinkCreation();
    } else {
        undoRedo()->push(new CreateNode(type.toStdString(), localPosition.x,
                                        localPosition.y, m_graphController->commandContext()));
    }
    m_createMenu->hide();
}

Vector2 GraphView::graphPositionAtMouse() const {
    Vector4 mouse(Input::mousePosition());
    Vector2 contentPosition(mouse.x, mouse.y);
    if(Canvas *uiCanvas = m_view->canvas()) {
        contentPosition = uiCanvas->mapToContent(contentPosition);
    }

    Vector3 localPosition(m_view->worldTransform().inverse() *
                          Vector3(contentPosition, 0.0f));
    return Vector2(localPosition.x - m_view->size().x * 0.5f,
                   localPosition.y - m_view->size().y * 0.5f);
}

void GraphView::update(const Vector2 &position) {
    Widget::update(position);
    if(!m_editor || !m_editor->isActive()) {
        return;
    }
    Canvas *uiCanvas = canvas();
    if(m_graph && m_graphController && (!uiCanvas || !uiCanvas->isPopupInputCaptured()) &&
       ((isHovered(position) && Widget::focusWidget() == this) ||
        m_graphController->isInputCaptured())) {
        m_graphController->update();
    }
    if(m_updateLinks) {
        m_updateLinks = false;
        composeLinks();
    }
}

void GraphView::boundChanged(const Vector2 &size) {
    Widget::boundChanged(size);
    m_updateLinks = true;
}

bool GraphView::onMouseDown(int x, int y) {
    A_UNUSED(x);
    A_UNUSED(y);
    Widget::setFocusWidget(this);
    return true;
}

void GraphView::onContextMenuRequested(const Vector2 &position) {
    A_UNUSED(position);
    Widget::setFocusWidget(this);
    acceptContextMenuEvent();
}

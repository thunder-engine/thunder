#ifndef LEGACYGRAPHVIEW_H
#define LEGACYGRAPHVIEW_H

#include <action.h>
#include <widget.h>
#include <editor/undostack.h>
#include <graph/abstractnodegraph.h>

#include <map>

class Frame;
class LinksRender;
class Menu;
class NodeWidget;
class GraphController;
class GraphViewProxy;
class AssetEditor;

class NODEGRAPH_EXPORT GraphView : public Widget {
    A_OBJECT(GraphView, Widget, Editor)
    A_METHODS(
        A_SIGNAL(GraphView::selectionChanged),
        A_SIGNAL(GraphView::copied),
        A_SLOT(GraphView::onGraphUpdated),
        A_SLOT(GraphView::onGraphLoaded),
        A_SLOT(GraphView::onComponentSelected)
    )
    A_NOENUMS()

public:
    GraphView();
    ~GraphView() override;

    void initialize();
    void setUndoStack(UndoStack *undoStack);
    void setGraph(AbstractNodeGraph *graph);
    void setPortLabelsVisible(bool visible);
    AbstractNodeGraph *graph() const;
    void setEditor(AssetEditor *editor) { m_editor = editor; }
    AssetEditor *editor() const { return m_editor; }
    void draw() override;

    void notifySelectionChanged();
    void composeLinks();
    Frame *rubberBand();
    Widget &view() const;
    void showMenu();
    bool isCreationLink() const;
    void cancelLinkCreation();
    UndoStack *undoRedo() const;
    int gridCell() const;

    Object::ObjectList selected() const;
    bool isCopyActionAvailable() const;
    bool isPasteActionAvailable() const;
    void onCutAction();
    void onCopyAction();
    void onPasteAction();
    void onDeleteAction();
    void onObjectsChanged(const Object::ObjectList &objects, const TString &property,
                          const Variant &value);

    void createLink(NodeWidget *node, int port);
    void buildLink(NodeWidget *node, int port);
    void deleteLink(NodeWidget *node, int port);

    void selectionChanged();
    void copied();

protected:
    void update(const Vector2 &position) override;
    void boundChanged(const Vector2 &size) override;
    bool onMouseDown(int x, int y) override;
    void onContextMenuRequested(const Vector2 &position) override;

private:
    friend class GraphViewProxy;

    void onGraphUpdated();
    void onGraphLoaded();
    void onComponentSelected(Action *action);
    void createNodeMenu();
    void addNodeMenu(const TString &type);
    Vector2 graphPositionAtMouse() const;

private:
    GraphController *m_graphController;
    AbstractNodeGraph *m_graph;
    UndoStack *m_undoStack;
    GraphViewProxy *m_proxy;
    Widget *m_view;
    Menu *m_createMenu;
    LinksRender *m_linksRender;
    Frame *m_rubberBand;
    Vector2 m_creationPosition;
    std::map<Action *, TString> m_nodeActions;
    std::map<TString, Menu *> m_createSubmenus;
    bool m_portLabelsVisible;
    bool m_initialized;
    bool m_updateLinks;
    AssetEditor *m_editor;
};

#endif // GRAPHVIEW_H

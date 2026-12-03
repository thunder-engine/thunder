#ifndef LEGACYGRAPHVIEW_H
#define LEGACYGRAPHVIEW_H

#include <viewport/legacyviewport.h>
#include <editor/legacyasseteditor.h>

#include <graph/abstractnodegraph.h>

class QMenu;

class AbstractNodeGraph;
class Canvas;
class LegacyGraphController;
class LegacyGraphViewProxy;
class NodeWidget;
class LinksRender;
class Frame;
class Scene;
class Widget;

class NODEGRAPH_EXPORT LegacyGraphView : public LegacyViewport {
    Q_OBJECT

public:
    explicit LegacyGraphView(QWidget *editor = nullptr);

    void setEditor(LegacyAssetEditor *editor);
    void setWorld(World *scene) override;

    AbstractNodeGraph *graph() const;
    void setGraph(AbstractNodeGraph *graph);

    Widget &view() const;

    Frame *rubberBand();

    void createLink(NodeWidget *node, int port);
    void buildLink(NodeWidget *node, int port);
    void deleteLink(NodeWidget *node, int port);

    bool isCreationLink() const;
    void cancelLinkCreation();

    void composeLinks();

    void reselect();

    void showMenu();
    void notifySelectionChanged() { emit selectionChanged(); }

    void onCutAction();
    void onCopyAction();
    void onPasteAction();

    bool isCopyActionAvailable() const;
    bool isPasteActionAvailable() const;

    UndoStack *undoRedo() const;
    int gridCell() { return LegacyViewport::gridCell(); }

    Object::ObjectList selected() const;

signals:
    void selectionChanged();

    void copied();

public slots:
    void onObjectsChanged(const Object::ObjectList &objects, const TString &property, const Variant &value);

    void onGraphUpdated();

    void onGraphLoaded();

private slots:
    void onComponentSelected();

    void onDraw() override;

private:
    void resizeEvent(QResizeEvent *event) override;

protected:
    Scene *m_scene;

    Widget *m_view;

    Canvas *m_canvas;

    QMenu *m_createMenu;

    LegacyGraphViewProxy *m_proxy;

    LinksRender *m_linksRender;

    Frame *m_rubberBand;

    LegacyAssetEditor *m_editor;

    bool m_updateLinks;

};

#endif // LEGACYGRAPHVIEW_H

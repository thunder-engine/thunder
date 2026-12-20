#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <window.h>
#include <components/menubar.h>
#include <filedroptarget.h>
#include <aprocess.h>

#include <utility>
#include <vector>

class Scene;
class Canvas;
class ImportQueue;
class ToolWindowManager;
class SceneComposer;
class HierarchyBrowser;
class PropertyBrowser;
class EditorSettingsBrowser;
class Widget;
class AssetEditor;
class WelcomeScreen;
class Console;
class Preview;

class ContentBrowser;

class MainWindow : public Window {
    A_OBJECT(MainWindow, Window, Editor)

    A_METHODS(
        A_SLOT(MainWindow::onOpenProject),
        A_SLOT(MainWindow::onImportFinished),
        A_SLOT(MainWindow::onToolWindowVisibilityChanged),
        A_SLOT(MainWindow::onCurrentToolWindowChanged),
        A_SLOT(MainWindow::onContentBrowserOpen),
        A_SLOT(MainWindow::onProjectSettingsChanged),
        A_SLOT(MainWindow::onCreateProject),
        A_SLOT(MainWindow::onImportProject),
        A_SLOT(MainWindow::onBuildFinished),
        A_SLOT(MainWindow::onBuildStandardOutput),
        A_SLOT(MainWindow::onBuildStandardError)
    )

public:
    MainWindow();
    ~MainWindow() override;

    bool create();

    void onOpenProject(const TString &path);

    void onImportFinished();

private:
    void initUI();
    void initProjectUI();
    void createMenus();
    void onWindowMenuAction(Widget *toolWindow);
    void onToolWindowVisibilityChanged(Widget *toolWindow);
    void onCurrentToolWindowChanged(Widget *toolWindow);
    void onContentBrowserOpen(const TString &path);
    void showAssetEditor(AssetEditor *editor);
    void saveSession();
    void restoreSession();
    void onProjectSettingsChanged(const TString &property, Variant value);
    void onCreateProject();
    void onImportProject();
    void build(const TString &platform);
    void onBuildFinished(int exitCode);
    void onBuildStandardOutput();
    void onBuildStandardError();

    void beforeRender() override;
    bool closeRequested() override;

    bool initCanvas();

private:
    Scene *m_scene;
    Canvas *m_canvas;
    ToolWindowManager *m_toolWindowManager;
    SceneComposer *m_sceneComposer;
    Preview *m_preview;
    MenuBar *m_menuBarWidget;
    MenuBar::MenuModel *m_fileMenu;
    MenuBar::MenuModel *m_buildMenu;
    MenuBar::MenuModel *m_editMenu;
    std::vector<std::pair<MenuBar::MenuModel *, size_t>> m_projectMenuActions;
    size_t m_undoActionIndex;
    size_t m_redoActionIndex;
    MenuBar::MenuModel *m_windowMenu;
    std::vector<std::pair<Widget *, size_t>> m_windowMenuItems;
    HierarchyBrowser *m_hierarchyBrowser;
    PropertyBrowser *m_propertyBrowser;
    PropertyBrowser *m_projectSettingsBrowser;
    EditorSettingsBrowser *m_editorSettingsBrowser;
    ContentBrowser *m_contentBrowser;
    Console *m_console;
    AssetEditor *m_currentAssetEditor;
    WelcomeScreen *m_welcomeScreen;
    FileDropTarget m_fileDropTarget;

    int32_t m_normalWindowX;
    int32_t m_normalWindowY;
    int32_t m_normalWindowWidth;
    int32_t m_normalWindowHeight;

    ImportQueue *m_queue;
    Process m_builder;

};

#endif // MAINWINDOW_H

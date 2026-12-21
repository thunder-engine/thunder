#include "mainwindow.h"
#include "viewport/viewport.h"
#include "screens/preview/preview.h"
#include "scenecomposer/scenecomposer.h"
#include "scenecomposer/tools/spline/splinepanel.h"

#include <components/menubar.h>
#include <engine.h>
#include <pipelinecontext.h>
#include <pipelinetask.h>
#include <world.h>
#include <log.h>
#include <timer.h>
#include <action.h>

#include <canvas.h>
#include <frame.h>
#include <splitter.h>

#include <editor.h>
#include <editor/asseteditor.h>
#include <editor/projectsettings.h>
#include <editor/pluginmanager.h>
#include <editor/assetmanager.h>
#include <editor/editorsettings.h>
#include <editor/nativecodebuilder.h>
#include <editor/settings.h>

#include <editor/editorplatform.h>
#include <systems/rendersystem.h>

#include <file.h>
#include <filedialog.h>
#include <url.h>
#include <aprocess.h>
#include <clipboard.h>
#include <systeminfo.h>

#include <adapters/handlers/embeddedfilehandler.h>
#include <adapters/handlers/defaultfilehandler.h>

#include "config.h"

#include "managers/assetimporter/importqueue.h"
#include "managers/toolwindowmanager/toolwindowmanagerarea.h"
#include "managers/toolwindowmanager/toolwindowmanager.h"
#include "screens/objecthierarchy/hierarchybrowser.h"
#include "screens/propertybrowser/propertybrowser.h"
#include "screens/editorsettings/editorsettingsbrowser.h"
#include "screens/contentbrowser/contentbrowser.h"
#include "screens/console/console.h"
#include "screens/welcomescreen/welcomescreen.h"

#include <algorithm>
#include <cctype>

namespace {
    const char *kWindowGeometry = "main.geometry";

    const float kStatusBarHeight = 24.0f;
    const float kMenuBarHeight = 28.0f;

    TString systemInformation() {
        TString result("Build Version: ");
        result += SDK_VERSION;
        result += "\nBuild Revision: ";
        result += REVISION;
        result += "\nBuild CPU Architecture: ";
        result += SystemInfo::buildCpuArchitecture();
        result += "\nOS Name: ";
        result += SystemInfo::operatingSystemName();
        result += "\nOS CPU Architecture: ";
        result += SystemInfo::cpuArchitecture();
        result += "\nKernel version: ";
        result += SystemInfo::kernelVersion();
        return result;
    }
}

MainWindow::MainWindow() :
        m_scene(nullptr),
        m_canvas(nullptr),
        m_toolWindowManager(nullptr),
        m_sceneComposer(nullptr),
        m_preview(nullptr),
        m_menuBarWidget(nullptr),
        m_fileMenu(nullptr),
        m_buildMenu(nullptr),
        m_editMenu(nullptr),
        m_undoActionIndex(0),
        m_redoActionIndex(0),
        m_windowMenu(nullptr),
        m_hierarchyBrowser(nullptr),
        m_propertyBrowser(nullptr),
        m_projectSettingsBrowser(nullptr),
        m_editorSettingsBrowser(nullptr),
        m_contentBrowser(nullptr),
        m_console(nullptr),
        m_currentAssetEditor(nullptr),
        m_welcomeScreen(nullptr),
        m_normalWindowX(0),
        m_normalWindowY(0),
        m_normalWindowWidth(1280),
        m_normalWindowHeight(800),
        m_queue(nullptr) {

    m_world = dynamic_cast<World *>(Engine::objectCreate("World", "MainWorld"));
    m_scene = dynamic_cast<Scene *>(Engine::objectCreate("Scene", "MainScene", m_world));

    connect(&m_builder, _SIGNAL(finished(int)), this, _SLOT(onBuildFinished(int)));
    connect(&m_builder, _SIGNAL(readyReadStandardOutput()), this, _SLOT(onBuildStandardOutput()));
    connect(&m_builder, _SIGNAL(readyReadStandardError()), this, _SLOT(onBuildStandardError()));
}

MainWindow::~MainWindow() {
    if(m_toolWindowManager) {
        m_toolWindowManager->saveState();
    }

    if(handle()) {
        const bool maximized = isMaximized();
        const bool windowed = isWindowed();
        if(!maximized && windowed) {
            int32_t x;
            int32_t y;
            getPosition(x, y);
            m_normalWindowX = x;
            m_normalWindowY = y;
            m_normalWindowWidth = width();
            m_normalWindowHeight = height();
        }

        Settings::WindowGeometry geometry;
        geometry.x = m_normalWindowX;
        geometry.y = m_normalWindowY;
        geometry.width = m_normalWindowWidth;
        geometry.height = m_normalWindowHeight;
        geometry.maximized = maximized;
        geometry.fullScreen = !windowed;
        Settings::setQtWindowGeometry(kWindowGeometry, geometry);
    }

    setFileDropTarget(nullptr);
    if(m_menuBarWidget) {
        m_menuBarWidget->detachFromWindow();
    }
    setMenuBar(nullptr);
}

bool MainWindow::closeRequested() {
    for(AssetEditor *editor : Editor::documents()) {
        if(editor && !editor->checkSave()) {
            return false;
        }
    }
    if(m_sceneComposer && !m_sceneComposer->checkSave()) {
        return false;
    }
    saveSession();
    return true;
}

bool MainWindow::create() {
    if(!Engine::init()) {
        return false;
    }

    ToolWindowManagerArea::registerClassFactory(&Engine::instance());
    ToolWindowManager::registerClassFactory(&Engine::instance());
    ImportQueue::registerClassFactory(&Engine::instance());
    Viewport::registerClassFactory(&Engine::instance());
    Preview::registerClassFactory(&Engine::instance());
    SceneComposer::registerClassFactory(&Engine::instance());
    HierarchyBrowser::registerClassFactory(&Engine::instance());
    PropertyBrowser::registerClassFactory(&Engine::instance());
    EditorSettingsBrowser::registerClassFactory(&Engine::instance());
    ContentBrowser::registerClassFactory(&Engine::instance());
    Console::registerClassFactory(&Engine::instance());
    WelcomeScreen::registerClassFactory(&Engine::instance());
    SplinePanel::registerClassFactory(&Engine::instance());

    TString title(STUDIO_NAME);
    title += " ";
    title += SDK_VERSION;
    title += " rev ";
    title += TString(REVISION).left(7);

    Settings::WindowGeometry geometry;
    const bool hasSavedGeometry = Settings::qtWindowGeometry(kWindowGeometry, geometry);
    if(hasSavedGeometry) {
        m_normalWindowX = geometry.x;
        m_normalWindowY = geometry.y;
        m_normalWindowWidth = geometry.width;
        m_normalWindowHeight = geometry.height;
    }

    int32_t width = m_normalWindowWidth;
    int32_t height = m_normalWindowHeight;
    if(width <= 0) {
        width = 1280;
    }
    if(height <= 0) {
        height = 800;
    }
    uint32_t flags = Window::VSync | Window::Resizable;
    const bool maximized = hasSavedGeometry && geometry.maximized;
    const bool windowed = !hasSavedGeometry || !geometry.fullScreen;
    if(windowed) {
        flags |= Window::Windowed;
    }
    if(maximized && windowed) {
        flags |= Window::Maximized;
    }
    if(!Window::create(width, height, title.data(), flags)) {
        return false;
    }
    if(hasSavedGeometry && windowed && !maximized) {
        setPosition(m_normalWindowX, m_normalWindowY);
    }

    initUI();
    Editor::plugins()->initSystems();

    return true;
}

void MainWindow::onOpenProject(const TString &path) {
    if(path.isEmpty()) {
        return;
    }
    if(!File::exists(path)) {
        aError() << "Unable to open project file:" << path;
        return;
    }

    Editor::project()->init(path);

    EmbeddedFileHandler *handler = dynamic_cast<EmbeddedFileHandler *>(File::handler());
    DefaultFileHandler *fallback = dynamic_cast<DefaultFileHandler *>(handler->fallback());
    if(fallback) {
        fallback->mount(Editor::project()->importPath().data());
    }

    // Strict after project initialization
    Editor::assets()->init();
    // Read settings early for converters
    Editor::settings()->registerValue(TString("ToolWindowState"), Variant(VariantMap()));
    Editor::settings()->loadSettings();
    
    // Инициализируем систему документов после открытия проекта
    // (редакторы будут созданы с учётом кастомных функций проекта)
    Editor::initDocumentSystem(false);
    
    initProjectUI();

    // Rescan project directory
    Editor::assets()->rescan();

    if(!Editor::plugins()->rescanProject(Editor::project()->pluginsPath())) {
        Editor::project()->currentBuilder(Editor::project()->currentPlatformName())->makeOutdated();
    }

    for(const std::pair<MenuBar::MenuModel *, size_t> &action : m_projectMenuActions) {
        action.first->setActionEnabled(action.second, true);
    }
    if(m_buildMenu) {
        m_buildMenu->clear();
        for(const TString &platform : Editor::project()->platforms()) {
            TString name(platform);
            if(!name.isEmpty()) {
                name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
            }
            m_buildMenu->addAction(TString("Build for %1").arg(name), [this, platform]() {
                build(platform);
            });
        }
    }

    m_welcomeScreen->addRecentProject(path);
    m_welcomeScreen->hide();
}

void MainWindow::onCreateProject() {
    FileDialog dialog;
    dialog.setDirectory(Editor::project()->myProjectsPath());
    dialog.setWindowTitle("Create New Project");
    dialog.setMode(FileDialog::SaveFile);
    dialog.addFilter("Project Files", { TString("*") + gProjectExt });
    if(!dialog.exec()) {
        return;
    }

    TString path = dialog.getSelectedFile();
    if(path.isEmpty()) {
        return;
    }
    if(Url(path).suffix().isEmpty()) {
        path += gProjectExt;
    }

    File file(path);
    if(!file.open(File::Write)) {
        aError() << "Unable to create project file:" << path;
        return;
    }
    file.close();
    onOpenProject(path);
}

void MainWindow::onImportProject() {
    FileDialog dialog;
    dialog.setDirectory(Editor::project()->myProjectsPath());
    dialog.setWindowTitle("Import Existing Project");
    dialog.setMode(FileDialog::OpenFile);
    dialog.addFilter("Project Files", { TString("*") + gProjectExt });
    if(dialog.exec()) {
        onOpenProject(dialog.getSelectedFile());
    }
}

bool MainWindow::initCanvas() {
    if(m_canvas) {
        return true;
    }

    m_canvas = Engine::objectCreate<Canvas>("Canvas", m_scene);
    m_canvas->skipRenderResult(true);
    m_canvas->setStyleSheet(Engine::loadResource<StyleSheet>(".editor/style.css"));

    RenderSystem *render = Engine::renderSystem();
    if(!render->init()) {
        aError() << "Unable to initialize the render system.";
        return false;
    }

    PipelineTask *task = dynamic_cast<PipelineTask *>(Engine::objectCreate("GuiLayer"));
    task->setInput(0, m_canvas->texture());

    m_context = Engine::objectCreate<PipelineContext>("PipelineContext");
    m_context->insertRenderTask(task);

    return true;
}

void MainWindow::onImportFinished() {
    disconnect(m_queue, nullptr, this, nullptr);

    Editor::plugins()->syncWhiteList();

    TString version(SDK_VERSION);
    if(Editor::project()->projectSdk() != version) {
        Editor::project()->setProjectSdk(version);
        Editor::project()->saveSettings();
    }
}

void MainWindow::saveSession() {
    if(!Editor::project()) {
        return;
    }

    const TString projectId = Editor::project()->projectId();
    if(projectId.isEmpty()) {
        return;
    }

    VariantList editors;
    for(AssetEditor *editor : Editor::documents()) {
        if(!editor) {
            continue;
        }

        VariantList documents;
        for(AssetConverterSettings *document : editor->openedDocuments()) {
            if(document) {
                documents.push_back(VariantList({document->source()}));
            }
        }

        if(!documents.empty()) {
            editors.push_back(VariantList({documents, editor->saveState()}));
        }
    }

    Settings::setProjectValue(projectId.data(), Variant(editors));
}

void MainWindow::showAssetEditor(AssetEditor *editor) {
    if(!editor || !m_toolWindowManager) {
        return;
    }
    if(!m_toolWindowManager->areaFor(editor)) {
        Widget *primaryEditor = m_toolWindowManager->primaryToolWindow();
        ToolWindowManagerArea *primaryArea = m_toolWindowManager->areaFor(primaryEditor);
        const std::vector<Widget *> toolWindows = m_toolWindowManager->toolWindows();
        const bool isManaged = std::find(toolWindows.begin(), toolWindows.end(), editor) !=
                               toolWindows.end();
        if(primaryArea) {
            if(isManaged) {
                m_toolWindowManager->moveToolWindow(
                        editor, ToolWindowManager::ReferenceAddTo, primaryArea);
            } else {
                m_toolWindowManager->addToolWindow(
                        editor, ToolWindowManager::ReferenceAddTo, primaryArea);
            }
        } else if(isManaged) {
            m_toolWindowManager->moveToolWindow(editor, ToolWindowManager::LastUsedArea);
        } else {
            m_toolWindowManager->addToolWindow(editor, ToolWindowManager::LastUsedArea);
        }
    }
    m_toolWindowManager->activateToolWindow(editor);
}

void MainWindow::restoreSession() {
    if(!Editor::project()) {
        return;
    }

    const TString projectId = Editor::project()->projectId();
    if(projectId.isEmpty()) {
        return;
    }

    bool restored = false;
    const Variant savedEditors = Settings::projectValue(projectId.data());
    if(savedEditors.type() == MetaType::VARIANTLIST) {
        for(const Variant &entry : savedEditors.toList()) {
            const VariantList params = entry.toList();
            if(params.size() != 2) {
                continue;
            }

            AssetEditor *editor = nullptr;
            for(const Variant &document : params.front().toList()) {
                const VariantList documentParams = document.toList();
                if(documentParams.empty()) {
                    continue;
                }
                AssetEditor *opened = Editor::openAssetFile(documentParams.front().toString());
                if(opened) {
                    editor = opened;
                }
            }
            if(editor) {
                showAssetEditor(editor);
                editor->restoreState(params.back().toMap());
                restored = true;
            }
        }
    }

    if(!restored && (!m_sceneComposer || m_sceneComposer->openedDocuments().empty())) {
        const TString firstMap = Editor::assets()->uuidToPath(Editor::project()->firstMap());
        AssetEditor *editor = firstMap.isEmpty() ? nullptr : Editor::openAssetFile(firstMap);
        if(editor) {
            showAssetEditor(editor);
        } else if(m_sceneComposer) {
            m_sceneComposer->onNewAsset();
        }
    }
}

void MainWindow::initUI() {
    if(!initCanvas()) {
        return;
    }

    m_menuBarWidget = Widget::createWidget<MenuBar>("MenuBar", m_canvas);
    if(m_menuBarWidget) {
        if(!m_menuBarWidget->attachToCanvas(m_canvas, this)) {
            aError() << "Unable to attach the UiKit menu bar to the main canvas.";
        }
        createMenus();
    }

    // Welcome screen
    m_welcomeScreen = Widget::createWidget<WelcomeScreen>("WelcomeScreen", m_canvas);
    if(!m_welcomeScreen) {
        aError() << "Unable to create the Welcome screen.";
        return;
    }
    m_welcomeScreen->setAnchors(Vector2(0.5f), Vector2(0.5f));
    m_welcomeScreen->setPivot(Vector2(0.5f));
    m_welcomeScreen->setSize(Vector2(600.0f, 560.0f));
    m_welcomeScreen->showWelcomeScreen();
    connect(m_welcomeScreen, _SIGNAL(createProjectRequested()), this, _SLOT(onCreateProject()));
    connect(m_welcomeScreen, _SIGNAL(importProjectRequested()), this, _SLOT(onImportProject()));
    connect(m_welcomeScreen, _SIGNAL(openProjectRequested(TString)), this, _SLOT(onOpenProject(TString)));
}

void MainWindow::initProjectUI() {
    if(m_toolWindowManager) {
        return;
    }

    // Status bar
    Frame *statusBar = Widget::createWidget<Frame>("StatusBar", m_canvas);
    statusBar->setAnchors(Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f));
    statusBar->setPivot(Vector2(0.0f, 0.0f));
    statusBar->setSize(Vector2(0.0f, kStatusBarHeight));
    statusBar->setBackgroundColor(Vector4(0.12f, 0.12f, 0.12f, 1.0f));

    m_queue = Widget::createWidget<ImportQueue>("ImportQueue", statusBar);
    m_queue->setAnchors(Vector2(0.0f), Vector2(1.0f));
    m_queue->setMargin(Vector4(4.0f));
    m_queue->setProgressColor(Vector4(0.25f, 0.65f, 0.95f, 1.0f));
    m_queue->setEnabled(false);
    m_queue->setVisible(false);
    connect(m_queue, _SIGNAL(importFinished()), this, _SLOT(onImportFinished()));

    // Tool Window Manager
    m_toolWindowManager = Widget::createWidget<ToolWindowManager>("ToolWindowManager", m_canvas);
    m_toolWindowManager->setAnchors(Vector2(0.0f), Vector2(1.0f));
    m_toolWindowManager->setMargin(Vector4(m_menuBarWidget && !m_menuBarWidget->isUsingNativeMenuBar() ? kMenuBarHeight : 0.0f, 0.0f, kStatusBarHeight, 0.0f));

    for(auto it : Editor::gadgets()) {
        m_toolWindowManager->addToolWindow(it, ToolWindowManager::NoArea);
    }
    connect(m_toolWindowManager, _SIGNAL(currentToolWindowChanged(Widget *)), this, _SLOT(onCurrentToolWindowChanged(Widget *)));

    // Scene composer
    SceneComposer *composer = Widget::createWidget<SceneComposer>("Viewport", m_toolWindowManager);
    if(composer) {
        m_sceneComposer = composer;
        Editor::addEditor(composer);
        if(Engine::world()->scenes().empty()) {
            composer->onNewAsset();
        }

        m_toolWindowManager->addToolWindow(composer, ToolWindowManager::EmptySpaceArea);
        m_toolWindowManager->setPrimaryToolWindow(composer);
    }

    m_preview = Widget::createWidget<Preview>("Preview", m_toolWindowManager);
    if(m_preview) {
        m_toolWindowManager->addToolWindow(m_preview, ToolWindowManager::NoArea);
    }

    // Hierarchy
    m_hierarchyBrowser = Widget::createWidget<HierarchyBrowser>("Hierarchy", m_toolWindowManager);
    if(m_hierarchyBrowser && composer) {
        m_toolWindowManager->addToolWindow(m_hierarchyBrowser, ToolWindowManager::ReferenceRightOf, m_toolWindowManager->areaFor(composer));
    }

    // Properties
    m_propertyBrowser = Widget::createWidget<PropertyBrowser>("Properties", m_toolWindowManager);
    if(m_propertyBrowser && m_hierarchyBrowser && m_toolWindowManager->areaFor(m_hierarchyBrowser)) {
        m_toolWindowManager->addToolWindow(m_propertyBrowser, ToolWindowManager::ReferenceBottomOf,
                                           m_toolWindowManager->areaFor(m_hierarchyBrowser));
    }

    // Project Settings
    m_projectSettingsBrowser = Widget::createWidget<PropertyBrowser>("Project Settings", m_toolWindowManager);
    if(m_projectSettingsBrowser) {
        m_projectSettingsBrowser->setIcon(Engine::loadResource<Sprite>(".editor/properties.png/Gear"));
        m_projectSettingsBrowser->setObject(Editor::project());
        m_toolWindowManager->addToolWindow(m_projectSettingsBrowser, ToolWindowManager::NoArea);
        connect(m_projectSettingsBrowser, _SIGNAL(objectsChanged(TString,Variant)),
                this, _SLOT(onProjectSettingsChanged(TString,Variant)));
    }

    // Editor Settings
    m_editorSettingsBrowser = Widget::createWidget<EditorSettingsBrowser>("Editor Settings", m_toolWindowManager);
    if(m_editorSettingsBrowser) {
        m_editorSettingsBrowser->init(Editor::settings());
        m_toolWindowManager->addToolWindow(m_editorSettingsBrowser, ToolWindowManager::NoArea);
    }

    if(composer) {
        onCurrentToolWindowChanged(composer);
    }

    // Content Browser
    m_contentBrowser = Widget::createWidget<ContentBrowser>("Content Browser", m_toolWindowManager);
    if(m_contentBrowser) {
        m_toolWindowManager->addToolWindow(m_contentBrowser, ToolWindowManager::ReferenceBottomOf, m_toolWindowManager->areaFor(composer));
        connect(m_contentBrowser, _SIGNAL(openEditor(TString)), this, _SLOT(onContentBrowserOpen(TString)));
        ContentBrowser *contentBrowser = m_contentBrowser;
        m_fileDropTarget.setDropHandler([contentBrowser](const StringList &files) {
            contentBrowser->importDroppedFiles(files);
        });
        setFileDropTarget(&m_fileDropTarget);
    }

    m_console = Widget::createWidget<Console>("Console", m_toolWindowManager);
    if(m_console) {
        ToolWindowManagerArea *contentArea = m_toolWindowManager->areaFor(m_contentBrowser);
        if(contentArea) {
            m_toolWindowManager->addToolWindow(m_console, ToolWindowManager::ReferenceAddTo, contentArea);
            m_toolWindowManager->activateToolWindow(m_contentBrowser);
        } else {
            m_toolWindowManager->addToolWindow(m_console, ToolWindowManager::NoArea);
        }
    }

    connect(m_contentBrowser, _SIGNAL(assetsSelected(Object *)), m_propertyBrowser, _SLOT(onObjectSelected(Object *)));
    Editor::addGadget(m_propertyBrowser);
    Editor::addGadget(m_hierarchyBrowser);

    if(!m_toolWindowManager->restoreState()) {
        aWarning() << "Unable to restore the saved tool window layout";
    }
    if(m_preview && m_toolWindowManager->areaFor(m_preview)) {
        m_preview->onActivate();
    }

    ToolWindowManagerArea *gadgetArea = m_toolWindowManager->areaFor(m_hierarchyBrowser);
    if(gadgetArea) {
        Widget *branch = gadgetArea;
        Splitter *horizontalSplitter = nullptr;
        Widget *rightBranch = nullptr;
        for(Widget *parent = gadgetArea->parentWidget(); parent;
            branch = parent, parent = parent->parentWidget()) {
            Splitter *splitter = dynamic_cast<Splitter *>(parent);
            if(splitter && splitter->orentation() == Widget::Horizontal) {
                horizontalSplitter = splitter;
                rightBranch = branch;
            }
        }

        if(horizontalSplitter && horizontalSplitter->count() == 2 &&
           horizontalSplitter->widget(1) == rightBranch) {
            float splitterWidth = horizontalSplitter->size().x;
            if(splitterWidth <= 0.0f) {
                splitterWidth = m_toolWindowManager->size().x;
            }
            const float availableWidth = splitterWidth - horizontalSplitter->handleWidth();
            const float minimumWidth = rightBranch->minimumSize().x;
            if(availableWidth > minimumWidth) {
                horizontalSplitter->setInitialShare((availableWidth - minimumWidth) /
                                                    availableWidth);
            }
        }
    }

    if(m_windowMenu) {
        connect(m_toolWindowManager, _SIGNAL(toolWindowVisibilityChanged(Widget*)),
                this, _SLOT(onToolWindowVisibilityChanged(Widget*)));
        m_windowMenuItems.clear();
        for(Widget *toolWindow : m_toolWindowManager->toolWindows()) {
            if(!toolWindow) {
                continue;
            }
            const bool visible = m_toolWindowManager->areaFor(toolWindow) != nullptr;
            const size_t index = m_windowMenu->addCheckableAction(
                        toolWindow->name(), [this, toolWindow]() {
                onWindowMenuAction(toolWindow);
            }, visible);
            m_windowMenuItems.emplace_back(toolWindow, index);
        }
    }

    restoreSession();
}

void MainWindow::createMenus() {
    if(!m_menuBarWidget) {
        return;
    }
    const auto addProjectAction = [this](MenuBar::MenuModel *menu, size_t index) {
        menu->setActionEnabled(index, false);
        m_projectMenuActions.emplace_back(menu, index);
    };
    auto activeEditor = [this]() -> AssetEditor * {
        AssetEditor *editor = Editor::currentEditor();
        return editor ? editor : m_sceneComposer;
    };

    m_fileMenu = m_menuBarWidget->addMenu("File");
    if(!m_fileMenu) {
        aError() << "Unable to create the File menu.";
        return;
    }
    size_t index = m_fileMenu->addAction("New Scene", [this]() {
        if(m_sceneComposer) {
            m_sceneComposer->onNewAsset();
        }
    }, 'N', Action::Control);
    addProjectAction(m_fileMenu, index);
    index = m_fileMenu->addAction("Open Scene", [this]() {
        if(m_sceneComposer) {
            m_sceneComposer->onOpenAsset();
        }
    }, 'O', Action::Control);
    addProjectAction(m_fileMenu, index);
    index = m_fileMenu->addAction("Save", [activeEditor]() {
        if(AssetEditor *editor = activeEditor()) {
            editor->onSave();
        }
    }, 'S', Action::Control);
    addProjectAction(m_fileMenu, index);
    index = m_fileMenu->addAction("Save As", [activeEditor]() {
        if(AssetEditor *editor = activeEditor()) {
            editor->onSaveAs();
        }
    }, 'S', Action::Control | Action::Shift);
    addProjectAction(m_fileMenu, index);
    m_fileMenu->addSeparator();
    m_buildMenu = m_fileMenu->addMenu("Build");
    if(m_buildMenu) {
        index = m_buildMenu->addAction("Open a project to build");
        m_buildMenu->setActionEnabled(index, false);
    }

    m_editMenu = m_menuBarWidget->addMenu("Edit");
    if(!m_editMenu) {
        aError() << "Unable to create the Edit menu.";
        return;
    }
    m_undoActionIndex = m_editMenu->addAction("Undo", [activeEditor]() {
        if(AssetEditor *editor = activeEditor()) {
            editor->onUndoAction();
        }
    }, 'Z', Action::Control);
    addProjectAction(m_editMenu, m_undoActionIndex);
    m_redoActionIndex = m_editMenu->addAction("Redo", [activeEditor]() {
        if(AssetEditor *editor = activeEditor()) {
            editor->onRedoAction();
        }
    }, 'Y', Action::Control);
    addProjectAction(m_editMenu, m_redoActionIndex);
    m_editMenu->addSeparator();
    index = m_editMenu->addAction("Cut", [activeEditor]() {
        if(AssetEditor *editor = activeEditor()) {
            editor->onCutAction();
        }
    }, 'X', Action::Control);
    addProjectAction(m_editMenu, index);
    index = m_editMenu->addAction("Copy", [activeEditor]() {
        if(AssetEditor *editor = activeEditor()) {
            editor->onCopyAction();
        }
    }, 'C', Action::Control);
    addProjectAction(m_editMenu, index);
    index = m_editMenu->addAction("Paste", [activeEditor]() {
        if(AssetEditor *editor = activeEditor()) {
            editor->onPasteAction();
        }
    }, 'V', Action::Control);
    addProjectAction(m_editMenu, index);
    index = m_editMenu->addAction("Delete", [activeEditor]() {
        if(AssetEditor *editor = activeEditor()) {
            editor->onSelectionDeleted();
        }
    }, 261);
    addProjectAction(m_editMenu, index);

    m_windowMenu = m_menuBarWidget->addMenu("Window");
    if(!m_windowMenu) {
        aError() << "Unable to create the Window menu.";
        return;
    }

    MenuBar::MenuModel *helpMenu = m_menuBarWidget->addMenu("Help");
    if(!helpMenu) {
        aError() << "Unable to create the Help menu.";
        return;
    }
    helpMenu->addAction("Copy System Information", []() {
        if(!Clipboard::setText(systemInformation())) {
            aWarning() << "Unable to copy system information to the clipboard.";
        }
    });
    helpMenu->addSeparator();
    const auto openHelpUrl = [](const TString &url) {
        if(!Process::openUrl(url)) {
            aWarning() << "Unable to open help URL:" << url;
        }
    };
    helpMenu->addAction("Documentation", [openHelpUrl]() {
        openHelpUrl("https://docs.thunderengine.org/en");
    });
    helpMenu->addAction("API Reference", [openHelpUrl]() {
        openHelpUrl("https://docs.thunderengine.org/en/reference/index.html");
    });
    helpMenu->addSeparator();
    helpMenu->addAction("Thunder Answers", [openHelpUrl]() {
        openHelpUrl("https://github.com/thunder-engine/thunder/discussions");
    });
    helpMenu->addAction("Report Issue...", [openHelpUrl]() {
        openHelpUrl("https://github.com/thunder-engine/thunder/issues/new/choose");
    });
}

void MainWindow::onWindowMenuAction(Widget *toolWindow) {
    if(!m_toolWindowManager || !toolWindow) {
        return;
    }
    if(m_toolWindowManager->areaFor(toolWindow)) {
        m_toolWindowManager->hideToolWindow(toolWindow);
    } else {
        m_toolWindowManager->moveToolWindow(toolWindow, ToolWindowManager::LastUsedArea);
    }
}

void MainWindow::onToolWindowVisibilityChanged(Widget *toolWindow) {
    if(!m_toolWindowManager) {
        return;
    }
    const bool visible = m_toolWindowManager->areaFor(toolWindow) != nullptr;
    if(m_windowMenu) {
        for(const auto &item : m_windowMenuItems) {
            if(item.first == toolWindow) {
                m_windowMenu->setActionChecked(item.second, visible);
                break;
            }
        }
    }
    if(!visible && toolWindow == m_currentAssetEditor) {
        m_currentAssetEditor = nullptr;
        if(Editor::currentEditor() == toolWindow) {
            Editor::setCurrentEditor(static_cast<AssetEditor *>(nullptr));
        }
        if(m_hierarchyBrowser) {
            m_hierarchyBrowser->setCurrentEditor(nullptr);
        }
        if(m_propertyBrowser) {
            m_propertyBrowser->setCurrentEditor(nullptr);
        }
    }
}

void MainWindow::onCurrentToolWindowChanged(Widget *toolWindow) {
    if(Preview *preview = dynamic_cast<Preview *>(toolWindow)) {
        preview->onActivate();
    }

    if(AssetEditor *editor = dynamic_cast<AssetEditor *>(toolWindow)) {
        m_currentAssetEditor = editor;
        Editor::setCurrentEditor(editor);
        editor->onActivated();
        if(m_hierarchyBrowser) {
            m_hierarchyBrowser->setCurrentEditor(editor);
        }
        if(m_propertyBrowser) {
            m_propertyBrowser->setCurrentEditor(editor);
        }
    }
}

void MainWindow::onContentBrowserOpen(const TString &path) {
    AssetEditor *target = Editor::openAssetFile(path);
    showAssetEditor(target);
}

void MainWindow::onProjectSettingsChanged(const TString &property, Variant value) {
    ProjectSettings *settings = Editor::project();
    if(!settings) {
        aError() << "Unable to update project settings without an active project.";
        return;
    }

    const int separator = property.indexOf("::");
    const TString name = separator >= 0 ?
                property.mid(separator + 2, property.length() - separator - 2) : property;
    settings->setProperty(name.data(), value);
}

void MainWindow::build(const TString &platform) {
    const auto showConsole = [this]() {
        if(m_console && m_toolWindowManager) {
            if(!m_toolWindowManager->areaFor(m_console)) {
                m_toolWindowManager->moveToolWindow(m_console, ToolWindowManager::LastUsedArea);
            }
            m_toolWindowManager->activateToolWindow(m_console);
        }
    };

    if(m_builder.isRunning()) {
        aWarning() << "A project build is already running.";
        showConsole();
        return;
    }

    FileDialog dialog;
    dialog.setDirectory(Editor::project()->targetPath());
    dialog.setWindowTitle("Select Target Directory");
    dialog.setMode(FileDialog::OpenDirectory);
    if(!dialog.exec()) {
        return;
    }

    const TString target = dialog.getSelectedFile();
    if(target.isEmpty()) {
        return;
    }

    const TString projectPath = Editor::project()->projectPath();
    StringList arguments = {"-s", projectPath, "-t", target, "-p", platform};

    showConsole();
    if(!m_builder.start("Builder", arguments)) {
        aError() << "Unable to start the Builder process.";
    }
}

void MainWindow::onBuildFinished(int exitCode) {
    if(exitCode == 0) {
        aInfo() << "Build Succeeded.";
    } else {
        aError() << "Build Failed. Please check log output for more details.";
    }
}

void MainWindow::onBuildStandardOutput() {
    const TString output = m_builder.readAllStandardOutput();
    if(!output.isEmpty()) {
        aInfo() << output;
    }
}

void MainWindow::onBuildStandardError() {
    const TString output = m_builder.readAllStandardError();
    if(!output.isEmpty()) {
        aError() << output;
    }
}

void MainWindow::beforeRender() {
    if(m_console) {
        m_console->flush();
    }

    if(m_editMenu) {
        AssetEditor *editor = Editor::currentEditor();
        UndoStack *stack = editor ? editor->undoRedo() : nullptr;
        m_editMenu->setActionText(m_undoActionIndex,
                                  stack ? TString("Undo %1").arg(stack->undoText().data()) : TString("Undo"));
        m_editMenu->setActionText(m_redoActionIndex,
                                  stack ? TString("Redo %1").arg(stack->redoText().data()) : TString("Redo"));
    }

    if(!Engine::isGameMode() || (m_preview && m_preview->isPaused())) {
        Timer::update();
    }

    if(m_queue) {
        m_queue->pollImport();
    }
}

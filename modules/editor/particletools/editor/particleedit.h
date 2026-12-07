#ifndef PARTICLEEDIT_H
#define PARTICLEEDIT_H

#include <editor/asseteditor.h>
#include <viewport/viewport.h>
#include <graph/graphview.h>

class EffectBuilder;
class EffectRender;
class Button;
class Splitter;

class ParticleEdit : public AssetEditor {
    A_OBJECT(ParticleEdit, AssetEditor, Editor)
    A_METHODS(
        A_SLOT(ParticleEdit::onAddModule),
        A_SLOT(ParticleEdit::onModuleMenuClicked),
        A_SLOT(ParticleEdit::onUpdateTemplate),
        A_SLOT(ParticleEdit::onModuleChanged),
        A_SLOT(ParticleEdit::onDeleteModule)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    ParticleEdit();
    ~ParticleEdit() override;

    Widget *propertiesWidget() override;
    Object::ObjectList selected() const override;
    StringList suffixes() const override;
    TString assetType() const override;

    void onAddModule(Action *action);
    void onModuleMenuClicked();
    void onUpdateTemplate();
    void onModuleChanged();
    void onDeleteModule();

    void onCutAction() override;
    void onCopyAction() override;
    void onPasteAction() override;
    bool isCopyActionAvailable() const;
    bool isPasteActionAvailable() const;

protected:
    void onActivated() override;
    void onObjectsChanged(const TString &property, const Variant &value) override;
    void loadAsset(AssetConverterSettings *settings) override;
    void saveAsset(const TString &path = TString()) override;

    std::list<Widget *> propertiesActionWidgets(Object *object) override;

private:
    void createModuleMenu();
    void refreshVariableMenu();
    void renameVariable(const TString &name);
    void deleteVariable(const TString &name);

private:
    std::map<Action *, TString> m_variableActions;
    std::map<Action *, TString> m_moduleActions;

    EffectBuilder *m_builder;
    CameraController *m_previewController;
    GraphView *m_graphView;
    Viewport *m_preview;
    World *m_previewWorld;
    Actor *m_light;
    EffectRender *m_render;
    Button *m_moduleButton;
    Menu *m_moduleButtonMenu;
    Splitter *m_splitter;
};

#endif // PARTICLEEDIT_H

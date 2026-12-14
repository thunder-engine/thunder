#ifndef PIPELINEEDIT_H
#define PIPELINEEDIT_H

#include <editor/asseteditor.h>
#include <viewport/viewport.h>
#include <graph/graphview.h>

class PipelineConverter;
class PipelineTaskGraph;
class Splitter;

class PipelineEdit : public AssetEditor {
    A_OBJECT(PipelineEdit, AssetEditor, Editor)
    
    A_NOPROPERTIES()
    A_METHODS(
        A_SLOT(PipelineEdit::onGraphUpdated)
    )
    A_NOENUMS()

public:
    PipelineEdit();
    ~PipelineEdit();

    void onGraphUpdated();

private slots:
    void onCutAction() override;
    void onCopyAction() override;
    void onPasteAction() override;

    void onActivated() override;

    void onObjectsChanged(const TString &property, const Variant &value) override;

private:
    void loadAsset(AssetConverterSettings *settings) override;
    void saveAsset(const TString &path) override;

    StringList suffixes() const override;
    TString assetType() const override;

    Object::ObjectList selected() const override;

private:
    PipelineTaskGraph *m_graph;
    PipelineConverter *m_builder;

    World *m_previewWorld;
    CameraController *m_controller;

    Splitter *m_splitter;
    Viewport *m_preview;
    GraphView *m_graphView;

};

#endif // PIPELINEEDIT_H

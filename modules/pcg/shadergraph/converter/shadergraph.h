#ifndef SHADERGRAPH_H
#define SHADERGRAPH_H

#include <resources/material.h>

#include <graph/graphnode.h>
#include <graph/abstractnodegraph.h>

#include "rootnode.h"

class RenderTarget;
class CommandBuffer;

class ShaderGraph : public AbstractNodeGraph {
    enum Stage {
        Fragment,
        Vertex
    };

public:
    ShaderGraph();
    ~ShaderGraph() override;

    VariantMap data(bool editor = false, ShaderRootNode *root = nullptr);
    VariantMap dataForRhi(int32_t rhi, bool editor = false, ShaderRootNode *root = nullptr);
    
    // Возвращает только функциональное тело шейдера (GLSL код) без оберток
    VariantMap shaderBody();

    bool buildGraph(GraphNode *node = nullptr);

    int addTexture(const TString &path, Vector4 &sub, int32_t flags = 0);

    void addUniform(const TString &name, uint8_t type, const Variant &value);

    void addVertexFunction(const TString &name, TString &code);
    void addFragmentFunction(const TString &name, TString &code);

    StringList nodeList() const override;

    void onNodesLoaded() override;

    void setPreviewVisible(GraphNode *node, bool visible);
    Texture *preview(GraphNode *node);

    void updatePreviews(CommandBuffer &buffer);

    void onNodeUpdated();

private:
    GraphNode *fallbackRoot() override;

    GraphNode *defaultNode() const override;

    void markDirty(GraphNode *node);

    TString buildFrom(GraphNode *node, Stage stage);

    GraphNode *nodeCreate(const TString &type, int &index) override;

    void nodeDelete(GraphNode *node) override;

    Variant compile(int32_t rhi, const TString &source, const TString &define, int stage) const;

    void cleanup();

    void setPragma(const TString &key, const TString &value);
    TString getPragma(const TString &key) const;

    void scanForCustomFunctions();
    bool scanForCustomFunctionsNoQt();
    void scanForCustomFunctionsQt();

public:
    // Пересканировать кастомные функции (вызывается при открытии проекта)
    void rescanCustomFunctions();

private:
    struct MaterialInput {
        MaterialInput(TString name, Variant value, bool vertex = false) :
                m_name(name),
                m_value(value),
                m_vertex(vertex) {

        }

        TString m_name;

        Variant m_value;

        bool m_vertex;
    };

    struct UniformData {
        TString name;

        uint32_t type;

        size_t count;

        Variant value;
    };

    struct PreviewData {
        Material *material = nullptr;

        MaterialInstance *instance = nullptr;

        Texture *texture = nullptr;

        RenderTarget *target = nullptr;

        bool isDirty = true;

        bool isVisible = true;
    };

private:
    static StringList m_nodeTypes;

    std::list<UniformData> m_uniforms;

    std::list<std::pair<TString, int32_t>> m_textures;

    std::map<TString, TString> m_vertexFunctions;
    std::map<TString, TString> m_fragmentFunctions;

    static std::map<TString, TString> m_exposedFunctions;

    std::map<TString, TString> m_pragmas;

    std::map<GraphNode *, PreviewData> m_previews;

    std::list<MaterialInput> m_inputs;

    ShaderRootNode m_previewSettings;

    ShaderRootNode *m_rootNode;

};

#endif // SHADERGRAPH_H

#ifndef SHADERGRAPH_H
#define SHADERGRAPH_H

#include <graph/abstractnodegraph.h>
#include <editor/undostack.h>

class EffectRootNode;

class EffectGraph : public AbstractNodeGraph {
    A_OBJECT(EffectGraph, AbstractNodeGraph, Editor)

    A_METHODS(
        A_SIGNAL(EffectGraph::moduleChanged),
        A_SIGNAL(EffectGraph::effectUpdated)
    )

public:
    EffectGraph();

    VariantMap data() const;

    StringList nodeList() const override;

    GraphNode *defaultNode() const override;

    TString modulePath(const TString &name);

    StringList modules() const;

    void onNodesLoaded() override;

    void moduleChanged();
    void effectUpdated();

private:
    void scanForFunctions();
    bool scanForFunctionsNoQt();
    void scanForFunctionsQt();

    GraphNode *nodeCreate(const TString &type, int &index) override;

private:
    static StringList m_nodeTypes;

    static std::map<TString, TString> m_exposedModules;

    EffectRootNode *m_rootNode;

};

#endif // SHADERGRAPH_H

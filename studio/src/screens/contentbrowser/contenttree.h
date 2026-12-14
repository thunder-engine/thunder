/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#ifndef CONTENTTREE_H
#define CONTENTTREE_H

#include <editor/assetconverter.h>
#include <abstractitemmodel.h>
#include <sortfilterproxymodel.h>

#include <set>
#include <unordered_map>
#include <vector>

class ContentTree : public AbstractItemModel {
public:
    ContentTree();
    ~ContentTree() override;

    int rowCount(const ModelIndex &parent = ModelIndex()) const override;
    int columnCount(const ModelIndex &parent = ModelIndex()) const override;
    ModelIndex index(int row, int column, const ModelIndex &parent = ModelIndex()) const override;
    ModelIndex parent(const ModelIndex &index) const override;
    Variant data(const ModelIndex &index, int role = DisplayRole) const override;
    bool setData(const ModelIndex &index, const Variant &value, int role = EditRole) override;
    int flags(const ModelIndex &index) const override;

    void refresh();

    TString path(const ModelIndex &index) const;
    TString contentPath() const;
    ModelIndex indexForPath(const TString &path) const;
    bool isDirectory(const ModelIndex &index) const;
    bool isSubItem(const ModelIndex &index) const;
    bool hasSubItems(const ModelIndex &index) const;
    TString typeName(const ModelIndex &index) const;
    AssetConverterSettings *settings(const ModelIndex &index) const;

private:
    struct Node {
        uint32_t id = 0;
        TString path;
        TString name;
        TString type;
        Node *parent = nullptr;
        AssetConverterSettings *settings = nullptr;
        std::vector<Node *> children;
        bool directory = false;
    };

    Node *nodeForIndex(const ModelIndex &index) const;
    Node *findNode(const TString &path) const;
    void scanDirectory(Node *parent);
    uint32_t registerNode(Node *node, const TString &identity);
    void clearNodes();
    void deleteNode(Node *node);
    ModelIndex indexForNode(const Node *node) const;

private:
    Node *m_contentRoot;
    std::unordered_map<uint32_t, Node *> m_nodes;
};

class ContentTreeProxyModel : public SortFilterProxyModel {
public:
    void setRootPath(const TString &path);
    void setFlatResults(bool enabled);
    void setDirectoriesOnly(bool enabled);
    void setAllAssets(bool enabled);
    void setReferenceType(const TString &type);
    void toggleContentType(const TString &type);
    bool hasContentType(const TString &type) const;
    bool isExpanded(const ModelIndex &sourceIndex) const;
    void setExpanded(const ModelIndex &sourceIndex, bool expanded);
    void refresh();

    ModelIndex mapToSource(const ModelIndex &proxyIndex) const;
    ModelIndex mapFromSource(const ModelIndex &sourceIndex) const;
    int rowCount(const ModelIndex &parent = ModelIndex()) const override;
    int columnCount(const ModelIndex &parent = ModelIndex()) const override;
    ModelIndex index(int row, int column, const ModelIndex &parent = ModelIndex()) const override;
    ModelIndex parent(const ModelIndex &index) const override;
    Variant data(const ModelIndex &index, int role = DisplayRole) const override;
    bool setData(const ModelIndex &index, const Variant &value, int role = EditRole) override;
    int flags(const ModelIndex &index) const override;

protected:
    bool filterAcceptsRow(int sourceRow, const ModelIndex &sourceParent) const override;

private:
    bool matchesType(const ContentTree *tree, const ModelIndex &index) const;
    bool matchesName(const ContentTree *tree, const ModelIndex &index) const;
    bool matchesRow(const ContentTree *tree, const ModelIndex &index) const;
    void appendMatches(const ContentTree *tree, const ModelIndex &parent);

private:
    TString m_rootPath;
    TString m_referenceType;
    std::set<TString> m_contentTypes;
    std::set<TString> m_expandedItems;
    std::vector<ModelIndex> m_results;
    bool m_flatResults = false;
    bool m_directoriesOnly = false;
    bool m_allAssets = false;
};

#endif // CONTENTTREE_H

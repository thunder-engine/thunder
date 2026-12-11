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
#include "contenttree.h"

#include <editor.h>
#include <editor/assetmanager.h>
#include <editor/projectsettings.h>
#include <file.h>
#include <url.h>
#include <amath.h>

#include <sprite.h>

#include "config.h"

#include <algorithm>

ContentTree::ContentTree() :
        m_contentRoot(nullptr) {
    refresh();
}

ContentTree::~ContentTree() {
    clearNodes();
}

int ContentTree::rowCount(const ModelIndex &parentIndex) const {
    if(!parentIndex.isValid()) {
        return m_contentRoot ? 1 : 0;
    }
    Node *node = nodeForIndex(parentIndex);
    return node ? static_cast<int>(node->children.size()) : 0;
}

int ContentTree::columnCount(const ModelIndex &parentIndex) const {
    A_UNUSED(parentIndex);
    return 1;
}

ModelIndex ContentTree::index(int row, int column, const ModelIndex &parentIndex) const {
    if(row < 0 || column != 0) {
        return ModelIndex();
    }
    if(!parentIndex.isValid()) {
        if(row != 0 || !m_contentRoot) {
            return ModelIndex();
        }
        return createIndex(row, column, m_contentRoot->id, parentIndex);
    }
    Node *parentNode = nodeForIndex(parentIndex);
    if(!parentNode || row >= static_cast<int>(parentNode->children.size())) {
        return ModelIndex();
    }
    return createIndex(row, column, parentNode->children[row]->id, parentIndex);
}

ModelIndex ContentTree::parent(const ModelIndex &modelIndex) const {
    return modelIndex.isValid() && modelIndex.model() == this ? modelIndex.parent() : ModelIndex();
}

Variant ContentTree::data(const ModelIndex &modelIndex, int role) const {
    Node *node = nodeForIndex(modelIndex);
    if(!node) {
        return Variant();
    }
    if(role == DisplayRole || role == EditRole) {
        return Variant(node->name);
    }
    if(role == ToolTipRole && !node->type.isEmpty()) {
        return Variant(node->type);
    }
    if(role == UserRole) {
        return Variant(node->path);
    }
    if(role == DecorationRole) {
        Sprite *icon = node->directory ? Engine::loadResource<Sprite>(".editor/documents.png/Folder") :
                           (node->settings ? node->settings->icon(node->settings->destination()) : AssetConverterSettings::documentIcon(TString()));
        return Variant::fromValue(icon);
    }
    return Variant();
}

bool ContentTree::setData(const ModelIndex &modelIndex, const Variant &value, int role) {
    if(role != EditRole || !modelIndex.isValid() || modelIndex.model() != this || !Editor::assets()) {
        return false;
    }

    Node *node = nodeForIndex(modelIndex);
    TString name = value.toString().trimmed();
    if(!node || isSubItem(modelIndex) || name.isEmpty() || name == "." || name == ".." ||
       name.contains("/") || name.contains("\\")) {
        return false;
    }

    Url sourceUrl(node->path);
    TString target = sourceUrl.absoluteDir() + "/" + name;
    if(!node->directory && !sourceUrl.suffix().isEmpty()) {
        target += TString(".") + sourceUrl.suffix();
    }
    if(target == node->path) {
        return true;
    }
    if(File::exists(target)) {
        return false;
    }

    Editor::assets()->renameResource(node->path, target);
    return File::exists(target);
}

int ContentTree::flags(const ModelIndex &modelIndex) const {
    if(!modelIndex.isValid() || modelIndex.model() != this || !nodeForIndex(modelIndex)) {
        return NoItemFlags;
    }
    return isSubItem(modelIndex) ? ItemIsSelectable : ItemIsSelectable | ItemIsEditable;
}

void ContentTree::refresh() {
    clearNodes();
    m_contentRoot = nullptr;
    const TString path = contentPath();
    if(!path.isEmpty() && File::isDir(path)) {
        m_contentRoot = new Node;
        m_contentRoot->path = path;
        m_contentRoot->name = "Content";
        m_contentRoot->directory = true;
        registerNode(m_contentRoot, path);
        scanDirectory(m_contentRoot);
    }
}

TString ContentTree::path(const ModelIndex &modelIndex) const {
    Node *node = nodeForIndex(modelIndex);
    return node ? node->path : contentPath();
}

TString ContentTree::contentPath() const {
    ProjectSettings *project = Editor::project();
    return project ? project->contentPath() : TString();
}

ModelIndex ContentTree::indexForPath(const TString &path) const {
    return indexForNode(findNode(path));
}

bool ContentTree::isDirectory(const ModelIndex &modelIndex) const {
    Node *node = nodeForIndex(modelIndex);
    return node && node->directory;
}

bool ContentTree::isSubItem(const ModelIndex &modelIndex) const {
    Node *node = nodeForIndex(modelIndex);
    return node && node->parent && !node->parent->directory;
}

bool ContentTree::hasSubItems(const ModelIndex &modelIndex) const {
    Node *node = nodeForIndex(modelIndex);
    return node && !node->directory && !node->children.empty();
}

TString ContentTree::typeName(const ModelIndex &modelIndex) const {
    Node *node = nodeForIndex(modelIndex);
    return node ? node->type : TString();
}

AssetConverterSettings *ContentTree::settings(const ModelIndex &modelIndex) const {
    Node *node = nodeForIndex(modelIndex);
    return node ? node->settings : nullptr;
}

ContentTree::Node *ContentTree::nodeForIndex(const ModelIndex &modelIndex) const {
    if(!modelIndex.isValid() || modelIndex.model() != this) {
        return nullptr;
    }

    auto it = m_nodes.find(modelIndex.internalId());
    return it == m_nodes.end() ? nullptr : it->second;
}

ContentTree::Node *ContentTree::findNode(const TString &path) const {
    if(path == contentPath()) {
        return m_contentRoot;
    }
    auto find = [&path](const auto &self, Node *node) -> Node * {
        if(!node) {
            return nullptr;
        }
        if(node->path == path) {
            return node;
        }
        for(Node *child : node->children) {
            if(Node *result = self(self, child)) {
                return result;
            }
        }
        return nullptr;
    };
    return find(find, m_contentRoot);
}

uint32_t ContentTree::registerNode(Node *node, const TString &identity) {
    uint32_t id = static_cast<uint32_t>(Mathf::hashString(identity));
    while(id == 0 || m_nodes.find(id) != m_nodes.end()) {
        ++id;
    }
    node->id = id;
    m_nodes[id] = node;
    return id;
}

void ContentTree::scanDirectory(Node *parentNode) {
    StringList entries = File::list(parentNode->path, false);
    for(const TString &entry : entries) {
        Url url(entry);
        if(url.suffix() == gMetaExt) {
            continue;
        }

        Node *node = new Node;
        node->path = entry;
        node->name = url.baseName();
        node->parent = parentNode;
        node->directory = File::isDir(entry);
        node->settings = Editor::assets() ? Editor::assets()->fetchSettings(node->path) : nullptr;

        if(!node->directory && node->settings && Editor::assets()) {
            node->type = Editor::assets()->assetTypeName(entry);
            for(const TString &key : node->settings->subKeys()) {
                const ResourceSystem::ResourceInfo info = node->settings->subItem(key);
                if(info.uuid.isEmpty()) {
                    continue;
                }
                Node *subItem = new Node;
                subItem->path = node->path + "/" + key;
                subItem->name = key;
                subItem->type = info.type;
                subItem->parent = node;
                subItem->settings = node->settings;
                node->children.push_back(subItem);
                registerNode(subItem, info.uuid);
            }
        }
        parentNode->children.push_back(node);
        registerNode(node, node->settings ? node->settings->destination() : node->path);

        if(node->directory) {
            scanDirectory(node);
        }
    }
    std::sort(parentNode->children.begin(), parentNode->children.end(),
              [](const Node *left, const Node *right) {
        if(left->directory != right->directory) {
            return left->directory;
        }
        return left->name.toLower() < right->name.toLower();
    });
}

void ContentTree::clearNodes() {
    if(m_contentRoot) {
        deleteNode(m_contentRoot);
    }
    m_contentRoot = nullptr;
    m_nodes.clear();
}

void ContentTree::deleteNode(Node *node) {
    for(Node *child : node->children) {
        deleteNode(child);
    }
    m_nodes.erase(node->id);
    delete node;
}

ModelIndex ContentTree::indexForNode(const Node *node) const {
    if(!node) {
        return ModelIndex();
    }
    if(node == m_contentRoot) {
        return createIndex(0, 0, node->id, ModelIndex());
    }
    ModelIndex parentIndex = indexForNode(node->parent);
    if(!node->parent) {
        return ModelIndex();
    }
    auto it = std::find(node->parent->children.begin(), node->parent->children.end(), node);
    if(it == node->parent->children.end()) {
        return ModelIndex();
    }
    return createIndex(static_cast<int>(std::distance(node->parent->children.begin(), it)),
                       0, node->id, parentIndex);
}

void ContentTreeProxyModel::setRootPath(const TString &path) {
    m_rootPath = path;
}

void ContentTreeProxyModel::setFlatResults(bool enabled) {
    m_flatResults = enabled;
}

void ContentTreeProxyModel::setDirectoriesOnly(bool enabled) {
    m_directoriesOnly = enabled;
}

void ContentTreeProxyModel::setAllAssets(bool enabled) {
    m_allAssets = enabled;
}

void ContentTreeProxyModel::setReferenceType(const TString &type) {
    m_referenceType = type;
}

void ContentTreeProxyModel::toggleContentType(const TString &type) {
    auto it = m_contentTypes.find(type);
    if(it == m_contentTypes.end()) {
        m_contentTypes.insert(type);
    } else {
        m_contentTypes.erase(it);
    }
}

bool ContentTreeProxyModel::hasContentType(const TString &type) const {
    return m_contentTypes.find(type) != m_contentTypes.end();
}

bool ContentTreeProxyModel::isExpanded(const ModelIndex &sourceIndex) const {
    const ContentTree *tree = static_cast<const ContentTree *>(sourceModel());
    return tree && sourceIndex.isValid() && sourceIndex.model() == tree &&
           m_expandedItems.find(tree->path(sourceIndex)) != m_expandedItems.end();
}

void ContentTreeProxyModel::setExpanded(const ModelIndex &sourceIndex, bool expanded) {
    const ContentTree *tree = static_cast<const ContentTree *>(sourceModel());
    if(!tree || !sourceIndex.isValid() || sourceIndex.model() != tree) {
        return;
    }
    const TString path = tree->path(sourceIndex);
    if(expanded) {
        m_expandedItems.insert(path);
    } else {
        m_expandedItems.erase(path);
    }
}

void ContentTreeProxyModel::refresh() {
    m_results.clear();
    const ContentTree *tree = static_cast<const ContentTree *>(sourceModel());
    if(!m_flatResults || !tree) {
        return;
    }

    const bool query = m_allAssets || !m_referenceType.isEmpty() || !m_contentTypes.empty() ||
                       !filterFixedString().isEmpty();
    if(query) {
        appendMatches(tree, tree->indexForPath(tree->contentPath()));
    } else {
        ModelIndex root = tree->indexForPath(m_rootPath);
        for(int row = 0; row < tree->rowCount(root); ++row) {
            ModelIndex index = tree->index(row, 0, root);
            m_results.push_back(index);
            if(!tree->isDirectory(index) && isExpanded(index)) {
                for(int child = 0; child < tree->rowCount(index); ++child) {
                    m_results.push_back(tree->index(child, 0, index));
                }
            }
        }
    }
    if(query) {
        std::stable_sort(m_results.begin(), m_results.end(), [tree](const ModelIndex &left,
                                                                   const ModelIndex &right) {
            const TString leftName = tree->data(left, DisplayRole).toString().toLower();
            const TString rightName = tree->data(right, DisplayRole).toString().toLower();
            if(leftName != rightName) {
                return leftName < rightName;
            }
            return tree->path(left) < tree->path(right);
        });
    }
}

ModelIndex ContentTreeProxyModel::mapToSource(const ModelIndex &proxyIndex) const {
    if(!m_flatResults) {
        return SortFilterProxyModel::mapToSource(proxyIndex);
    }
    if(!proxyIndex.isValid() || proxyIndex.model() != this ||
       proxyIndex.row() >= static_cast<int>(m_results.size())) {
        return ModelIndex();
    }
    return m_results[proxyIndex.row()];
}

ModelIndex ContentTreeProxyModel::mapFromSource(const ModelIndex &sourceIndex) const {
    if(!m_flatResults) {
        return SortFilterProxyModel::mapFromSource(sourceIndex);
    }
    if(!sourceIndex.isValid() || sourceIndex.model() != sourceModel()) {
        return ModelIndex();
    }
    auto it = std::find(m_results.begin(), m_results.end(), sourceIndex);
    if(it == m_results.end()) {
        return ModelIndex();
    }
    return createIndex(static_cast<int>(std::distance(m_results.begin(), it)),
                       sourceIndex.column(), 0);
}

int ContentTreeProxyModel::rowCount(const ModelIndex &parentIndex) const {
    if(m_flatResults) {
        return parentIndex.isValid() ? 0 : static_cast<int>(m_results.size());
    }
    return SortFilterProxyModel::rowCount(parentIndex);
}

int ContentTreeProxyModel::columnCount(const ModelIndex &parentIndex) const {
    return SortFilterProxyModel::columnCount(parentIndex);
}

ModelIndex ContentTreeProxyModel::index(int row, int column, const ModelIndex &parentIndex) const {
    if(m_flatResults) {
        if(parentIndex.isValid() || column != 0 || row < 0 ||
           row >= static_cast<int>(m_results.size())) {
            return ModelIndex();
        }
        return createIndex(row, column, 0);
    }
    return SortFilterProxyModel::index(row, column, parentIndex);
}

ModelIndex ContentTreeProxyModel::parent(const ModelIndex &modelIndex) const {
    return m_flatResults ? ModelIndex() : SortFilterProxyModel::parent(modelIndex);
}

Variant ContentTreeProxyModel::data(const ModelIndex &modelIndex, int role) const {
    ModelIndex source = mapToSource(modelIndex);
    return source.isValid() ? sourceModel()->data(source, role) : Variant();
}

bool ContentTreeProxyModel::setData(const ModelIndex &modelIndex, const Variant &value, int role) {
    ModelIndex source = mapToSource(modelIndex);
    return source.isValid() && sourceModel()->setData(source, value, role);
}

int ContentTreeProxyModel::flags(const ModelIndex &modelIndex) const {
    ModelIndex source = mapToSource(modelIndex);
    return source.isValid() ? sourceModel()->flags(source) : NoItemFlags;
}

bool ContentTreeProxyModel::filterAcceptsRow(int sourceRow, const ModelIndex &sourceParent) const {
    const ContentTree *tree = static_cast<const ContentTree *>(sourceModel());
    if(!tree) {
        return false;
    }
    ModelIndex modelIndex = tree->index(sourceRow, 0, sourceParent);
    if(!modelIndex.isValid()) {
        return false;
    }
    if(m_directoriesOnly) {
        return tree->isDirectory(modelIndex) &&
               (filterFixedString().isEmpty() || matchesRow(tree, modelIndex));
    }
    return tree->isDirectory(modelIndex) || matchesType(tree, modelIndex);
}

bool ContentTreeProxyModel::matchesType(const ContentTree *tree, const ModelIndex &index) const {
    const TString type = tree->typeName(index);
    if(m_allAssets && m_referenceType.isEmpty() && m_contentTypes.empty() && type.isEmpty()) {
        return false;
    }
    return (m_referenceType.isEmpty() || type == m_referenceType) &&
           (m_contentTypes.empty() || m_contentTypes.find(type) != m_contentTypes.end());
}

bool ContentTreeProxyModel::matchesName(const ContentTree *tree, const ModelIndex &index) const {
    const TString filter = filterFixedString().toLower();
    const TString name = tree->data(index, DisplayRole).toString().toLower();
    const TString type = tree->typeName(index).toLower();
    return filter.isEmpty() || name.contains(filter) ||
           (m_referenceType.isEmpty() && type.contains(filter));
}

bool ContentTreeProxyModel::matchesRow(const ContentTree *tree, const ModelIndex &index) const {
    if(matchesName(tree, index)) {
        return true;
    }
    for(int row = 0; row < tree->rowCount(index); ++row) {
        if(matchesRow(tree, tree->index(row, 0, index))) {
            return true;
        }
    }
    return false;
}

void ContentTreeProxyModel::appendMatches(const ContentTree *tree, const ModelIndex &parentIndex) {
    for(int row = 0; row < tree->rowCount(parentIndex); ++row) {
        ModelIndex modelIndex = tree->index(row, 0, parentIndex);
        if(tree->isDirectory(modelIndex)) {
            appendMatches(tree, modelIndex);
        } else {
            if(matchesType(tree, modelIndex) && matchesName(tree, modelIndex)) {
                m_results.push_back(modelIndex);
            }
            for(int child = 0; child < tree->rowCount(modelIndex); ++child) {
                ModelIndex subItem = tree->index(child, 0, modelIndex);
                if(matchesType(tree, subItem) && matchesName(tree, subItem)) {
                    m_results.push_back(subItem);
                }
            }
        }
    }
}

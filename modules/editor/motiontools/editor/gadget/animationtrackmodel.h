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
#ifndef ANIMATIONTRACKMODEL_H
#define ANIMATIONTRACKMODEL_H

#include <abstractitemmodel.h>
#include <resources/animationclip.h>
#include <sortfilterproxymodel.h>

#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <vector>

class Actor;

class AnimationTrackModel : public AbstractItemModel {
public:
    enum {
        SortRole = AbstractItemModel::UserRole + 1,
        DepthRole,
        UnresolvedRole
    };

    AnimationTrackModel();
    ~AnimationTrackModel() override;

    void setTracks(const AnimationTracks *tracks, Actor *rootActor);

    int rowCount(const ModelIndex &parent = ModelIndex()) const override;
    int columnCount(const ModelIndex &parent = ModelIndex()) const override;
    ModelIndex index(int row, int column,
                     const ModelIndex &parent = ModelIndex()) const override;
    ModelIndex parent(const ModelIndex &index) const override;
    Variant data(const ModelIndex &index, int role = DisplayRole) const override;

    ModelIndex indexForTrack(int track) const;
    int trackForIndex(const ModelIndex &index) const;
    bool isUnresolved(const ModelIndex &index) const;
    Actor *actorForIndex(const ModelIndex &index) const;

private:
    struct Node;

    uint32_t idForIdentity(const std::string &identity) const;
    Node *findChild(Node *parent, const std::string &identity) const;
    Node *createNode(const TString &name, const std::string &identity, Node *parent,
                     bool unresolved = false, bool actorNode = false);
    const Node *nodeForIndex(const ModelIndex &index) const;
    void appendVisibleActor(Node *actorNode, int depth);

    std::vector<std::unique_ptr<Node>> m_nodes;
    std::map<uint32_t, Node *> m_nodesById;
    std::vector<Node *> m_logicalRoots;
    std::vector<Node *> m_roots;
    std::vector<Node *> m_trackNodes;
};

class AnimationTrackProxyModel : public SortFilterProxyModel {
protected:
    bool lessThan(const ModelIndex &left, const ModelIndex &right) const override;
};

#endif // ANIMATIONTRACKMODEL_H

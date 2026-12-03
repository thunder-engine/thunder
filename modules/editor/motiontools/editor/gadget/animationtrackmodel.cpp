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
#include "animationtrackmodel.h"

#include <components/actor.h>

#include <algorithm>
#include <string>

struct AnimationTrackModel::Node {
    TString name;
    TString displayName;
    std::string identity;
    Node *logicalParent = nullptr;
    std::vector<Node *> logicalChildren;
    Actor *actor = nullptr;
    uint32_t id = 0;
    int track = -1;
    int depth = 0;
    bool unresolved = false;
    bool actorNode = false;
};

AnimationTrackModel::AnimationTrackModel() = default;

AnimationTrackModel::~AnimationTrackModel() = default;

void AnimationTrackModel::setTracks(const AnimationTracks *tracks, Actor *rootActor) {
    m_nodes.clear();
    m_nodesById.clear();
    m_logicalRoots.clear();
    m_roots.clear();
    m_trackNodes.clear();
    if(!tracks) {
        return;
    }

    const TString rootName = rootActor ? rootActor->name() : TString();
    Node *root = createNode(rootName.isEmpty() ? TString("Animated Objects") : rootName,
                            "root:" + (rootActor ? std::to_string(rootActor->uuid()) :
                                                   rootName.toStdString()), nullptr, false, true);
    root->actor = rootActor;
    m_trackNodes.resize(tracks->size(), nullptr);
    for(size_t row = 0; row < tracks->size(); ++row) {
        const AnimationTrack &track = tracks->at(row);
        Node *object = root;
        StringList path = track.path().split('/');
        TString componentName;
        if(!path.empty()) {
            componentName = path.back();
            path.pop_back();
        }

        Actor *currentActor = rootActor;
        bool unresolved = !rootActor;
        for(const TString &part : path) {
            if(part.isEmpty()) {
                continue;
            }
            Actor *childActor = nullptr;
            if(currentActor && !unresolved) {
                for(Object *child : currentActor->getChildren()) {
                    Actor *candidate = dynamic_cast<Actor *>(child);
                    if(candidate && candidate->name() == part) {
                        childActor = candidate;
                        break;
                    }
                }
            }
            if(!childActor) {
                unresolved = true;
            }
            const std::string identity = childActor ?
                        "actor:" + std::to_string(childActor->uuid()) :
                        "unresolved:" + object->identity + "/" + part.toStdString();
            Node *child = findChild(object, identity);
            if(!child) {
                child = createNode(part, identity, object, unresolved, true);
            } else {
                child->unresolved = unresolved;
            }
            child->actor = childActor;
            object = child;
            currentActor = childActor;
        }

        if(!componentName.isEmpty()) {
            bool componentFound = false;
            if(currentActor && !unresolved) {
                for(Object *child : currentActor->getChildren()) {
                    if(child->name() == componentName) {
                        componentFound = true;
                        break;
                    }
                }
            }
            unresolved = unresolved || !componentFound;
        }

        if(!track.property().isEmpty()) {
            const TString property = track.property();
            const std::string identity = "track:" + std::to_string(row) + ":" +
                    object->identity + "/" + property.toStdString();
            m_trackNodes[row] = createNode(property, identity, object, unresolved);
            m_trackNodes[row]->track = static_cast<int>(row);
            m_trackNodes[row]->actor = object->actor;
            m_trackNodes[row]->displayName = object->name + " : " + property;
        } else if(object->track < 0) {
            object->track = static_cast<int>(row);
            m_trackNodes[row] = object;
            object->displayName = object->name + " : Track";
        } else {
            Node *trackNode = createNode("Track", "track:" + std::to_string(row) +
                                         ":" + object->identity, object);
            trackNode->track = static_cast<int>(row);
            trackNode->actor = object->actor;
            trackNode->displayName = object->name + " : Track";
            m_trackNodes[row] = trackNode;
        }
    }
    for(Node *logicalRoot : m_logicalRoots) {
        appendVisibleActor(logicalRoot, 0);
    }
}

int AnimationTrackModel::rowCount(const ModelIndex &parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_roots.size());
}

int AnimationTrackModel::columnCount(const ModelIndex &parent) const {
    A_UNUSED(parent);
    return 1;
}

ModelIndex AnimationTrackModel::index(int row, int column, const ModelIndex &parent) const {
    if(column != 0 || row < 0 || parent.isValid()) {
        return ModelIndex();
    }
    if(static_cast<size_t>(row) >= m_roots.size()) {
        return ModelIndex();
    }
    return createIndex(row, column, m_roots[row]->id);
}

ModelIndex AnimationTrackModel::parent(const ModelIndex &index) const {
    A_UNUSED(index);
    return ModelIndex();
}

Variant AnimationTrackModel::data(const ModelIndex &index, int role) const {
    const Node *node = nodeForIndex(index);
    if(!node) {
        return Variant();
    }
    if(role == DisplayRole) {
        return Variant(node->displayName.isEmpty() ? node->name : node->displayName);
    }
    if(role == SortRole) {
        return Variant(node->track >= 0 ? 0 : 1);
    }
    if(role == DepthRole) {
        return Variant(node->depth);
    }
    if(role == UnresolvedRole) {
        return Variant(node->unresolved);
    }
    return Variant();
}

ModelIndex AnimationTrackModel::indexForTrack(int track) const {
    if(track < 0 || static_cast<size_t>(track) >= m_trackNodes.size()) {
        return ModelIndex();
    }
    const Node *node = m_trackNodes[track];
    if(!node) {
        return ModelIndex();
    }
    const auto it = std::find(m_roots.begin(), m_roots.end(), node);
    if(it == m_roots.end()) {
        return ModelIndex();
    }
    return createIndex(static_cast<int>(std::distance(m_roots.begin(), it)), 0, node->id);
}

int AnimationTrackModel::trackForIndex(const ModelIndex &index) const {
    const Node *node = nodeForIndex(index);
    return node ? node->track : -1;
}

bool AnimationTrackModel::isUnresolved(const ModelIndex &index) const {
    const Node *node = nodeForIndex(index);
    return node && node->unresolved;
}

Actor *AnimationTrackModel::actorForIndex(const ModelIndex &index) const {
    const Node *node = nodeForIndex(index);
    while(node) {
        if(node->unresolved) {
            return nullptr;
        }
        if(node->actor) {
            return node->actor;
        }
        node = node->logicalParent;
    }
    return nullptr;
}

uint32_t AnimationTrackModel::idForIdentity(const std::string &identity) const {
    uint32_t id = 2166136261u;
    for(unsigned char character : identity) {
        id = (id ^ character) * 16777619u;
    }
    return id ? id : 1;
}

AnimationTrackModel::Node *AnimationTrackModel::findChild(Node *parent,
                                                           const std::string &identity) const {
    for(Node *child : parent->logicalChildren) {
        if(child->identity == identity) {
            return child;
        }
    }
    return nullptr;
}

AnimationTrackModel::Node *AnimationTrackModel::createNode(const TString &name,
                                                            const std::string &identity,
                                                            Node *parent,
                                                            bool unresolved,
                                                            bool actorNode) {
    std::unique_ptr<Node> item(new Node);
    item->name = name;
    item->identity = identity;
    item->logicalParent = parent;
    item->unresolved = unresolved;
    item->actorNode = actorNode;
    uint32_t id = idForIdentity(identity);
    while(m_nodesById.count(id) && m_nodesById[id]->identity != identity) {
        ++id;
        if(id == 0) {
            ++id;
        }
    }
    item->id = id;
    Node *node = item.get();
    m_nodesById[id] = node;
    m_nodes.push_back(std::move(item));
    if(parent) {
        parent->logicalChildren.push_back(node);
    } else {
        m_logicalRoots.push_back(node);
    }
    return node;
}

const AnimationTrackModel::Node *AnimationTrackModel::nodeForIndex(
        const ModelIndex &index) const {
    if(!index.isValid() || index.model() != this) {
        return nullptr;
    }
    auto it = m_nodesById.find(index.internalId());
    return it == m_nodesById.end() ? nullptr : it->second;
}

void AnimationTrackModel::appendVisibleActor(Node *actorNode, int depth) {
    std::vector<Node *> tracks;
    std::vector<Node *> childActors;
    if(actorNode->track >= 0) {
        tracks.push_back(actorNode);
    }
    for(Node *child : actorNode->logicalChildren) {
        if(child->actorNode) {
            childActors.push_back(child);
        } else {
            tracks.push_back(child);
        }
    }

    if(tracks.empty()) {
        for(Node *childActor : childActors) {
            appendVisibleActor(childActor, depth);
        }
        return;
    }

    for(Node *track : tracks) {
        track->depth = depth;
        m_roots.push_back(track);
    }

    for(Node *childActor : childActors) {
        appendVisibleActor(childActor, depth + 1);
    }
}

bool AnimationTrackProxyModel::lessThan(const ModelIndex &left,
                                        const ModelIndex &right) const {
    const AbstractItemModel *source = sourceModel();
    if(!source) {
        return false;
    }
    return source->data(left, AnimationTrackModel::SortRole).toInt() <
           source->data(right, AnimationTrackModel::SortRole).toInt();
}

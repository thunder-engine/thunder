#include "effectgraph.h"

#include <QDirIterator>

#include <file.h>
#include <url.h>
#include <editor/projectsettings.h>

#include <resources/visualeffect.h>
#include <systems/resourcesystem.h>

#include <pugixml.hpp>

#include "effectrootnode.h"
#include "effectbuilder.h"
#include "modules/emitterstate.h"
#include "modules/effectmodule.h"
#include "modules/spritemodule.h"
#include "modules/meshmodule.h"
#include "modules/custommodule.h"

namespace {
    const char *gEmitters("Emitters");
};

StringList EffectGraph::m_nodeTypes;
std::map<TString, TString> EffectGraph::m_exposedModules;

EffectGraph::EffectGraph() :
        m_rootNode(nullptr) {

    m_version = EffectBuilder::version();

    if(m_nodeTypes.empty()) {
        GraphNode::registerClassFactory(&Engine::instance());
        EffectRootNode::registerClassFactory(&Engine::instance());
        EffectModule::registerClassFactory(&Engine::instance());
        EmitterState::registerClassFactory(&Engine::instance());
        SpriteParticle::registerClassFactory(&Engine::instance());
        RenderableModule::registerClassFactory(&Engine::instance());
        MeshParticle::registerClassFactory(&Engine::instance());
        CustomModule::registerClassFactory(&Engine::instance());

        m_nodeTypes.push_back("EmitterUpdate/EmitterState");

        scanForFunctions();

        m_nodeTypes.push_back("Render/SpriteParticle");
        m_nodeTypes.push_back("Render/MeshParticle");
    }
}

void EffectGraph::scanForFunctions() {
    if(!File::handler() || !scanForFunctionsNoQt()) {
        scanForFunctionsQt();
    }
}

bool EffectGraph::scanForFunctionsNoQt() {
    if(!File::isDir("modules")) {
        return false;
    }

    StringList files = File::list("modules", true);
    files.remove_if([](const TString &path) {
        return Url(path).suffix() != "vfm";
    });
    if(files.empty()) {
        return false;
    }
    for(TString &path : files) {
        TString resourcePath = TString("modules/") + path;
        if(File::isFile(resourcePath)) {
            path = resourcePath;
        }
    }

    TString contentPath = Editor::project()->contentPath();
    if(File::isDir(contentPath)) {
        StringList contentFiles = File::list(contentPath, true);
        files.insert(files.end(), contentFiles.begin(), contentFiles.end());
    }

    for(auto &path : files) {
        if(Url(path).suffix() != "vfm") {
            continue;
        }

        File file(path);
        if(file.open(File::Read | File::Text)) {
            ByteArray data = file.readAll();
            pugi::xml_document doc;
            if(doc.load_buffer(data.data(), data.size()).status == pugi::status_ok) {
                pugi::xml_node function = doc.document_element();

                TString name(function.attribute("name").as_string());

                m_nodeTypes.push_back(name);
                TString baseName(Url(name).baseName());
                m_exposedModules[baseName] = path;
            }
        }
    }
    return true;
}

void EffectGraph::scanForFunctionsQt() {
    QStringList filter({"*.vfm"});

    StringList paths = {
        ":/modules",
        Editor::project()->contentPath()
    };

    for(auto &path : paths) {
        QStringList files;

        QDirIterator it(path.data(), filter, QDir::AllEntries | QDir::NoSymLinks | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while(it.hasNext()) {
            files << it.next();
        }

        for(auto &path : files) {
            QFile file(path);
            if(file.open(QFile::ReadOnly | QFile::Text)) {
                pugi::xml_document doc;
                if(doc.load_string(file.readAll().data()).status == pugi::status_ok) {
                    pugi::xml_node function = doc.document_element();

                    TString name(function.attribute("name").as_string());

                    m_nodeTypes.push_back(name);
                    TString baseName(Url(name).baseName());
                    m_exposedModules[baseName] = path.toStdString();
                }
            }
        }
    }
}

GraphNode *EffectGraph::nodeCreate(const TString &type, int &index) {
    if(type == "EffectEmitter") {
        GraphNode *node = Engine::objectCreate<EffectRootNode>();
        node->setGraph(this);

        if(index == -1) {
            index = m_nodes.size();
            m_nodes.push_back(node);
        } else {
            m_nodes.insert(std::next(m_nodes.begin(), index), node);
        }

        return node;
    }

    return nullptr;
}

void EffectGraph::onNodesLoaded() {
    m_rootNode = nullptr;

    for(auto it : m_nodes) {
        EffectRootNode *entry = dynamic_cast<EffectRootNode *>(it);
        if(entry) {
            m_rootNode = entry;
            break;
        }
    }

    if(m_rootNode == nullptr) {
        m_rootNode = new EffectRootNode;

        m_rootNode->setName("EffectEmitter");
        m_rootNode->setGraph(this);

        m_nodes.push_front(m_rootNode);
    }
}

void EffectGraph::moduleChanged() {
    emitSignal(_SIGNAL(moduleChanged()));
}

void EffectGraph::effectUpdated() {
    emitSignal(_SIGNAL(effectUpdated()));
}

StringList EffectGraph::nodeList() const {
    return StringList();
}

GraphNode *EffectGraph::defaultNode() const {
    return m_rootNode;
}

TString EffectGraph::modulePath(const TString &name) {
    auto it = m_exposedModules.find(name);
    if(it != m_exposedModules.end()) {
        return it->second;
    }
    return TString();
}

StringList EffectGraph::modules() const {
    return m_nodeTypes;
}

VariantMap EffectGraph::data() const {
    VariantMap user;

    VariantList emitters;
    for(GraphNode *node : m_nodes) {
        EffectRootNode *rootNode = dynamic_cast<EffectRootNode *>(node);
        if(rootNode) {
            emitters.push_back(rootNode->saveData());
        }
    }
    user[gEmitters] = emitters;

    return user;
}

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

#include "config.h"

#include <QMimeData>

#include <url.h>
#include <file.h>

#include <editor/assetmanager.h>
#include <editor/assetconverter.h>
#include <editor/projectsettings.h>
#include <editor/codebuilder.h>

class ContentTreeProxy : public Object {
    A_OBJECT(ContentTreeProxy, Object, Editor)

    A_METHODS(
        A_SLOT(ContentTreeProxy::onDirectoryChanged)
    )

    void setOrigin(ContentTree *origin) {
        m_origin = origin;

        connect(Editor::assets(), _SIGNAL(directoryChanged(TString)), this, _SLOT(onDirectoryChanged(TString)));
        //connect(Editor::assets(), &AssetManager::iconUpdated, this, &ContentTree::onRendered);
    }

    void onDirectoryChanged(const TString &path) {
        m_origin->update();
    }

private:
    ContentTree *m_origin = nullptr;
};

ContentTree::ContentTree() :
        BaseObjectModel(nullptr),
        m_content(new QObject(m_rootItem)),
        m_newAsset(new QObject),
        m_contentTreeProxy(new ContentTreeProxy) {

    addItem(m_content);
    addItem(m_newAsset);

    m_content->setObjectName("Content");

    m_folder = QImage(":/Style/styles/dark/images/folder.svg");

    m_contentTreeProxy->setOrigin(this);
}

int ContentTree::columnCount(const QModelIndex &) const {
    return 1;
}

QVariant ContentTree::data(const QModelIndex &index, int role) const {
    if(!index.isValid()) {
        return QVariant();
    }

    QObject *item = getObject(index);
    if(item) {
        TString path(item->objectName().toStdString());
        switch(role) {
            case Qt::EditRole:
            case Qt::DisplayRole: {
                switch(index.column()) {
                    case 1:  return File::isDir(path);
                    case 2:  return item->property(gType);
                    default: return Url(path).baseName().data();
                }
            }
            case Qt::DecorationRole: {
                return item->property(gIcon).value<QImage>();
            }
            default: break;
        }
    }

    return QVariant();
}

bool ContentTree::setData(const QModelIndex &index, const QVariant &value, int role) {
    Q_UNUSED(role)
    switch(index.column()) {
        case 0: {
            QObject *item = getObject(index);
            if(item) {
                Url url(item->objectName().toStdString());
                TString stringValue(value.toString().toStdString());
                TString dest(url.absoluteDir() + "/" + stringValue);
                if(!url.suffix().isEmpty()) {
                    dest += TString(".") + url.suffix();
                }
                if(item == m_newAsset) {
                    TString source(m_newAsset->property(gImport).toString().toStdString());
                    if(source.isEmpty()) {
                        File::mkDir(dest);
                    } else {
                        AssetManager *mgr = Editor::assets();
                        AssetConverter *converter = mgr->getConverter(dest);
                        if(converter) {
                            converter->createFromTemplate(dest);
                        } else {
                            TString suffix = url.suffix().toLower();
                            for(auto builder : mgr->builders()) {
                                for(auto &it : builder->suffixes()) {
                                    if(it == suffix) {
                                        builder->createFromTemplate(dest);
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    m_newAsset->setParent(nullptr);
                } else {
                    Editor::assets()->renameResource(url.absoluteFilePath(), dest);
                }
            }
        } break;
        default: break;
    }
    return true;
}

Qt::ItemFlags ContentTree::flags(const QModelIndex &index) const {
    Qt::ItemFlags flags = BaseObjectModel::flags(index) | Qt::ItemIsSelectable;
    if(index.parent().isValid()) {
        flags |= Qt::ItemIsEditable;
    }
    return flags;
}

TString ContentTree::path(const QModelIndex &index) const {
    if(index.isValid()) {
        QObject *item = getObject(index);
        if(item && item != m_content) {
            return item->objectName().toStdString();
        }
    }

    return TString(Editor::project()->contentPath());
}

void ContentTree::onRendered(const TString &uuid) {
    AssetManager *asset = Editor::assets();

    TString path(Editor::project()->contentPath() + "/" + asset->uuidToPath(uuid));
    AssetConverterSettings *settings = asset->fetchSettings(path);
    if(settings) {
        //settings->resetIcon(uuid);

        QObject *item(m_rootItem->findChild<QObject *>(settings->source().data()));
        if(item) {
            item->setProperty(gType, asset->assetTypeName(path).data());

            //QImage img = settings->image(uuid);
            //if(!img.isNull()) {
            //    item->setProperty(gIcon, img);
            //}

            emit layoutAboutToBeChanged();
            emit layoutChanged();
        }
    }
}

bool ContentTree::reimportResource(const QModelIndex &index) {
    QObject *item = getObject(index);
    if(item) {
        Editor::assets()->pushToImport(item->objectName().toStdString());
    }
    return true;
}

bool ContentTree::removeResource(const QModelIndex &index) {
    if(index.isValid()) {
        QObject *item = getObject(index);
        if(item) {
            Editor::assets()->removeResource(item->objectName().toStdString());
            item->setParent(nullptr);
            delete item;
        }
    }

    emit layoutAboutToBeChanged();
    emit layoutChanged();
    return true;
}

QModelIndex ContentTree::getContent() const {
    return getIndex(m_content, QModelIndex());
}

QModelIndex ContentTree::setNewAsset(const TString &name, const TString &source, bool directory) {
    if(!name.isEmpty()) {
        Url url(name);

        QObject *parent = m_rootItem->findChild<QObject *>(url.absoluteDir().data());
        if(parent == nullptr) {
            parent = m_content;
        }

        m_newAsset->setParent(parent);
        m_newAsset->setObjectName(name.data());
        m_newAsset->setProperty(gImport, source.data());
        //m_newAsset->setProperty(gIcon, (directory) ? m_folder : AssetConverterSettings::documentImage(Url(source).suffix()));
    } else {
        m_newAsset->setParent(nullptr);
    }

    emit layoutAboutToBeChanged();
    emit layoutChanged();

    return getIndex(m_newAsset);
}

void ContentTree::update() {
    TString contentPath(Editor::project()->contentPath());
    QObject *parent = m_rootItem->findChild<QObject *>(contentPath.data());
    if(parent == nullptr) {
        parent = m_content;
    }
    clean(parent);

    AssetManager *mgr = Editor::assets();

    StringList list = File::list(contentPath);
    for(TString &path : list) {
        Url info(path);
        if(info.suffix() == gMetaExt) {
            continue;
        }

        TString parentDir = info.absoluteDir();
        parent = m_rootItem->findChild<QObject *>(parentDir.data());
        if(parent == nullptr) {
            parent = m_content;
        }

        QObject *item = parent->findChild<QObject *>(path.data());
        if(!item) {
            item = new QObject(parent);
            item->setObjectName(path.data());
            if(!File::isDir(path)) {
                item->setProperty(gType, mgr->assetTypeName(path).data());
                AssetConverterSettings *settings = mgr->fetchSettings(path);
                //item->setProperty(gIcon, settings->image(settings->destination()));
            } else {
                item->setProperty(gIcon, m_folder);
            }
            addItem(item);
        }
    }

    emit layoutAboutToBeChanged();
    emit layoutChanged();
}

void ContentTree::clean(QObject *parent) {
    foreach(QObject *it, parent->children()) {
        TString path = it->objectName().toStdString();
        clean(it);
        if(!File::exists(path)) {
            m_items.remove(reinterpret_cast<quintptr>(it));
            it->setParent(nullptr);
            it->deleteLater();
        }
    }
}

void ContentTree::revert() {
    m_newAsset->setParent(nullptr);

    emit layoutAboutToBeChanged();
    emit layoutChanged();
}

Qt::DropActions ContentTree::supportedDropActions() const {
    return Qt::CopyAction | Qt::MoveAction;
}

QStringList ContentTree::mimeTypes() const {
    return {gMimeContent};
}

QMimeData *ContentTree::mimeData(const QModelIndexList &indexes) const {
    QStringList list;
    foreach(QModelIndex index, indexes) {
        if(index.isValid()) {
            QObject *item = getObject(index);
            QString path = item->objectName();
            if(!path.isEmpty()) {
                list << path;
            }
        }
    }
    if(list.isEmpty()) {
        return nullptr;
    }
    QMimeData *mimeData = new QMimeData();
    mimeData->setData(gMimeContent, qPrintable(list.join(";")));
    return mimeData;
}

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
#include "objectpicker.h"

#include <components/actor.h>
#include <components/button.h>
#include <components/label.h>
#include <components/layout.h>
#include <components/lineedit.h>
#include <components/listview.h>
#include <components/scene.h>
#include <components/treeview.h>

#include <engine.h>
#include <log.h>
#include <metaobject.h>
#include <sortfilterproxymodel.h>
#include <system.h>

#include <screens/objecthierarchy/objecthierarchymodel.h>
#include <screens/contentbrowser/contenttree.h>

class ReferenceObjectFilterProxyModel : public SortFilterProxyModel {
public:
    void setReferenceType(const TString &type) {
        m_referenceType = type;
    }

protected:
    bool filterAcceptsRow(int sourceRow, const ModelIndex &sourceParent) const override {
        const ModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
        if(!index.isValid()) {
            return false;
        }

        Object *object = Engine::findObject(index.internalId());
        const TString filter = filterFixedString().toLower();
        const TString name =
                sourceModel()->data(index, AbstractItemModel::DisplayRole).toString().toLower();
        const TString type = object ? object->typeName().toLower() : TString();
        if((filter.isEmpty() || name.contains(filter) || type.contains(filter)) &&
           matchesReferenceType(object)) {
            return true;
        }

        for(int row = 0; row < sourceModel()->rowCount(index); ++row) {
            if(filterAcceptsRow(row, index)) {
                return true;
            }
        }
        return false;
    }

private:
    bool matchesReferenceType(Object *object) const {
        if(!object) {
            return false;
        }
        if(m_referenceType.isEmpty()) {
            return true;
        }

        TString typeName = object->typeName();
        if(typeName.isEmpty()) {
            typeName = object->metaObject()->name();
        }
        auto factory = System::metaFactory(typeName);
        if(factory && factory->first->canCastTo(m_referenceType.data())) {
            return true;
        }
        Actor *actor = dynamic_cast<Actor *>(object);
        return actor && actor->component(m_referenceType);
    }

    TString m_referenceType;
};

ObjectPicker::ObjectPicker() {
    setName("ObjectPicker");
    setSize(Vector2(400.0f, 340.0f));
    setPadding(Vector4(8.0f));
    setBackgroundColor(Vector4(0.16f, 0.16f, 0.16f, 1.0f));

    Layout *layout = new Layout;
    layout->setOrientation(Widget::Vertical);
    layout->setSpacing(4);
    setLayout(layout);

    m_title = Widget::createWidget<Label>("ObjectPickerTitle", this);
    m_title->setSize(Vector2(0.0f, 24.0f));
    m_title->setHorizontalPolicy(Widget::Expanding);
    m_title->setVerticalPolicy(Widget::Fixed);
    layout->addWidget(m_title);

    m_search = Widget::createWidget<LineEdit>("ObjectPickerSearch", this);
    m_search->setSize(Vector2(0.0f, 24.0f));
    m_search->setPlaceholderText("Search");
    m_search->setHorizontalPolicy(Widget::Expanding);
    m_search->setVerticalPolicy(Widget::Fixed);
    layout->addWidget(m_search);

    m_tree = Widget::createWidget<TreeView>("ObjectPickerTree", this);
    m_tree->setHorizontalPolicy(Widget::Expanding);
    m_tree->setVerticalPolicy(Widget::Expanding);
    layout->addWidget(m_tree);

    m_assetList = Widget::createWidget<ListView>("ObjectPickerAssets", this);
    m_assetList->setHorizontalPolicy(Widget::Expanding);
    m_assetList->setVerticalPolicy(Widget::Expanding);
    m_assetList->setViewMode(ListView::IconMode);
    m_assetList->setGridSize(Vector2(96.0f, 104.0f));
    m_assetList->setSelectionMode(AbstractItemView::SingleSelection);
    m_assetList->setVisible(false);
    layout->addWidget(m_assetList);

    Widget *buttons = Widget::createWidget<Widget>("ObjectPickerButtons", this);
    buttons->setSize(Vector2(0.0f, 28.0f));
    buttons->setHorizontalPolicy(Widget::Expanding);
    buttons->setVerticalPolicy(Widget::Fixed);
    Layout *buttonLayout = new Layout;
    buttonLayout->setOrientation(Widget::Horizontal);
    buttonLayout->setSpacing(4);
    buttons->setLayout(buttonLayout);
    layout->addWidget(buttons);

    Button *select = Widget::createWidget<Button>("SelectObject", buttons);
    Button *clear = Widget::createWidget<Button>("ClearObject", buttons);
    Button *cancel = Widget::createWidget<Button>("CancelObjectSelection", buttons);
    if(!select || !clear || !cancel) {
        aError() << "Unable to create the object picker buttons.";
        return;
    }
    for(Button *button : {select, clear, cancel}) {
        button->setSize(Vector2(0.0f, 28.0f));
        button->setHorizontalPolicy(Widget::Expanding);
        button->setVerticalPolicy(Widget::Fixed);
        buttonLayout->addWidget(button);
    }
    select->setText("Select");
    clear->setText("None");
    cancel->setText("Cancel");

    connect(m_search, _SIGNAL(editingFinished()), this, _SLOT(onSearchChanged()));
    connect(m_search, _SIGNAL(focusOut()), this, _SLOT(onSearchChanged()));
    connect(m_tree, _SIGNAL(activated(ModelIndex)), this, _SLOT(onIndexActivated(ModelIndex)));
    connect(m_assetList, _SIGNAL(activated(ModelIndex)), this, _SLOT(onIndexActivated(ModelIndex)));
    connect(select, _SIGNAL(clicked()), this, _SLOT(onSelectClicked()));
    connect(clear, _SIGNAL(clicked()), this, _SLOT(onClearClicked()));
    connect(cancel, _SIGNAL(clicked()), this, _SLOT(onCancelClicked()));
    m_ready = true;
}

ObjectPicker::~ObjectPicker() {
    if(m_tree) {
        m_tree->setModel(nullptr);
    }
    if(m_assetList) {
        m_assetList->setModel(nullptr);
    }
    delete m_sceneFilter;
    delete m_sceneModel;
    delete m_assetProxy;
    delete m_assetModel;
}

void ObjectPicker::update(const Vector2 &pos) {
    Dialog::update(pos);
    if(m_search) {
        const TString search = m_search->text().toLower().trimmed();
        if(search != m_appliedSearch) {
            updateFilter();
        }
    }
}

ObjectPicker *ObjectPicker::instance() {
    static ObjectPicker instance;
    return &instance;
}

bool ObjectPicker::open(Widget *anchor, bool resource, const TString &type, Scene *scene) {
    if(!m_ready) {
        return false;
    }
    if(resource) {
        if(!m_assetModel) {
            m_assetModel = new ContentTree;
            m_assetProxy = new ContentTreeProxyModel;
            m_assetProxy->setSourceModel(m_assetModel);
            m_assetProxy->setFlatResults(true);
            m_assetProxy->setAllAssets(true);
            m_assetProxy->setFilterCaseSensitivity(SortFilterProxyModel::CaseInsensitive);
        }
        m_assetModel->refresh();
        m_assetProxy->setReferenceType(type);
        m_assetProxy->setFilterFixedString(TString());
        m_assetProxy->refresh();
        m_assetList->setModel(m_assetProxy);
        m_assetList->setRootIndex(ModelIndex());
        m_assetList->setVisible(true);
        m_tree->setVisible(false);
        m_title->setText("Select Asset");
    } else {
        if(!m_sceneModel) {
            m_sceneModel = new ObjectHierarchyModel;
            m_sceneFilter = new ReferenceObjectFilterProxyModel;
            m_sceneFilter->setSourceModel(m_sceneModel);
            m_sceneFilter->setFilterCaseSensitivity(SortFilterProxyModel::CaseInsensitive);
        }
        m_sceneModel->setRoot(scene);
        m_sceneFilter->setReferenceType(type);
        m_tree->setModel(m_sceneFilter);
        m_tree->expandToDepth(8);
        m_tree->setVisible(true);
        m_assetList->setVisible(false);
        m_title->setText("Select Scene Object");
    }

    m_resource = resource;
    m_search->setText(TString());
    updateFilter();
    if(!show(anchor)) {
        aWarning() << "Unable to show the object picker.";
        return false;
    }
    return true;
}

void ObjectPicker::objectSelected(Object *object) {
    emitSignal(_SIGNAL(objectSelected(Object *)), Variant::fromValue(object));
}

void ObjectPicker::clearRequested() {
    emitSignal(_SIGNAL(clearRequested()));
}

void ObjectPicker::updateFilter() {
    m_appliedSearch = m_search ? m_search->text().toLower().trimmed() : TString();
    if(m_resource && m_assetModel && m_assetProxy && m_assetList->model() == m_assetProxy) {
        m_assetProxy->setFilterFixedString(m_appliedSearch);
        m_assetProxy->refresh();
        m_assetList->refresh();
    } else if(m_sceneFilter && m_tree->model() == m_sceneFilter) {
        m_sceneFilter->setFilterFixedString(m_search->text());
        m_tree->refresh();
    }
}

void ObjectPicker::onSearchChanged() {
    updateFilter();
}

void ObjectPicker::onIndexActivated(const ModelIndex &index) {
    if(!index.isValid()) {
        return;
    }
    if(m_resource && m_assetProxy && index.model() == m_assetProxy) {
        m_assetList->setCurrentIndex(index);
        onSelectClicked();
    } else if(m_tree && index.model() == m_sceneFilter) {
        m_tree->setCurrentIndex(index);
        onSelectClicked();
    }
}

void ObjectPicker::onSelectClicked() {
    ModelIndex index;
    if(m_resource && m_assetList) {
        index = m_assetList->currentIndex();
    } else if(m_tree) {
        index = m_tree->currentIndex();
    }
    if(!index.isValid()) {
        return;
    }

    Object *selected = nullptr;
    if(m_resource) {
        if(!m_assetModel || !m_assetProxy || index.model() != m_assetProxy) {
            return;
        }
        const ModelIndex sourceIndex = m_assetProxy->mapToSource(index);
        selected = m_assetModel->settings(sourceIndex);
    } else if(m_sceneFilter && m_sceneModel) {
        if(index.model() != m_sceneFilter) {
            return;
        }
        const ModelIndex sourceIndex = m_sceneFilter->mapToSource(index);
        selected = Engine::findObject(sourceIndex.internalId());
    }

    if(!selected) {
        aWarning() << "Unable to resolve the selected object in the picker.";
        return;
    }
    objectSelected(selected);
    hide();
}

void ObjectPicker::onClearClicked() {
    clearRequested();
    hide();
}

void ObjectPicker::onCancelClicked() {
    hide();
}

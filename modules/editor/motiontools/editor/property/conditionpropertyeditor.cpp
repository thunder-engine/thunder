#include "conditionpropertyeditor.h"

#include "animationcontrollergraph.h"
#include "../../converter/statelink.h"

#include <components/checkbox.h>
#include <components/combobox.h>
#include <components/lineedit.h>
#include <components/menu.h>

#include <metatype.h>
#include <resources/animationstatemachine.h>

#include <algorithm>
#include <iterator>

ConditionPropertyEditor::ConditionPropertyEditor() :
        PropertyEdit() {
    m_name = Widget::createWidget<ComboBox>("ConditionVariable", this);
    m_rule = Widget::createWidget<ComboBox>("ConditionRule", this);
    m_value = Widget::createWidget<LineEdit>("ConditionValue", this);
    m_boolean = Widget::createWidget<CheckBox>("ConditionBoolean", this);

    if(m_name) {
        m_name->setText("Variable");
        m_name->setSize(Vector2(70.0f, 24.0f));
        m_name->setHorizontalPolicy(Widget::Fixed);
        addEditor(m_name);
        if(m_name->menu()) {
            m_name->menu()->clear();
            connect(m_name->menu(), _SIGNAL(triggered(int)), this, _SLOT(onNameSelected(int)));
        }
    }
    if(m_rule) {
        m_rule->setText("Rule");
        m_rule->setSize(Vector2(70.0f, 24.0f));
        m_rule->setHorizontalPolicy(Widget::Fixed);
        addEditor(m_rule);
        if(m_rule->menu()) {
            m_rule->menu()->clear();
            connect(m_rule->menu(), _SIGNAL(triggered(int)), this, _SLOT(onRuleSelected(int)));
        }
    }
    if(m_value) {
        addEditor(m_value);
        m_value->setSize(Vector2(0.0f, 24.0f));
        connect(m_value, _SIGNAL(editingFinished()), this, _SLOT(onValueEdited()));
    }
    if(m_boolean) {
        m_boolean->setSize(Vector2(20.0f, 20.0f));
        m_boolean->setHorizontalPolicy(Widget::Fixed);
        addEditor(m_boolean);
        connect(m_boolean, _SIGNAL(toggled(bool)), this, _SLOT(onBooleanToggled(bool)));
    }

    if(m_value) {
        m_value->setVisible(false);
    }
    if(m_boolean) {
        m_boolean->setVisible(false);
    }
}

void ConditionPropertyEditor::setObjects(const Object::ObjectList &objects, const TString &property) {
    PropertyEdit::setObjects(objects, property);
    m_graph = nullptr;
    m_variableNames.clear();

    StateLink *link = dynamic_cast<StateLink *>(editedObject());
    if(link && link->sender) {
        m_graph = dynamic_cast<AnimationControllerGraph *>(link->sender->graph());
    }

    if(m_name && m_name->menu()) {
        m_name->menu()->clear();
        if(m_graph) {
            const StringList variables = m_graph->variables();
            m_variableNames.assign(variables.begin(), variables.end());
            for(const TString &name : variables) {
                m_name->menu()->addAction(name);
            }
        }
        m_name->setEnabled(!m_variableNames.empty());
        if(m_variableNames.empty()) {
            m_name->setText("No Variables");
        }
    }
}

Variant ConditionPropertyEditor::data() const {
    return VariantMap({
        { "name", m_conditionName },
        { "type", m_conditionRule },
        { "value", m_conditionValue }
    });
}

void ConditionPropertyEditor::setData(const Variant &data) {
    const VariantMap map = data.toMap();
    if(map.empty()) {
        if(!m_variableNames.empty() && m_graph) {
            m_conditionName = m_variableNames.front();
            m_conditionValue = m_graph->variable(m_conditionName);
            refreshRules(true);
            refreshValueEditor();
            if(m_name) {
                m_name->setText(m_conditionName);
            }
        } else {
            m_conditionName.clear();
            m_conditionValue = Variant();
            m_conditionRule = -1;
            refreshRules(false);
            refreshValueEditor();
        }
        return;
    }

    const auto name = map.find("name");
    const auto rule = map.find("type");
    const auto value = map.find("value");
    if(name == map.end() || rule == map.end() || value == map.end()) {
        return;
    }

    m_updating = true;
    m_conditionName = name->second.toString();
    m_conditionRule = rule->second.toInt();
    m_conditionValue = value->second;
    if(m_name) {
        m_name->setText(m_conditionName);
    }
    refreshRules(false);
    refreshValueEditor();
    m_updating = false;
}

void ConditionPropertyEditor::refreshRules(bool selectFirst) {
    if(!m_rule || !m_rule->menu()) {
        return;
    }

    m_rule->menu()->clear();
    m_rules.clear();
    const int type = m_conditionValue.type();
    if(type == MetaType::BOOLEAN || type == MetaType::INTEGER) {
        m_rule->menu()->addAction("Equals");
        m_rules.push_back(AnimationTransitionCondition::Equals);
        m_rule->menu()->addAction("Not Equals");
        m_rules.push_back(AnimationTransitionCondition::NotEquals);
    }
    if(type == MetaType::INTEGER || type == MetaType::FLOAT) {
        m_rule->menu()->addAction("Greater");
        m_rules.push_back(AnimationTransitionCondition::Greater);
        m_rule->menu()->addAction("Less");
        m_rules.push_back(AnimationTransitionCondition::Less);
    }

    if(selectFirst && !m_rules.empty()) {
        m_conditionRule = m_rules.front();
    }
    m_rule->setEnabled(!m_rules.empty());
    setRuleText();
}

void ConditionPropertyEditor::refreshValueEditor() {
    const int type = m_conditionValue.type();
    const bool isBoolean = type == MetaType::BOOLEAN;
    const bool isNumeric = type == MetaType::INTEGER || type == MetaType::FLOAT;
    if(m_boolean) {
        m_boolean->blockSignals(true);
        m_boolean->setChecked(m_conditionValue.toBool());
        m_boolean->blockSignals(false);
        m_boolean->setVisible(isBoolean);
    }
    if(m_value) {
        m_value->setVisible(isNumeric);
        m_value->setText(m_conditionValue.toString());
    }
}

void ConditionPropertyEditor::setRuleText() {
    if(!m_rule || !m_rule->menu()) {
        return;
    }
    const auto it = std::find(m_rules.begin(), m_rules.end(), m_conditionRule);
    if(it == m_rules.end()) {
        m_rule->setText(m_rules.empty() ? TString("No Rules") : TString("Select Rule"));
    } else {
        const int index = static_cast<int>(std::distance(m_rules.begin(), it));
        m_rule->setText(m_rule->menu()->itemText(index));
    }
}

void ConditionPropertyEditor::onNameSelected(int index) {
    if(m_updating || !m_graph || index < 0 ||
       static_cast<size_t>(index) >= m_variableNames.size()) {
        return;
    }

    const TString name = m_variableNames[static_cast<size_t>(index)];
    if(name == m_conditionName) {
        return;
    }

    m_conditionName = name;
    m_conditionValue = m_graph->variable(m_conditionName);
    refreshRules(true);
    refreshValueEditor();
    editFinished();
}

void ConditionPropertyEditor::onRuleSelected(int index) {
    if(m_updating || index < 0 || static_cast<size_t>(index) >= m_rules.size()) {
        return;
    }
    const int rule = m_rules[static_cast<size_t>(index)];
    if(rule != m_conditionRule) {
        m_conditionRule = rule;
        setRuleText();
        editFinished();
    }
}

void ConditionPropertyEditor::onValueEdited() {
    if(m_updating || !m_value) {
        return;
    }

    const TString text = m_value->text();
    Variant value;
    if(m_conditionValue.type() == MetaType::INTEGER) {
        int integer = 0;
        if(!PropertyEdit::parseInteger(text, integer)) {
            m_value->setText(m_conditionValue.toString());
            return;
        }
        value = integer;
    } else {
        float real = 0.0f;
        if(!PropertyEdit::parseFloat(text, real)) {
            m_value->setText(m_conditionValue.toString());
            return;
        }
        value = real;
    }

    if(value != m_conditionValue) {
        m_conditionValue = value;
        editFinished();
    }
}

void ConditionPropertyEditor::onBooleanToggled(bool checked) {
    if(!m_updating && m_conditionValue.toBool() != checked) {
        m_conditionValue = checked;
        editFinished();
    }
}

PropertyEdit *ConditionPropertyEditor::createEditor(uint32_t type, const TString &editor) {
    if((type == MetaType::VARIANTMAP || type == MetaType::INVALID) && editor == "Condition") {
        return new ConditionPropertyEditor();
    }
    return nullptr;
}

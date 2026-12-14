#ifndef CONDITIONPROPERTYEDITOR_H
#define CONDITIONPROPERTYEDITOR_H

#include <editor/propertyedit.h>

#include <vector>

class CheckBox;
class ComboBox;
class LineEdit;
class AnimationControllerGraph;

class ConditionPropertyEditor : public PropertyEdit {
    A_OBJECT(ConditionPropertyEditor, PropertyEdit, Editor)
    A_METHODS(
        A_SLOT(ConditionPropertyEditor::onNameSelected),
        A_SLOT(ConditionPropertyEditor::onRuleSelected),
        A_SLOT(ConditionPropertyEditor::onValueEdited),
        A_SLOT(ConditionPropertyEditor::onBooleanToggled)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    ConditionPropertyEditor();

    void setObjects(const Object::ObjectList &objects, const TString &property) override;
    Variant data() const override;
    void setData(const Variant &data) override;

    static PropertyEdit *createEditor(uint32_t type, const TString &editor);

private:
    void refreshRules(bool selectFirst);
    void refreshValueEditor();
    void setRuleText();

    void onNameSelected(int index);
    void onRuleSelected(int index);
    void onValueEdited();
    void onBooleanToggled(bool checked);

private:
    AnimationControllerGraph *m_graph = nullptr;
    ComboBox *m_name = nullptr;
    ComboBox *m_rule = nullptr;
    LineEdit *m_value = nullptr;
    CheckBox *m_boolean = nullptr;
    std::vector<TString> m_variableNames;
    std::vector<int> m_rules;
    TString m_conditionName;
    Variant m_conditionValue;
    int m_conditionRule = -1;
    bool m_updating = false;
};

#endif // CONDITIONPROPERTYEDITOR_H

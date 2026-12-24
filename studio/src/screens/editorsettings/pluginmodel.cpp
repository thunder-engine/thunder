#include "pluginmodel.h"

#include <editor.h>
#include <editor/pluginmanager.h>
#include <object.h>

namespace {
    TString pluginProperty(const TString &pluginName, const TString &property) {
        return TString("Plugins/") + pluginName + TString("/") + property;
    }
}

PluginSettings::PluginSettings() {
    refresh();
}

void PluginSettings::refresh() {
    blockSignals(true);

    const StringList properties(dynamicPropertyNames());
    for(const TString &name : properties) {
        EditorSettings::setProperty(name.data(), Variant());
    }
    m_pluginIndexes.clear();

    PluginManager *plugins = Editor::plugins();
    if(!plugins) {
        blockSignals(false);
        return;
    }

    for(int row = 0; row < plugins->pluginCount(); ++row) {
        PluginInfo info;
        if(!plugins->pluginInfo(row, info)) {
            continue;
        }

        m_pluginIndexes[info.name] = row;
        registerValue(pluginProperty(info.name, "Enabled"), Variant(info.enabled));
        registerValue(pluginProperty(info.name, "Description"), Variant(info.description.isEmpty() ? TString("No description") : info.description), "ReadOnly");
        registerValue(pluginProperty(info.name, "Version"), Variant(info.version.isEmpty() ? TString("Unknown") : info.version), "ReadOnly");
        registerValue(pluginProperty(info.name, "Author"), Variant(info.author.isEmpty() ? TString("Unknown") : info.author), "ReadOnly");
        registerValue(pluginProperty(info.name, "Path"), Variant(info.path), "ReadOnly");
    }

    blockSignals(false);
}

void PluginSettings::setProperty(const char *name, const Variant &value) {
    const TString property(name);
    const TString prefix("Plugins/");
    const TString enabledSuffix("/Enabled");
    if(property.startsWith(prefix) &&
       property.length() >= enabledSuffix.length() &&
       property.mid(property.length() - enabledSuffix.length(), enabledSuffix.length()) == enabledSuffix) {
        const TString pluginName = property.mid(prefix.length(),
                                                property.length() - prefix.length() - enabledSuffix.length());
        const auto it = m_pluginIndexes.find(pluginName);
        if(it != m_pluginIndexes.end()) {
            Editor::plugins()->setPluginEnabled(it->second, value.toBool());
        }
    }
    EditorSettings::setProperty(name, value);
}

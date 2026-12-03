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
#include "projectmodel.h"

#include <QSettings>
#include <QApplication>
#include <QFont>
#include <QDir>
#include <QFile>
#include <QSaveFile>

#include <url.h>
#include <file.h>
#include <json.h>
#include <log.h>
#include <standardpaths.h>

#include <algorithm>

const char *gProjects("launcher.projects");
const char *gRecentProjectsFile("recent_projects.json");

namespace {
    QString recentProjectsFilePath() {
        const TString configDirectory = StandardPaths::appendOrganizationAndApp(
                    StandardPaths::writableLocation(StandardPaths::ConfigLocation),
                    COMPANY_NAME,
                    EDITOR_NAME);
        if(configDirectory.isEmpty()) {
            aWarning() << "Unable to determine the application configuration directory.";
            return QString();
        }

        const QString directory = QString::fromUtf8(configDirectory.data());
        if(!QDir().mkpath(directory)) {
            aWarning() << "Unable to create the application configuration directory:" << configDirectory;
            return QString();
        }
        return QDir(directory).filePath(gRecentProjectsFile);
    }

    void appendUnique(StringList &projects, const TString &path) {
        if(!path.isEmpty() && std::find(projects.begin(), projects.end(), path) == projects.end()) {
            projects.push_back(path);
        }
    }

    StringList readRecentProjectsFile(const QString &path) {
        StringList projects;
        if(path.isEmpty()) {
            return projects;
        }

        QFile recentProjectsFile(path);
        if(!recentProjectsFile.exists()) {
            return projects;
        }
        if(!recentProjectsFile.open(QIODevice::ReadOnly)) {
            return projects;
        }
        const Variant recentProjects = Json::load(TString(recentProjectsFile.readAll().toStdString()));
        recentProjectsFile.close();
        if(!recentProjects.isValid() || recentProjects.type() != MetaType::VARIANTLIST) {
            return projects;
        }

        for(const Variant &entry : recentProjects.toList()) {
            appendUnique(projects, entry.toString());
        }
        return projects;
    }

    StringList readLegacyProjects() {
        StringList projects;

        QSettings settings(COMPANY_NAME, EDITOR_NAME);
        settings.sync();
        if(settings.status() != QSettings::NoError) {
            aWarning() << "Unable to read the World Editor project history from settings.";
        }

        for(const QString &entry : settings.value(gProjects).toStringList()) {
            appendUnique(projects, TString(entry.toStdString()));
        }
        return projects;
    }

    bool writeRecentProjectsFile(const QString &path, const StringList &projects) {
        if(path.isEmpty()) {
            return false;
        }

        VariantList serializedProjects;
        for(const TString &project : projects) {
            serializedProjects.push_back(Variant(project));
        }
        const TString serialized = Json::save(Variant(serializedProjects), 0);
        const QByteArray data(serialized.data(), serialized.length());

        QSaveFile output(path);
        if(!output.open(QIODevice::WriteOnly)) {
            return false;
        }
        if(output.write(data) != data.size()) {
            output.cancelWriting();
            return false;
        }
        if(!output.commit()) {
            return false;
        }
        return true;
    }

    void writeLegacyProjects(const StringList &projects) {
        QStringList legacyProjects;
        for(const TString &project : projects) {
            legacyProjects << project.data();
        }

        QSettings settings(COMPANY_NAME, EDITOR_NAME);
        settings.setValue(gProjects, legacyProjects);
        settings.sync();
        if(settings.status() != QSettings::NoError) {
            aWarning() << "Unable to save the World Editor project history to settings.";
        }
    }
}

StringList ProjectModel::s_list;
bool ProjectModel::s_loaded = false;

ProjectModel::ProjectModel() :
        QAbstractListModel() {

    loadProjects();

    for(const TString &path : s_list) {
        TString icon(Url(path).absoluteDir() + "/cache/thumbnails/auto.png");

        QImage image(":/Images/icons/thunderlight.svg");
        if(File::exists(icon)) {
            image = QImage(icon.data());
        }
        image = image.scaledToWidth(64);

        m_iconCache[path] = image;
    }
}

int ProjectModel::rowCount(const QModelIndex &parent) const {
    if(parent.isValid()) {
        return 0;
    }
    return s_list.size();
}

QVariant ProjectModel::data(const QModelIndex &index, int role) const {
    if(!index.isValid()) {
        return QVariant();
    }

    TString path = *std::next(s_list.begin(), index.row());

    switch(role) {
        case Qt::DisplayRole: { return Url(path).baseName().data(); }
        case Qt::ToolTipRole:
        case Qt::EditRole: { return path.data(); }
        case Qt::DecorationRole: { return m_iconCache[path]; }
        case Qt::FontRole: {
            QFont font = QApplication::font("QTreeView");
            font.setBold(true);
            font.setPointSize(10);
            return font;
        }
        default: break;
    }
    return QVariant();
}

StringList removeDuplicatesManual(const StringList &original) {
    StringList unique;
    for(const TString &s : original) {
        bool found = false;
        for(const TString &us : unique) {
            if(s == us) {
                found = true;
                break;
            }
        }
        if(!found) {
            unique.push_back(s);
        }
    }
    return unique;
}

void ProjectModel::loadProjects() {
    if(s_loaded) {
        return;
    }
    s_loaded = true;

    const QString filePath = recentProjectsFilePath();

    StringList projects = readRecentProjectsFile(filePath);
    const StringList legacyProjects = readLegacyProjects();
    for(const TString &project : legacyProjects) {
        appendUnique(projects, project);
    }

    StringList availableProjects;
    for(const TString &project : projects) {
        if(File::exists(project)) {
            availableProjects.push_back(project);
        }
    }

    const bool projectsRemoved = (availableProjects.size() != projects.size());
    s_list = availableProjects;

    writeRecentProjectsFile(filePath, s_list);
    if(projectsRemoved) {
        // Keep the legacy settings in sync with the file when an unavailable project was dropped
        writeLegacyProjects(s_list);
    }
}

void ProjectModel::addProject(const TString &path) {
    if(path.isEmpty()) {
        return;
    }

    loadProjects();

    s_list.push_front(path);
    s_list = removeDuplicatesManual(s_list);

    writeRecentProjectsFile(recentProjectsFilePath(), s_list);
    writeLegacyProjects(s_list);
}

void ProjectModel::syncRecentProjects() {
    loadProjects();
}

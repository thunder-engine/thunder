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

#include <QApplication>
#include <QFont>

#include <url.h>
#include <file.h>
#include <editor/settings.h>

#include <algorithm>

const char *gProjects("launcher.projects");

namespace {
    void appendUnique(StringList &projects, const TString &path) {
        if(!path.isEmpty() && std::find(projects.begin(), projects.end(), path) == projects.end()) {
            projects.push_back(path);
        }
    }

    StringList readStoredProjects() {
        StringList projects;

        for(const QString &entry : Settings::qtValue(gProjects, QVariant()).toStringList()) {
            appendUnique(projects, TString(entry.toStdString()));
        }
        return projects;
    }

    void writeStoredProjects(const StringList &projects) {
        QStringList storedProjects;
        for(const TString &project : projects) {
            storedProjects << project.data();
        }

        Settings::setQtValue(gProjects, storedProjects);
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

    StringList projects = readStoredProjects();

    StringList availableProjects;
    for(const TString &project : projects) {
        if(File::exists(project)) {
            availableProjects.push_back(project);
        }
    }

    const bool projectsRemoved = (availableProjects.size() != projects.size());
    s_list = availableProjects;

    if(projectsRemoved) {
        writeStoredProjects(s_list);
    }
}

void ProjectModel::addProject(const TString &path) {
    if(path.isEmpty()) {
        return;
    }

    loadProjects();

    s_list.push_front(path);
    s_list = removeDuplicatesManual(s_list);

    writeStoredProjects(s_list);
}

void ProjectModel::syncRecentProjects() {
    loadProjects();
}

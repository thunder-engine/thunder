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
#ifndef CONSOLE_H
#define CONSOLE_H

#include <abstractitemmodel.h>
#include <components/widget.h>

#include <deque>

class ListView;

class ConsoleLogModel : public AbstractItemModel {
public:
    int rowCount(const ModelIndex &parent = ModelIndex()) const override;
    int columnCount(const ModelIndex &parent = ModelIndex()) const override;
    ModelIndex index(int row, int column, const ModelIndex &parent = ModelIndex()) const override;
    ModelIndex parent(const ModelIndex &index) const override;
    Variant data(const ModelIndex &index, int role = DisplayRole) const override;

    void addRecord(const TString &record);
    void clear();

private:
    std::deque<TString> m_records;
    bool m_truncated = false;
};

class Console : public Widget {
    A_OBJECT(Console, Widget, Editor)

    A_METHODS(
        A_SLOT(Console::onClear)
    )
    A_NOPROPERTIES()
    A_NOENUMS()

public:
    Console();
    void flush();

protected:
    void composeComponent() override;

private:
    void onClear();

private:
    ConsoleLogModel m_model;
    ListView *m_list;
};

#endif // CONSOLE_H

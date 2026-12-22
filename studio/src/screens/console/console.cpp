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
#include "console.h"

#include <components/button.h>
#include <components/frame.h>
#include <components/itemviewdelegate.h>
#include <components/label.h>
#include <components/layout.h>
#include <components/listview.h>
#include <components/scrollbar.h>
#include <font.h>

#include <log.h>

#include <algorithm>
#include <deque>
#include <mutex>
#include <string>

namespace {
    constexpr size_t kMaxConsoleRecords = 10000;

    struct LogRecord {
        Log::LogTypes type;
        TString text;
    };

    class ConsoleLogQueue : public LogHandler {
    public:
        static ConsoleLogQueue &instance() {
            static ConsoleLogQueue queue;
            return queue;
        }

        void setRecord(Log::LogTypes type, const char *record) override {
            std::lock_guard<std::mutex> lock(m_mutex);
            if(m_records.size() == kMaxConsoleRecords) {
                m_records.pop_front();
                ++m_droppedRecords;
            }
            m_records.push_back({type, record ? record : ""});
        }

        std::deque<LogRecord> takeRecords(size_t &droppedRecords) {
            std::lock_guard<std::mutex> lock(m_mutex);
            std::deque<LogRecord> records;
            records.swap(m_records);
            droppedRecords = m_droppedRecords;
            m_droppedRecords = 0;
            return records;
        }

        void clear() {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_records.clear();
            m_droppedRecords = 0;
        }

    private:
        ConsoleLogQueue() {
            Log::addHandler(this);
        }

        std::mutex m_mutex;
        std::deque<LogRecord> m_records;
        size_t m_droppedRecords = 0;
    };

    const char *logTypeName(Log::LogTypes type) {
        switch(type) {
            case Log::CRT: return "CRITICAL";
            case Log::ERR: return "ERROR";
            case Log::WRN: return "WARNING";
            case Log::INF: return "INFO";
            case Log::DBG: return "DEBUG";
        }
        return "UNKNOWN";
    }

    size_t nextCharacter(const std::string &text, size_t index) {
        const unsigned char lead = static_cast<unsigned char>(text[index]);
        size_t length = 1;
        if((lead & 0xE0) == 0xC0) {
            length = 2;
        } else if((lead & 0xF0) == 0xE0) {
            length = 3;
        } else if((lead & 0xF8) == 0xF0) {
            length = 4;
        }
        return std::min(index + length, text.size());
    }

    void addWrappedRecord(ConsoleLogModel &model, const TString &record,
                          Font *font, int fontSize, float maxWidth) {
        const std::string text = record.toStdString();
        const TString continuation("    ");
        size_t start = 0;
        bool firstLine = true;
        while(start < text.size()) {
            const TString prefix = firstLine ? TString() : continuation;
            size_t end = start;
            size_t lastWordBreak = start;
            while(end < text.size()) {
                const size_t next = nextCharacter(text, end);
                const TString candidate = prefix + TString(text.substr(start, next - start));
                if(font && font->textWidth(candidate, fontSize, 0) > maxWidth) {
                    break;
                }
                end = next;
                if(text[end - 1] == ' ' || text[end - 1] == '\t') {
                    lastWordBreak = end;
                }
            }

            if(end == start) {
                end = nextCharacter(text, start);
            } else if(end < text.size() && lastWordBreak > start) {
                end = lastWordBreak;
            }

            model.addRecord(prefix + TString(text.substr(start, end - start)));
            start = end;
            while(start < text.size() && (text[start] == ' ' || text[start] == '\t')) {
                ++start;
            }
            firstLine = false;
        }
    }
}

int ConsoleLogModel::rowCount(const ModelIndex &parentIndex) const {
    return parentIndex.isValid() ? 0 : static_cast<int>(m_records.size());
}

int ConsoleLogModel::columnCount(const ModelIndex &parentIndex) const {
    A_UNUSED(parentIndex);
    return 1;
}

ModelIndex ConsoleLogModel::index(int row, int column, const ModelIndex &parentIndex) const {
    if(parentIndex.isValid() || column != 0 || row < 0 || row >= rowCount()) {
        return ModelIndex();
    }
    return createIndex(row, column, 0);
}

ModelIndex ConsoleLogModel::parent(const ModelIndex &modelIndex) const {
    A_UNUSED(modelIndex);
    return ModelIndex();
}

Variant ConsoleLogModel::data(const ModelIndex &modelIndex, int role) const {
    if(role != DisplayRole || !modelIndex.isValid() ||
       modelIndex.row() < 0 || modelIndex.row() >= static_cast<int>(m_records.size())) {
        return Variant();
    }
    return Variant(m_records[modelIndex.row()]);
}

void ConsoleLogModel::addRecord(const TString &record) {
    if(m_records.size() >= kMaxConsoleRecords) {
        if(!m_truncated) {
            m_records.pop_front();
            m_records.push_front("[Console] Earlier messages were discarded.");
            m_truncated = true;
        }
        m_records.erase(m_records.begin() + 1);
    }
    m_records.push_back(record);
}

void ConsoleLogModel::clear() {
    m_records.clear();
    m_truncated = false;
}

Console::Console() :
        m_list(nullptr) {
    ConsoleLogQueue::instance();
    setIcon(Engine::loadResource<Sprite>(".editor/editor.png/Console"));
}

void Console::composeComponent() {
    Widget::composeComponent();

    setSize(Vector2(420.0f, 220.0f));
    setHorizontalPolicy(Widget::Expanding);
    setVerticalPolicy(Widget::Expanding);

    Layout *rootLayout = new Layout;
    rootLayout->setOrientation(Widget::Vertical);
    rootLayout->setSpacing(4);
    setLayout(rootLayout);

    Frame *toolbar = Widget::createWidget<Frame>("ConsoleToolbar", this);
    if(toolbar) {
        toolbar->setSize(Vector2(0.0f, 28.0f));
        toolbar->setHorizontalPolicy(Widget::Expanding);
        toolbar->setVerticalPolicy(Widget::Fixed);

        Layout *toolbarLayout = new Layout;
        toolbarLayout->setOrientation(Widget::Horizontal);
        toolbarLayout->setSpacing(4);
        toolbar->setLayout(toolbarLayout);
        rootLayout->addWidget(toolbar);

        Label *title = Widget::createWidget<Label>("ConsoleTitle", toolbar);
        if(title) {
            title->setText("Console");
            title->setHorizontalPolicy(Widget::Expanding);
            title->setVerticalPolicy(Widget::Fixed);
            title->setSize(Vector2(0.0f, 24.0f));
            toolbarLayout->addWidget(title);
        }

        Button *clearButton = Widget::createWidget<Button>("ConsoleClear", toolbar);
        if(clearButton) {
            clearButton->setText("Clear");
            clearButton->setHorizontalPolicy(Widget::Fixed);
            clearButton->setVerticalPolicy(Widget::Fixed);
            clearButton->setSize(Vector2(64.0f, 24.0f));
            toolbarLayout->addWidget(clearButton);
            connect(clearButton, _SIGNAL(clicked()), this, _SLOT(onClear()));
        }
    }

    m_list = Widget::createWidget<ListView>("ConsoleOutput", this);
    if(m_list) {
        m_list->setHorizontalPolicy(Widget::Expanding);
        m_list->setVerticalPolicy(Widget::Expanding);
        m_list->setRowHeight(20);
        m_list->setModel(&m_model);
        rootLayout->addWidget(m_list);
    } else {
        aError() << "Unable to create the Console output list.";
    }
}

void Console::flush() {
    size_t droppedRecords = 0;
    std::deque<LogRecord> records = ConsoleLogQueue::instance().takeRecords(droppedRecords);
    if(m_list && (!records.empty() || droppedRecords > 0)) {
        ScrollBar *scrollBar = m_list->verticalScrollBar();
        const bool followTail = !scrollBar || scrollBar->value() == scrollBar->maximum();
        ItemViewDelegate *delegate = m_list->delegate();
        Font *font = delegate ? delegate->font() : nullptr;
        const int fontSize = delegate ? delegate->fontSize() : 12;
        const float listWidth = m_list->size().x > 64.0f ? m_list->size().x : size().x;
        const float maxWidth = std::max(0.0f, listWidth - 24.0f);

        if(droppedRecords > 0) {
            addWrappedRecord(m_model,
                             TString("[Console] %1 messages were dropped while output was pending.")
                                     .arg(TString::number(static_cast<long long>(droppedRecords))),
                             font, fontSize, maxWidth);
        }

        for(const LogRecord &record : records) {
            const std::string text = record.text.toStdString();
            size_t start = 0;
            while(start < text.size()) {
                const size_t end = text.find_first_of("\r\n", start);
                const size_t length = end == std::string::npos ? text.size() - start : end - start;
                if(length > 0) {
                    TString line = TString("[") + logTypeName(record.type) + "] " +
                                   TString(text.substr(start, length));
                    addWrappedRecord(m_model, line, font, fontSize, maxWidth);
                }
                if(end == std::string::npos) {
                    break;
                }
                start = end + 1;
                if(text[end] == '\r' && start < text.size() && text[start] == '\n') {
                    ++start;
                }
            }
        }

        m_list->refresh();
        if(followTail && scrollBar) {
            scrollBar->setValue(scrollBar->maximum());
            m_list->refresh();
        }
    }

}

void Console::onClear() {
    ConsoleLogQueue::instance().clear();
    m_model.clear();
    if(m_list) {
        m_list->refresh();
    }
}

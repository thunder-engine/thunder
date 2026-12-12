/*
    This file is part of Thunder Next.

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

#include "analytics/profiler.h"
#include <mutex>

#ifdef PROFILING_ENABLED

typedef list<Profiler::CallPoint>             CallsList;
typedef unordered_map<thread::id, CallsList>  ThreadMap;
typedef unordered_map<const char *, uint32_t> StatsMap;

static ThreadMap m_threads;
static StatsMap  m_stats;
static std::mutex s_profilerMutex;

Profiler::Profiler(const char *name) {
    m_current.name = name;
    m_current.started = std::chrono::high_resolution_clock::now();
}

Profiler::~Profiler() {
    m_current.stoped = std::chrono::high_resolution_clock::now();
    std::lock_guard<std::mutex> lock(s_profilerMutex);
    m_threads[this_thread::get_id()].push_back(m_current);
}

uint32_t Profiler::stat(const char *name) {
    std::lock_guard<std::mutex> lock(s_profilerMutex);
    return m_stats[name];
}

void Profiler::statAdd(const char *name, uint32_t value) {
    std::lock_guard<std::mutex> lock(s_profilerMutex);
    m_stats[name] += value;
}

void Profiler::statReset(const char *name) {
    std::lock_guard<std::mutex> lock(s_profilerMutex);
    m_stats[name] = 0;
}

#endif

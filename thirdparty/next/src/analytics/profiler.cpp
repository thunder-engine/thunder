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

/*!
    \class Profiler
    \brief The Profiler class provides a profiling utility.
    \since Next 1.0
    \inmodule Analytics

    Profiler provides a simple profiling mechanism to measure
    the execution time of code blocks. It is only available when
    PROFILING_ENABLED is defined.
 */
/*!
    Constructs a profiler with the specified \a name.
    The profiler starts timing immediately.
 */
Profiler::Profiler(const char *name) {
    m_current.name = name;
    m_current.started = std::chrono::high_resolution_clock::now();
}

/*!
    Destroys the profiler and records the call point.
 */
Profiler::~Profiler() {
    m_current.stoped = std::chrono::high_resolution_clock::now();
    std::lock_guard<std::mutex> lock(s_profilerMutex);
    m_threads[this_thread::get_id()].push_back(m_current);
}

/*!
    Returns the statistic value for the specified \a name.
 */
uint32_t Profiler::stat(const char *name) {
    std::lock_guard<std::mutex> lock(s_profilerMutex);
    return m_stats[name];
}

/*!
    Adds the specified \a value to the statistic for the given \a name.
 */
void Profiler::statAdd(const char *name, uint32_t value) {
    std::lock_guard<std::mutex> lock(s_profilerMutex);
    m_stats[name] += value;
}

/*!
    Resets the statistic for the specified \a name to zero.
 */
void Profiler::statReset(const char *name) {
    std::lock_guard<std::mutex> lock(s_profilerMutex);
    m_stats[name] = 0;
}

#endif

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

#include "os/temporarydir.h"

#include <filesystem>
#include <system_error>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <sstream>

#include <standardpaths.h>

namespace {

namespace fs = std::filesystem;

/*!
    Converts a UTF-8 encoded string to a filesystem path.
*/
fs::path toPath(const std::string &utf8) {
    try {
#if defined(__cpp_lib_char8_t)
        return fs::path(std::u8string(utf8.begin(), utf8.end()));
#else
        return fs::u8path(utf8);
#endif
    } catch(const std::system_error &) {
        return fs::path();
    }
}

/*!
    Converts a UTF-8 encoded TString to a filesystem path.
*/
fs::path toPath(const TString &path) {
    return toPath(path.toStdString());
}

/*!
    Converts a filesystem path to a UTF-8 encoded TString with '/' separators.
*/
TString fromPath(const fs::path &path) {
#if defined(__cpp_lib_char8_t)
    const std::u8string utf8(path.generic_u8string());
    return TString(std::string(utf8.begin(), utf8.end()));
#else
    return TString(path.generic_u8string());
#endif
}

/*!
    Returns \a prefix without characters which are not allowed in file names.
*/
std::string sanitizedPrefix(const TString &prefix) {
    const TString trimmed(prefix.trimmed());
    std::string result(trimmed.toStdString());

    for(char &ch : result) {
        switch(ch) {
        case '/': case '\\': case ':': case '*': case '?':
        case '"': case '<': case '>': case '|': {
            ch = '_';
        } break;
        default: break;
        }
    }

    if(result.empty()) {
        result = "thunder";
    }

    return result;
}

/*!
    Returns the absolute representation of \a path when possible.
*/
fs::path absolutePath(const fs::path &path) {
    std::error_code error;
    fs::path result(fs::absolute(path, error));
    return (error || result.empty()) ? path : result;
}

/*!
    Returns a suffix which makes a directory name unique within the process.
*/
std::string uniqueSuffix() {
    const uint64_t tick = static_cast<uint64_t>(std::chrono::high_resolution_clock::now().time_since_epoch().count());
    std::ostringstream stream;
    stream << std::hex << tick;

    return stream.str();
}

} // namespace

/*!
    \class TemporaryDir
    \brief Helper class to create a unique temporary directory.
    \since Next 1.0
    \inmodule OS

    `TemporaryDir` creates a unique directory in the system temporary location
    resolved by the `StandardPaths` class with the `TempLocation` type and
    removes it with all its contents on destruction. The directory name is
    formed from an optional prefix and a unique suffix; an empty prefix is
    replaced with `thunder`.

    An explicit base path can be provided for environments where the system
    temporary location is not writable, for example inside a sandbox.

    The class does not depend on Qt or on an event loop, so it can be used by
    console tools as well. Use isValid() to check that the directory was
    created successfully, path() to get its absolute path and errorString()
    to get the reason of a failure.
*/

/*!
    Creates a temporary directory with the name based on \a prefix.

    By default the directory is created in
    `StandardPaths::writableLocation(StandardPaths::TempLocation)`.
    If \a basePath is not empty then it is used as the location instead.
*/
TemporaryDir::TemporaryDir(const TString &prefix, const TString &basePath) :
        m_valid(false),
        m_autoRemove(true) {

    const TString location(basePath.isEmpty() ?
                StandardPaths::writableLocation(StandardPaths::TempLocation) :
                basePath);
    const fs::path base(toPath(location));
    if(base.empty()) {
        m_error = "temporary location is not available";
        return;
    }

    std::error_code error;
    fs::create_directories(base, error);
    if(error) {
        m_error = TString("can't create ") + location + ": " + error.message();
        return;
    }

    const std::string name(sanitizedPrefix(prefix));
    std::string lastError;

    const fs::path relative(toPath(name + "-" + uniqueSuffix()));
    fs::path candidate(base / relative);

    error.clear();
    if(fs::create_directory(candidate, error) && !error) {
        m_path = fromPath(absolutePath(candidate));
        m_error.clear();
        m_valid = true;
        return;
    }

    if(error) {
        m_error = TString("can't create a directory in ") + location + ": " + error.message();
    }
}

/*!
    Removes the temporary directory with all its contents if auto removal is enabled.
*/
TemporaryDir::~TemporaryDir() {
    if(m_autoRemove) {
        remove();
    }
}

/*!
    Returns true if the directory was created successfully; otherwise returns false.
*/
bool TemporaryDir::isValid() const {
    return m_valid;
}

/*!
    Returns the path of the temporary directory or an empty string if the directory is not valid.
    Path separators are always '/'.
*/
TString TemporaryDir::path() const {
    return m_path;
}

/*!
    Returns a human readable description of the reason why the directory was not created
    or an empty string if the directory is valid.
*/
TString TemporaryDir::errorString() const {
    return m_error;
}

/*!
    Removes the directory with all its contents and returns true on success.
    After a successful removal the directory becomes invalid.
*/
bool TemporaryDir::remove() {
    if(!m_valid) {
        return false;
    }

    std::error_code error;
    fs::remove_all(toPath(m_path), error);
    if(error) {
        return false;
    }

    m_path.clear();
    m_valid = false;

    return true;
}

/*!
    Returns true if the directory is removed automatically on destruction; otherwise returns false.
*/
bool TemporaryDir::autoRemove() const {
    return m_autoRemove;
}

/*!
    Sets whether the directory should be removed automatically on destruction to \a enabled.
*/
void TemporaryDir::setAutoRemove(bool enabled) {
    m_autoRemove = enabled;
}

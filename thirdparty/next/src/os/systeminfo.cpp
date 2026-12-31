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

#include "os/systeminfo.h"

#include <fstream>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <sys/sysctl.h>
#include <sys/utsname.h>
#else
#include <sys/utsname.h>
#endif

namespace {

#ifdef _WIN32
bool queryWindowsVersion(OSVERSIONINFOW &version) {
    version = {};
    version.dwOSVersionInfoSize = sizeof(version);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if(!ntdll) {
        return false;
    }

    using RtlGetVersionFunction = LONG (WINAPI *)(OSVERSIONINFOW *);
    RtlGetVersionFunction getVersion = reinterpret_cast<RtlGetVersionFunction>(
                GetProcAddress(ntdll, "RtlGetVersion"));
    if(!getVersion || getVersion(&version) != 0) {
        return false;
    }
    return true;
}
#endif

} // namespace

/*!
    \class SystemInfo
    \brief The SystemInfo class provides system information.
    \since Next 1.0
    \inmodule OS

    SystemInfo provides static methods to query information about
    the operating system and CPU architecture.
 */
/*!
    Returns the CPU architecture of the build target.
 */
TString SystemInfo::buildCpuArchitecture() {
#if defined(_M_X64) || defined(__x86_64__)
    return TString("x86_64");
#elif defined(_M_IX86) || defined(__i386__)
    return TString("x86");
#elif defined(_M_ARM64) || defined(__aarch64__)
    return TString("arm64");
#elif defined(_M_ARM) || defined(__arm__)
    return TString("arm");
#elif defined(__powerpc64__)
    return TString("ppc64");
#else
    return TString("Unknown");
#endif
}

/*!
    Returns the name of the operating system.
 */
TString SystemInfo::operatingSystemName() {
#ifdef _WIN32
    OSVERSIONINFOW version = {};
    if(!queryWindowsVersion(version)) {
        return TString("Windows");
    }
    if(version.dwMajorVersion == 10) {
        return TString(version.dwBuildNumber >= 22000 ? "Windows 11" : "Windows 10");
    }
    if(version.dwMajorVersion == 6 && version.dwMinorVersion == 3) {
        return TString("Windows 8.1");
    }
    if(version.dwMajorVersion == 6 && version.dwMinorVersion == 2) {
        return TString("Windows 8");
    }
    if(version.dwMajorVersion == 6 && version.dwMinorVersion == 1) {
        return TString("Windows 7");
    }
    return TString("Windows");
#elif defined(__APPLE__)
    size_t size = 0;
    if(sysctlbyname("kern.osproductversion", nullptr, &size, nullptr, 0) == 0 && size > 1) {
        std::string version(size, '\0');
        if(sysctlbyname("kern.osproductversion", &version[0], &size, nullptr, 0) == 0) {
            version.resize(size - 1);
            return TString("macOS " + version);
        }
    }
    return TString("macOS");
#elif defined(__linux__)
    std::ifstream osRelease("/etc/os-release");
    std::string line;
    const std::string prefix("PRETTY_NAME=");
    while(std::getline(osRelease, line)) {
        if(line.compare(0, prefix.size(), prefix) == 0) {
            std::string name = line.substr(prefix.size());
            if(name.size() >= 2 && name.front() == '"' && name.back() == '"') {
                name = name.substr(1, name.size() - 2);
            }
            return TString(name);
        }
    }
    return TString("Linux");
#else
    struct utsname info = {};
    return uname(&info) == 0 ? TString(info.sysname) : TString("Unknown");
#endif
}

/*!
    Returns the CPU architecture of the current system.
 */
TString SystemInfo::cpuArchitecture() {
#ifdef _WIN32
    SYSTEM_INFO info = {};
    GetNativeSystemInfo(&info);
    switch(info.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_AMD64: return TString("x86_64");
        case PROCESSOR_ARCHITECTURE_INTEL: return TString("x86");
#ifdef PROCESSOR_ARCHITECTURE_ARM64
        case PROCESSOR_ARCHITECTURE_ARM64: return TString("arm64");
#endif
        case PROCESSOR_ARCHITECTURE_ARM: return TString("arm");
        default: return TString("Unknown");
    }
#else
    struct utsname info = {};
    return uname(&info) == 0 ? TString(info.machine) : TString("Unknown");
#endif
}

/*!
    Returns the kernel version of the current system.
 */
TString SystemInfo::kernelVersion() {
#ifdef _WIN32
    OSVERSIONINFOW version = {};
    if(!queryWindowsVersion(version)) {
        return TString("Unknown");
    }
    std::ostringstream result;
    result << version.dwMajorVersion << "." << version.dwMinorVersion << "."
           << version.dwBuildNumber;
    return TString(result.str());
#else
    struct utsname info = {};
    return uname(&info) == 0 ? TString(info.release) : TString("Unknown");
#endif
}

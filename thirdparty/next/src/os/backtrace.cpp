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

#include "os/backtrace.h"

#include "log.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")
#elif __APPLE__
#include <execinfo.h>
#include <cxxabi.h>
#include <unistd.h>
#include <signal.h>
#else
#include <execinfo.h>
#include <cxxabi.h>
#include <unistd.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#endif

#define MAX_DEPTH 64

#ifdef _WIN32
LONG WINAPI exceptionHandler(EXCEPTION_POINTERS *exceptionInfo) {
    DWORD code = exceptionInfo->ExceptionRecord->ExceptionCode;
    const char *exceptionName;

    switch (code) {
        case EXCEPTION_ACCESS_VIOLATION: exceptionName = "Access Violation"; break;
        case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: exceptionName = "Array Bounds Exceeded"; break;
        case EXCEPTION_INT_DIVIDE_BY_ZERO: exceptionName = "Integer Division by Zero"; break;
        case EXCEPTION_STACK_OVERFLOW: exceptionName = "Stack Overflow"; break;
        default: exceptionName = "Unknown Exception"; break;
    }

    aCritical() << "====================================";
    aCritical() << "Program crashed with" << exceptionName << "(code " << (int)code << ")";
    aCritical() << "BackTrace:";
    int index = 0;
    for(auto &it : Backtrace::getBacktrace(3)) {
        aCritical() << index << ":" << it;
        ++index;
    }
    aCritical() << "====================================";

    return EXCEPTION_EXECUTE_HANDLER;
}
#else
void signalHandler(int sig) {
    // Use write() directly for signal-safe output
    const char *signalName;
    switch(sig) {
        case SIGSEGV: signalName = "SIGSEGV (Segmentation Fault)"; break;
        case SIGABRT: signalName = "SIGABRT (Abort)"; break;
        case SIGFPE:  signalName = "SIGFPE (Floating Point Exception)"; break;
        case SIGILL:  signalName = "SIGILL (Illegal Instruction)"; break;
        default:      signalName = "Unknown Signal"; break;
    }

    // Signal-safe output using write()
    const char *msg1 = "====================================\n";
    const char *msg2 = "Program crashed with ";
    const char *msg3 = " (signal ";
    const char *msg4 = ")\nBackTrace:\n";
    const char *msg5 = "====================================\n";

    write(STDERR_FILENO, msg1, strlen(msg1));
    write(STDERR_FILENO, msg2, strlen(msg2));
    write(STDERR_FILENO, signalName, strlen(signalName));
    write(STDERR_FILENO, msg3, strlen(msg3));

    // Write signal number
    char sigBuf[16];
    int len = snprintf(sigBuf, sizeof(sigBuf), "%d", sig);
    write(STDERR_FILENO, sigBuf, len);

    write(STDERR_FILENO, msg4, strlen(msg4));

    // Note: Backtrace::getBacktrace() is not signal-safe, so we skip it here
    // In a production environment, consider using a signal-safe backtrace library

    write(STDERR_FILENO, msg5, strlen(msg5));

    signal(sig, SIG_DFL);
    raise(sig);
}
#endif

/*!
    \class Backtrace
    \brief Utilities for capturing and reporting native backtraces.
    \since Next 1.0
    \inmodule OS

    `Backtrace` provides a small set of helpers to install a crash handler
    that logs a stack backtrace on fatal signals/exceptions and to obtain
    a programmatic backtrace for diagnostic purposes.
*/

/*!
    Install platform-specific crash handlers that log backtraces.

    After calling this function, unhandled exceptions or fatal signals
    (such as SIGSEGV) will be intercepted and a human-readable backtrace
    will be written to the application log.
*/
void Backtrace::installCrashHandler() {
#ifdef _WIN32
    SetUnhandledExceptionFilter(exceptionHandler);
#else
    signal(SIGSEGV, signalHandler);
    signal(SIGABRT, signalHandler);
    signal(SIGFPE, signalHandler);
    signal(SIGILL, signalHandler);
#endif
}


/*!
    Install crash handlers that log a backtrace on fatal errors.

    Capture a stack backtrace as a list of human-readable frames.

    The \a skipFrames parameter omits the specified number of initial
    frames (useful to remove the getBacktrace() call itself and the
    crash handler frames). Returns a `StringList` of frame descriptions.
*/

#ifdef _WIN32
StringList Backtrace::getBacktrace(uint32_t skipFrames) {
    StringList result;

    static bool initialized = false;
    if (!initialized) {
        HANDLE process = GetCurrentProcess();
        SymInitialize(process, NULL, TRUE);
        initialized = true;
    }

    HANDLE process = GetCurrentProcess();
    void *stack[MAX_DEPTH];

    WORD frames = CaptureStackBackTrace(skipFrames, MAX_DEPTH, stack, NULL);

    for(WORD i = 0; i < frames; ++i) {
        SYMBOL_INFO* symbol = (SYMBOL_INFO*)calloc(sizeof(SYMBOL_INFO) + 256 * sizeof(char), 1);
        symbol->MaxNameLen = 255;
        symbol->SizeOfStruct = sizeof(SYMBOL_INFO);

        DWORD64 address = (DWORD64)stack[i];

        if(SymFromAddr(process, address, 0, symbol)) {
            std::string frameStr = symbol->Name;

            // Add offset
            IMAGEHLP_MODULE64 module_info = { sizeof(IMAGEHLP_MODULE64) };
            if (SymGetModuleInfo64(process, address, &module_info)) {
                DWORD64 offset = address - module_info.BaseOfImage;
                frameStr += " + 0x" + std::to_string(offset);
            }

            result.push_back(frameStr);
        } else {
            result.push_back("[unknown]");
        }

        free(symbol);
    }

    return result;
}
#elif __APPLE__
StringList Backtrace::getBacktrace(uint32_t skipFrames) {
    StringList result;
    void *buffer[MAX_DEPTH];

    int frames = backtrace(buffer, MAX_DEPTH);
    char **symbols = backtrace_symbols(buffer, frames);

    if(!symbols) {
        return result;
    }

    for(int i = skipFrames; i < frames; ++i) {
        std::string frame = symbols[i];

        size_t start = frame.find(' ');
        if(start != std::string::npos) {
            size_t end = frame.find('+', start);
            if (end != std::string::npos) {
                std::string funcName = frame.substr(start + 1, end - start - 1);
                int status = 0;
                std::unique_ptr<char, void(*)(void*)> demangled(
                    abi::__cxa_demangle(funcName.c_str(), nullptr, nullptr, &status),
                    std::free
                    );
                if (status == 0 && demangled) {
                    frame.replace(start + 1, funcName.length(), demangled.get());
                }
            }
        }

        result.push_back(frame);
    }

    free(symbols);
    return result;
}
#else
StringList Backtrace::getBacktrace(uint32_t skipFrames) {
    StringList result;
    void *buffer[MAX_DEPTH];

    int frames = backtrace(buffer, MAX_DEPTH);
    char **symbols = backtrace_symbols(buffer, frames);

    if(!symbols) {
        return result;
    }

    for(int i = skipFrames; i < frames; ++i) {
        std::string frame;

        char *mangledName = nullptr;
        char *offsetBegin = nullptr;
        char *offsetEnd = nullptr;

        for(char *p = symbols[i]; *p; ++p) {
            if (*p == '(') {
                mangledName = p + 1;
            } else if (*p == '+') {
                offsetBegin = p;
            } else if (*p == ')') {
                offsetEnd = p;
                break;
            }
        }

        if(mangledName && offsetBegin && offsetEnd) {
            *offsetBegin = '\0';
            *offsetEnd = '\0';

            int status = 0;
            std::unique_ptr<char, void(*)(void*)> demangled(
                abi::__cxa_demangle(mangledName, nullptr, nullptr, &status),
                std::free
                );

            if(status == 0 && demangled) {
                frame = demangled.get();
            } else {
                frame = mangledName;
            }

            frame += offsetBegin;
        } else {
            frame = symbols[i];
        }

        result.push_back(frame);
    }

    free(symbols);
    return result;
}
#endif

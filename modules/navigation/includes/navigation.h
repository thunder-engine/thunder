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
#ifndef NAVIGATION_H
#define NAVIGATION_H

#include <module.h>

#if defined(SHARED_DEFINE) && defined(_WIN32)
    #ifdef NAVIGATION_LIBRARY
        #define NAVIGATION_EXPORT __declspec(dllexport)
    #else
        #define NAVIGATION_EXPORT __declspec(dllimport)
    #endif
#else
    #define NAVIGATION_EXPORT
#endif

class LegacyEditorGadget;
class EditorGadget;

class Navigation : public Module {
public:
    Navigation(Engine *engine);
    ~Navigation();

    const char *metaInfo() const override;

    void *getObject(const char *name) override;

protected:
    System *m_system;
    LegacyEditorGadget *m_panel;
    EditorGadget *m_gadget;

};
#ifdef SHARED_DEFINE
extern "C" {
    MODULE_EXPORT Module *moduleCreate(Engine *engine);
}
#endif
#endif // NAVIGATION_H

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

#ifndef TRANSLUCENT_H
#define TRANSLUCENT_H

#include "pipelinetask.h"

class RenderTarget;

class Translucent : public PipelineTask {
    A_OBJECT(Translucent, PipelineTask, Pipeline)

public:
    Translucent();
    ~Translucent();

private:
    void exec() override;

    void analyze(World *world) override;

    void setInput(int index, Texture *texture) override;

private:
    Renderable::GroupList m_translucent;

    RenderTarget *m_translucentPass;

};

#endif // TRANSLUCENT_H

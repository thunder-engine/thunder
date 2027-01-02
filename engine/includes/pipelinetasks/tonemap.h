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

#ifndef TONEMAP_H
#define TONEMAP_H

#include "pipelinetask.h"

class RenderTarget;
class MaterialInstance;

class Tonemap : public PipelineTask {
    A_OBJECT(Tonemap, PipelineTask, Pipeline)

public:
    Tonemap();
    ~Tonemap();

private:
    void exec() override;
    void resize(int32_t width, int32_t height) override;

    void setInput(int index, Texture *texture) override;

private:
    Texture *m_resultTexture;
    Texture *m_defaultLutTexture;
    Texture *m_lutTexture;

    RenderTarget *m_resultTarget;

    MaterialInstance *m_resultMaterial;

};

#endif // TONEMAP_H

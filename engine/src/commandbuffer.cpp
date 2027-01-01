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

#include "commandbuffer.h"

#include "components/camera.h"
#include "components/transform.h"
#include "timer.h"

#include <algorithm>

/*!
    \class CommandBuffer
    \brief Represents a command buffer used in a graphics rendering pipeline.
    \inmodule Engine

    The CommandBuffer class represents a command buffer used in a graphics rendering pipeline.
    It provides methods for issuing rendering commands, setting global parameters, and managing textures.
*/

CommandBuffer::CommandBuffer() :
        m_viewportRect(0.0f),
        m_target(nullptr),
        m_context(nullptr) {
    uint32_t size = Texture::maxTextureSize();
    m_global.params.x = 1.0f / (float)size;
}

void CommandBuffer::begin() {
    m_global.params.y = Timer::time();
    m_global.params.z = Timer::deltaTime();
    m_global.params.w = 0.0f;
}
/*!
    Returns pipeline context associated with this CommandBuffer.
*/
PipelineContext *CommandBuffer::context() {
    return m_context;
}
/*!
    Sets pipeline \a context associated with this CommandBuffer.
*/
void CommandBuffer::setPipelineContext(PipelineContext *context) {
    m_context = context;
}
/*!
    Dispatches a compute \a shader with the specified workgroup dimensions.
    Parameters \a groupsX, \a groupsY and \a groupsZ alows to specify a size of workgroup in each demension.
*/
void CommandBuffer::dispatchCompute(ComputeInstance &shader, int32_t groupsX, int32_t groupsY, int32_t groupsZ) {
    A_UNUSED(shader);
    A_UNUSED(groupsX);
    A_UNUSED(groupsY);
    A_UNUSED(groupsZ);
}
/*!
    Draws a \a mesh with the specified \a sub mesh index with assigned material \a instance, and rendering \a layer.
*/
void CommandBuffer::drawMesh(Mesh *mesh, uint32_t sub, uint32_t layer, MaterialInstance &instance) {
    A_UNUSED(mesh);
    A_UNUSED(sub);
    A_UNUSED(layer);
    A_UNUSED(instance);
}
/*!
    \fn RenderTarget *renderTarget()
    Returns render target for subsequent rendering commands.
*/
RenderTarget *CommandBuffer::renderTarget() {
    return m_target;
}
/*!
    Sets the render \a target for subsequent rendering commands.
    Parameter \a level specifies the Mipmap level.
*/
void CommandBuffer::setRenderTarget(RenderTarget *target, uint32_t level) {
    A_UNUSED(level);

    m_target = target;
}
/*!
    Sets the \a view and \a projection matrices.
*/
void CommandBuffer::setViewProjection(const Matrix4 &view, const Matrix4 &projection) {
    m_global.view = view;
    m_global.projection = projection;

    setViewProjection(projection * view);
}
/*!
    Sets the \a viewProjection matrix.
*/
void CommandBuffer::setViewProjection(const Matrix4 &viewProjection) {
    m_global.cameraWorldToScreen = viewProjection;
}
/*!
    Begins a debug marker with the specified \a name.
*/
void CommandBuffer::beginDebugMarker(const TString &name) {
    A_UNUSED(name);
}
/*!
    Ends the current debug marker.
*/
void CommandBuffer::endDebugMarker() {

}
/*!
    Filps the result of rendering.
    \note This is RHI specific function for Vulkan.
*/
void CommandBuffer::flipResult() {

}
/*!
    Sets the viewport dimensions.
    Parameters \a x and \a y represents viewport coordinates.
    Parameters \a width and \a height viewport dimensions.
*/
void CommandBuffer::setViewport(int32_t x, int32_t y, int32_t width, int32_t height) {
    m_viewportRect = Vector4(static_cast<float>(x), static_cast<float>(y),
                             static_cast<float>(width), static_cast<float>(height));
    m_global.cameraParams.z = 1.0f / (float)width;
    m_global.cameraParams.w = 1.0f / (float)height;
}
/*!
    Returns the current viewport rectangle.
*/
Vector4 CommandBuffer::viewport() const {
    return m_viewportRect;
}
/*!
    Sets the \a camera specific global variables.
    This function sets up view, projection and clipping planes global shader variables.
*/
void CommandBuffer::setCameraProperties(Camera *camera) {
    Transform *t = camera->transform();

    m_global.cameraPosition = t->worldPosition();
    m_global.cameraParams.x = camera->nearPlane();
    m_global.cameraParams.y = camera->farPlane();

    setViewProjection(camera->viewMatrix(), camera->projectionMatrix());
}
/*!
    Enables scissor testing with the specified parameters.
    Parameters \a x and \a y represents scissor coordinates.
    Parameters \a width and \a height scissor dimensions.
*/
void CommandBuffer::enableScissor(int32_t x, int32_t y, int32_t width, int32_t height) {
    ScissorRect rect{x, y, width, height};

    if(!m_scissorStack.empty()) {
        const ScissorRect &parent = m_scissorStack.top();

        int32_t left = std::max(rect.x, parent.x);
        int32_t bottom = std::max(rect.y, parent.y);
        int32_t right = std::min(rect.x + rect.width, parent.x + parent.width);
        int32_t top = std::min(rect.y + rect.height, parent.y + parent.height);

        rect.x = left;
        rect.y = bottom;
        rect.width = std::max(0, right - left);
        rect.height = std::max(0, top - bottom);
    }

    m_scissorStack.push(rect);
}
/*!
    Disables scissor testing.
*/
void CommandBuffer::disableScissor() {
    if(!m_scissorStack.empty()) {
        m_scissorStack.pop();
    }
}
/*!
    Starts an isolated scissor scope.
*/
void CommandBuffer::beginScissorScope() {
    m_scissorScopes.push_back(m_scissorStack);
    m_scissorStack = std::stack<ScissorRect>();
    applyScissorState();
}
/*!
    Restores the scissor state saved by the matching beginScissorScope call.
*/
void CommandBuffer::endScissorScope() {
    if(m_scissorScopes.empty()) {
        return;
    }

    m_scissorStack = m_scissorScopes.back();
    m_scissorScopes.pop_back();
    applyScissorState();
}
/*!
    Applies the current scissor state to the rendering backend.
*/
void CommandBuffer::applyScissorState() {
}

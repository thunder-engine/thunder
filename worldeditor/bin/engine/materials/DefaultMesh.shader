<?xml version="1.0"?>
<shader version="15">
    <properties />
    <fragment><![CDATA[
#version 450 core

#pragma flags

layout(location = 0) in vec4 _vertex;
layout(location = 1) in vec2 _uv0;
layout(location = 2) in vec4 _color;
layout(location = 3) in vec3 _n;
layout(location = 4) in vec3 _t;
layout(location = 5) in vec3 _b;

layout(location = 6) flat in vec4 _objectId;
layout(location = 7) flat in int _instanceOffset;

layout(location = 0) out vec4 gbuffer0;
#ifndef VISIBILITY_BUFFER
    layout(location = 1) out vec4 gbuffer1;
    layout(location = 2) out vec4 gbuffer2;
    layout(location = 3) out vec4 gbuffer3;
#endif

#include "ShaderLayout.h"

void main() {
#ifdef VISIBILITY_BUFFER
    gbuffer0 = _objectId;
#else
    vec3 emissive = vec3(0.0f);
    vec3 albedo = vec3(1.0f) * _color.xyz;
    float roughness = 0.9f;
    float metallic = 0.0f;
    float model = 0.333f;

    gbuffer0 = vec4(emissive, 0.0f);
    gbuffer1 = vec4(_n * 0.5f + 0.5f, model);
    gbuffer2 = vec4(albedo, model);
    gbuffer3 = vec4(roughness, 0.0f, metallic, 1.0f);
#endif
}
]]></fragment>
    <pass vertexVariants="Skinned,Particle" type="Surface" twoSided="false" lightModel="Lit">
        <depth comp="Less" write="true" test="true" />
    </pass>
</shader>

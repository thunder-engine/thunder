<?xml version="1.0"?>
<shader version="15">
    <properties>
        <property name="threshold" type="float" />
        <property name="rgbMap" binding="0" type="texture2d" target="true" />
    </properties>
    <fragment><![CDATA[
#version 450 core

#pragma flags

const int _instanceOffset = 0;

#include "ShaderLayout.h"
#include "Functions.h"

layout(binding = UNIFORM) uniform sampler2D rgbMap;

layout(location = 0) in vec4 _vertex;
layout(location = 1) in vec2 _uv0;
layout(location = 2) in vec4 _color;

layout(location = 0) out vec4 rgb;

void main(void) {
#pragma instance

    vec4 color = texture(rgbMap, _uv0);
    float luminance = luminanceApprox(color.xyz);

    rgb = color * clamp(luminance - threshold, 0.0f, 1.0f);
}
]]></fragment>
    <pass vertexVariants="" type="PostProcess" twoSided="true" lightModel="Unlit" />
</shader>

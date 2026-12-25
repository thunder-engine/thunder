<?xml version="1.0"?>
<shader version="15">
    <properties>
        <property name="mainColor" type="vec4" />
        <property name="gridColor" type="vec4" />
        <property name="scale" type="float" />
        <property name="gridOffset" type="vec2" />
        <property name="width" type="float" />
        <property name="orientation" type="int" />
        <property name="ortho" type="int" />
        <property name="yOnly" type="int" />
        <property name="gridMode" type="int" />
    </properties>
    <fragment><![CDATA[
#version 450 core

#pragma flags

layout(location = 0) in vec4 _vertex;
layout(location = 1) in vec4 _color;

layout(location = 2) flat in int _instanceOffset;
layout(location = 3) flat in mat4 _screenToWorld;

layout(location = 0) out vec4 rgb;

#include "ShaderLayout.h"

const int subItems = 10;

const vec3 red = vec3(0.62f, 0.23f, 0.3f);
const vec3 green = vec3(0.4f, 0.55f, 0.14f);
const vec3 blue = vec3(0.22f, 0.4f, 0.6f);

const int XZ = 0;
const int XY = 1;
const int ZY = 2;

float lineCoverage(float coordinate, float spacing, float lineWidth) {
    float distanceToLine = abs(mod(coordinate + spacing * 0.5f, spacing) - spacing * 0.5f);
    float pixelWidth = max(fwidth(coordinate), 0.000001f);

    return clamp(0.5f + (lineWidth * 0.5f - distanceToLine) / pixelWidth, 0.0f, 1.0f);
}

float dotCoverage(vec2 coordinate, float spacing, float radius) {
    vec2 nearest = mod(coordinate + spacing * 0.5f, spacing) - spacing * 0.5f;
    float distanceToDot = length(nearest);
    float pixelWidth = max(fwidth(distanceToDot), 0.000001f);

    return clamp(0.5f + (radius - distanceToDot) / pixelWidth, 0.0f, 1.0f);
}

void main() {
#pragma instance

    float lineWidth = width;

    vec4 vertex = _vertex;
 #ifdef METAL
    vertex.y = -vertex.y;
#endif
    vec4 world = _screenToWorld * vertex;
    world.xyz /= world.w;

    vec2 offset = world.xz;
    vec3 xColor = blue;
    vec3 yColor = red;

    if(orientation == XY) {
        offset = world.xy;
        xColor = green;
    } else if(orientation == ZY) {
        offset = world.zy;
        xColor = green;
        yColor = blue;
    }

    offset += gridOffset;

    float clusterSpacing = scale * subItems;
    float cellCoverage;
    float clusterCoverage;
    if(gridMode == 1) {
        cellCoverage = dotCoverage(offset, scale, lineWidth * 0.6f);
        clusterCoverage = dotCoverage(offset, clusterSpacing, lineWidth);
    } else {
        cellCoverage = lineCoverage(offset.x, scale, lineWidth);
        clusterCoverage = lineCoverage(offset.x, clusterSpacing, lineWidth);
        if(yOnly == 0) {
            cellCoverage = max(cellCoverage, lineCoverage(offset.y, scale, lineWidth));
            clusterCoverage = max(clusterCoverage, lineCoverage(offset.y, clusterSpacing, lineWidth));
        }
    }

    if(cellCoverage > 0.0f) {
        float fog = mainColor.w;
        if(ortho == 0) {
            float pos = vertex.z / vertex.w;
            fog = clamp(mainColor.w * 100.0f * (1.0f - pos), 0.0f, 1.0f);
        }

        vec3 color = mainColor.xyz;
        float axisXCoverage = clamp(0.5f + (lineWidth * 0.5f - abs(offset.x)) /
                                   max(fwidth(offset.x), 0.000001f), 0.0f, 1.0f);
        float axisYCoverage = clamp(0.5f + (lineWidth * 0.5f - abs(offset.y)) /
                                   max(fwidth(offset.y), 0.000001f), 0.0f, 1.0f);
        if(axisXCoverage > 0.0f) {
            color = xColor;
        }
        if(yOnly == 0 && axisYCoverage > 0.0f) {
            color = yColor;
        }

        float majorAlpha = gridColor.w * clusterCoverage;
        float minorAlpha = 0.4f * (1.0f - clusterCoverage);
        rgb = vec4(color, fog * cellCoverage * (majorAlpha + minorAlpha));
    } else {
        discard;
    }
}
]]></fragment>
    <vertex><![CDATA[
#version 450 core

#pragma flags

layout(location = 0) in vec3 vertex;
layout(location = 1) in vec4 color;

layout(location = 0) out vec4 _vertex;
layout(location = 1) out vec4 _color;

layout(location = 2) flat out int _instanceOffset;
layout(location = 3) flat out mat4 _screenToWorld;

#include "ShaderLayout.h"

void main(void) {
#pragma offset

    _vertex = cameraWorldToScreen() * modelMatrix() * vec4(vertex, 1.0);
    _screenToWorld = cameraScreenToWorld();
#ifdef METAL
    _vertex.y = -_vertex.y;
#endif
    _color = color;
    gl_Position = _vertex;
}
]]></vertex>
    <pass vertexVariants="Skinned,Particle" type="Surface" twoSided="true" lightModel="Unlit">
        <blend op="Add" dst="OneMinusSourceAlpha" src="SourceAlpha" />
        <depth comp="Less" write="false" test="true" />
    </pass>
</shader>

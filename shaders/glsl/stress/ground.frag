#version 450

// The stress sample's ground, no shadowing.

layout (binding = 2) uniform sampler2D samplerColor;

layout (location = 0) in vec2 inUV;
layout (location = 1) in vec4 inShadowCoord;
layout (location = 2) in vec3 inWorldPos;

layout (location = 0) out vec4 outFragColor;

void main()
{
	outFragColor = texture(samplerColor, inUV);
}

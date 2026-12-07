#version 450

// The stress sample's ground disc.

layout (location = 0) in vec4 inPos;
layout (location = 1) in vec3 inNormal;
layout (location = 2) in vec2 inUV;
layout (location = 3) in vec3 inColor;

layout (binding = 0) uniform UBO
{
	mat4 projection;
	mat4 view;
	mat4 lightSpace;
	mat4 depthMVP;
	vec4 lightPos;
	float locSpeed;
	float globSpeed;
} ubo;

layout (location = 0) out vec2 outUV;
layout (location = 1) out vec4 outShadowCoord;
layout (location = 2) out vec3 outWorldPos;

void main()
{
	vec3 world = inPos.xyz;

	outUV = inUV * 32.0;
	outShadowCoord = ubo.lightSpace * vec4(world, 1.0);
	outWorldPos = world;

	gl_Position = ubo.projection * ubo.view * vec4(world, 1.0);
}

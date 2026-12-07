#version 450

// The stress sample's skysphere background.

layout (location = 0) in vec4 inPos;
layout (location = 2) in vec2 inUV;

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

void main()
{
	outUV = inUV;
	// The sky is always at the centre: only the view's rotation moves it
	gl_Position = ubo.projection * mat4(mat3(ubo.view)) * vec4(inPos.xyz, 1.0);
}

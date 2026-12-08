#version 450

// The stress sample's shadow map pass: the plants seen from the light, with
// the same per-instance spin the scene shader applies.

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec3 inNormal;
layout (location = 2) in vec2 inUV;
layout (location = 3) in vec3 inColor;

layout (location = 4) in vec3 instancePos;
layout (location = 5) in vec3 instanceRot;
layout (location = 6) in float instanceScale;
layout (location = 7) in int instanceTexIndex;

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

layout (location = 0) out vec3 outUV;

void main()
{
	outUV = vec3(inUV, instanceTexIndex);

	vec3 rot = instanceRot + vec3(ubo.locSpeed, ubo.globSpeed, ubo.locSpeed);

	float s = sin(rot.x);
	float c = cos(rot.x);
	mat3 mx = mat3(c, s, 0.0, -s, c, 0.0, 0.0, 0.0, 1.0);

	s = sin(rot.y);
	c = cos(rot.y);
	mat3 my = mat3(c, 0.0, s, 0.0, 1.0, 0.0, -s, 0.0, c);

	s = sin(rot.z);
	c = cos(rot.z);
	mat3 mz = mat3(1.0, 0.0, 0.0, 0.0, c, s, 0.0, -s, c);

	mat3 rotMat = mz * my * mx;

	vec3 world = instancePos + rotMat * (inPos * instanceScale);
	gl_Position = ubo.depthMVP * vec4(world, 1.0);
}

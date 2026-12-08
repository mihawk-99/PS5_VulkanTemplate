#version 450

// PS5 Vulkan Template - the stress sample's instanced plants.
//
// The indirect draw fetches the mesh and the instance from GPU buffers. The
// instance's own spin is advanced by ubo.locSpeed/ubo.globSpeed, as the
// instancing sample does, so the scene moves while the stress runs.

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

layout (location = 0) out vec3 outNormal;
layout (location = 1) out vec3 outColor;
layout (location = 2) out vec3 outUV;
layout (location = 3) out vec3 outViewVec;
layout (location = 4) out vec3 outLightVec;
layout (location = 5) out vec4 outShadowCoord;
layout (location = 6) out vec3 outWorldPos;

void main()
{
	outColor = inColor;
	outUV = vec3(inUV, instanceTexIndex);

	// The rotation instancing adds each frame, one axis at a time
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
	vec4 viewPos = ubo.view * vec4(world, 1.0);

	gl_Position = ubo.projection * viewPos;

	outNormal = mat3(ubo.view) * rotMat * inNormal;
	outLightVec = mat3(ubo.view) * ubo.lightPos.xyz - viewPos.xyz;
	outViewVec = -viewPos.xyz;
	outShadowCoord = ubo.lightSpace * vec4(world, 1.0);
	outWorldPos = world;
}

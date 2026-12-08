#version 460
#extension GL_EXT_ray_tracing : enable
#extension GL_EXT_ray_query : enable

// The stress sample's ground, receiving ray traced shadows (port of
// rayquery/scene.frag's shadow ray).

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

layout (binding = 2) uniform sampler2D samplerColor;
layout (binding = 4) uniform accelerationStructureEXT topLevelAS;

layout (location = 0) in vec2 inUV;
layout (location = 1) in vec4 inShadowCoord;
layout (location = 2) in vec3 inWorldPos;

layout (location = 0) out vec4 outFragColor;

void main()
{
	// A shadow ray from the surface towards the light
	vec3 worldLight = normalize(ubo.lightPos.xyz - inWorldPos);
	rayQueryEXT rayQuery;
	rayQueryInitializeEXT(rayQuery, topLevelAS, gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsOpaqueEXT, 0xFF, inWorldPos, 0.05, worldLight, 1000.0);
	rayQueryProceedEXT(rayQuery);

	float shadow = (rayQueryGetIntersectionTypeEXT(rayQuery, true) == gl_RayQueryCommittedIntersectionTriangleEXT) ? 0.0 : 1.0;

	outFragColor = vec4(texture(samplerColor, inUV).rgb * mix(0.45, 1.0, shadow), 1.0);
}

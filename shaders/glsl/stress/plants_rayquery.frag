#version 460
#extension GL_EXT_ray_tracing : enable
#extension GL_EXT_ray_query : enable

// The stress sample's plants with shadows traced against the acceleration
// structure (port of rayquery/scene.frag). The alpha cut-out is not tested by
// a ray query, so a card shadows as the whole card.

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

layout (binding = 1) uniform sampler2DArray samplerArray;
layout (binding = 4) uniform accelerationStructureEXT topLevelAS;

layout (location = 0) in vec3 inNormal;
layout (location = 1) in vec3 inColor;
layout (location = 2) in vec3 inUV;
layout (location = 3) in vec3 inViewVec;
layout (location = 4) in vec3 inLightVec;
layout (location = 5) in vec4 inShadowCoord;
layout (location = 6) in vec3 inWorldPos;

layout (location = 0) out vec4 outFragColor;

void main()
{
	vec4 color = texture(samplerArray, inUV);

	if (color.a < 0.5)
	{
		discard;
	}

	vec3 N = normalize(inNormal);
	vec3 L = normalize(inLightVec);
	vec3 ambient = vec3(0.25);
	vec3 diffuse = max(dot(N, L), 0.0) * inColor;

	// A shadow ray from the fragment towards the light
	vec3 worldLight = normalize(ubo.lightPos.xyz - inWorldPos);
	rayQueryEXT rayQuery;
	rayQueryInitializeEXT(rayQuery, topLevelAS, gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsOpaqueEXT, 0xFF, inWorldPos, 0.02, worldLight, 1000.0);
	rayQueryProceedEXT(rayQuery);

	float shadow = (rayQueryGetIntersectionTypeEXT(rayQuery, true) == gl_RayQueryCommittedIntersectionTriangleEXT) ? 0.0 : 1.0;

	outFragColor = vec4((ambient + diffuse * shadow) * color.rgb, 1.0);
}

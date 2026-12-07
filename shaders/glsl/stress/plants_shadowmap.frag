#version 450

// The stress sample's plants with the directional shadow map, filtered with
// PCF (port of shadowmapping/scene.frag).

layout (binding = 1) uniform sampler2DArray samplerArray;
layout (binding = 3) uniform sampler2D shadowMap;

layout (location = 0) in vec3 inNormal;
layout (location = 1) in vec3 inColor;
layout (location = 2) in vec3 inUV;
layout (location = 3) in vec3 inViewVec;
layout (location = 4) in vec3 inLightVec;
layout (location = 5) in vec4 inShadowCoord;
layout (location = 6) in vec3 inWorldPos;

layout (location = 0) out vec4 outFragColor;

// A fragment outside the light's view is lit (the shadow map has no answer)
float textureProj(vec4 shadowCoord, vec2 off)
{
	float shadow = 1.0;
	if (shadowCoord.z > 0.0 && shadowCoord.z < 1.0 &&
		shadowCoord.x > 0.0 && shadowCoord.x < 1.0 &&
		shadowCoord.y > 0.0 && shadowCoord.y < 1.0)
	{
		float dist = texture(shadowMap, shadowCoord.st + off).r;
		if (shadowCoord.w > 0.0 && dist < shadowCoord.z)
		{
			shadow = 0.0;
		}
	}
	return shadow;
}

float filterPCF(vec4 sc)
{
	ivec2 texDim = textureSize(shadowMap, 0);
	float scale = 1.5;
	float dx = scale * 1.0 / float(texDim.x);
	float dy = scale * 1.0 / float(texDim.y);

	float shadowFactor = 0.0;
	int count = 0;
	int range = 1;

	for (int x = -range; x <= range; x++)
	{
		for (int y = -range; y <= range; y++)
		{
			shadowFactor += textureProj(sc, vec2(dx * x, dy * y));
			count++;
		}
	}
	return shadowFactor / count;
}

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

	float shadow = filterPCF(inShadowCoord / inShadowCoord.w);

	outFragColor = vec4((ambient + diffuse * shadow) * color.rgb, 1.0);
}

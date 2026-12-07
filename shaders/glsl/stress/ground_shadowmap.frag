#version 450

// The stress sample's ground, receiving the plants' shadow map (PCF).

layout (binding = 2) uniform sampler2D samplerColor;
layout (binding = 3) uniform sampler2D shadowMap;

layout (location = 0) in vec2 inUV;
layout (location = 1) in vec4 inShadowCoord;
layout (location = 2) in vec3 inWorldPos;

layout (location = 0) out vec4 outFragColor;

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
	float shadow = filterPCF(inShadowCoord / inShadowCoord.w);
	outFragColor = vec4(texture(samplerColor, inUV).rgb * mix(0.45, 1.0, shadow), 1.0);
}

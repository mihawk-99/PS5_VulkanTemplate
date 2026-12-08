#version 450

// The stress sample's shadow map pass keeps the plants' cut-out shape: a
// fragment of a card whose texel is transparent is not a caster.

layout (binding = 1) uniform sampler2DArray samplerArray;

layout (location = 0) in vec3 inUV;

void main()
{
	if (texture(samplerArray, inUV).a < 0.5)
	{
		discard;
	}
}

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <GLES3/gl3.h>
#include <cstdint>

// WebGL 2 has instancing but no base-instance argument. Rebase the kit's
// six vec4 attributes on the same stream buffer for each run of quads.
inline void drawRun(GLuint buffer, GLsizei stride, GLenum mode, GLint first,
                    GLsizei count, GLsizei instances, GLuint base)
{
	glBindBuffer(GL_ARRAY_BUFFER, buffer);
	for (GLuint i = 0; i < 6; ++i) {
		const uintptr_t offset = base * stride + i * 16;
		glVertexAttribPointer(i, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void *>(offset));
	}
	glDrawArraysInstanced(mode, first, count, instances);
}
#define glDrawArraysInstancedBaseInstance(...) drawRun(buffer_, sizeof(Instance), __VA_ARGS__)

// Canvas::save_region has the destination bound to TEXTURE_2D.
inline void glCopyImageSubData(GLuint source, GLenum, GLint, GLint x, GLint y, GLint,
                              GLuint, GLenum, GLint, GLint dx, GLint dy, GLint, GLsizei w, GLsizei h, GLsizei)
{
	GLint previous;
	glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previous);
	GLuint fbo;
	glGenFramebuffers(1, &fbo);
	glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
	glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, source, 0);
	glCopyTexSubImage2D(GL_TEXTURE_2D, 0, dx, dy, x, y, w, h);
	glBindFramebuffer(GL_READ_FRAMEBUFFER, previous);
	glDeleteFramebuffers(1, &fbo);
}

// During cover baking or glass capture the last sampled texture can be
// the next render target. WebGL checks every active sampler before a draw,
// even when the shader branch for this run samples no image.
inline void bindTarget(GLenum target, GLuint framebuffer)
{
	if (framebuffer && target != GL_READ_FRAMEBUFFER) {
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, 0);
	}
	glBindFramebuffer(target, framebuffer);
}
#define glBindFramebuffer bindTarget

// The desktop shaders set uniforms by explicit index. Resolve the first
// location after linking so Emscripten populates its per-program table.
inline void linkProgram(GLuint program)
{
	glLinkProgram(program);
	GLint linked;
	glGetProgramiv(program, GL_LINK_STATUS, &linked);
	if (linked) glGetUniformLocation(program, "u_viewport");
}
#define glLinkProgram linkProgram

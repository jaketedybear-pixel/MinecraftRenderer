#pragma once

#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <GLES3/gl3ext.h>
#include <android/native_window.h>
#include <memory>
#include <string>
#include <vector>
#include <array>

namespace minecraft_renderer {

class ShaderGenerator;
class BufferManager;
class TextureManager;
class MatrixStack;

struct Color4 {
    float r, g, b, a;
};
struct Vec3 {
    float x, y, z;
};
struct Vec2 {
    float s, t;
};

class GLTranslator {
public:
    GLTranslator();
    ~GLTranslator();

    bool init(ANativeWindow* window, int width, int height);
    void shutdown();
    void setCacheDir(const std::string& dir);

    void beginFrame();
    void endFrame();
    void onSurfaceChanged(int width, int height);

    // --- Core OpenGL 2.1 entry points ---
    void glClear(GLbitfield mask);
    void glClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
    void glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
    void glVertex3f(GLfloat x, GLfloat y, GLfloat z);
    void glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz);
    void glTexCoord2f(GLfloat s, GLfloat t);
    void glBegin(GLenum mode);
    void glEnd();
    void glDrawArrays(GLenum mode, GLint first, GLsizei count);
    void glDrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices);
    void glBindTexture(GLenum target, GLuint texture);
    void glTexImage2D(GLenum target, GLint level, GLint internalFormat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void* data);
    void glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void* data);
    void glTexParameteri(GLenum target, GLenum pname, GLint param);
    void glPixelStorei(GLenum pname, GLint param);
    void glEnable(GLenum cap);
    void glDisable(GLenum cap);
    void glDepthFunc(GLenum func);
    void glBlendFunc(GLenum sfactor, GLenum dfactor);
    void glCullFace(GLenum mode);
    void glShadeModel(GLenum mode);
    void glHint(GLenum target, GLenum mode);
    void glViewport(GLint x, GLint y, GLsizei width, GLsizei height);
    void glScissor(GLint x, GLint y, GLsizei width, GLsizei height);
    void glClearDepth(GLfloat depth);
    void glClearStencil(GLint s);
    void glStencilFunc(GLenum func, GLint ref, GLuint mask);
    void glStencilOp(GLenum fail, GLenum zfail, GLenum zpass);
    void glColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a);
    void glDepthMask(GLboolean flag);
    void glStencilMask(GLuint mask);
    void glFogf(GLenum pname, GLfloat param);
    void glFogfv(GLenum pname, const GLfloat* params);
    void glLightfv(GLenum light, GLenum pname, const GLfloat* params);
    void glMaterialfv(GLenum face, GLenum pname, const GLfloat* params);
    void glTexEnvf(GLenum target, GLenum pname, GLfloat param);
    void glTexEnvfv(GLenum target, GLenum pname, const GLfloat* params);
    void glColorMaterial(GLenum face, GLenum mode);
    void glFrustumf(GLfloat left, GLfloat right, GLfloat bottom, GLfloat top, GLfloat zNear, GLfloat zFar);
    void glOrthof(GLfloat left, GLfloat right, GLfloat bottom, GLfloat top, GLfloat zNear, GLfloat zFar);
    void glRotatef(GLfloat angle, GLfloat x, GLfloat y, GLfloat z);
    void glTranslatef(GLfloat x, GLfloat y, GLfloat z);
    void glScalef(GLfloat x, GLfloat y, GLfloat z);
    void glPushMatrix();
    void glPopMatrix();
    void glLoadIdentity();
    void glLoadMatrixf(const GLfloat* m);
    void glMultMatrixf(const GLfloat* m);
    GLenum glGetError();
    const GLubyte* glGetString(GLenum name);
    void glFlush();
    void glFinish();
    void glGenTextures(GLsizei n, GLuint* textures);
    void glDeleteTextures(GLsizei n, const GLuint* textures);
    void glGenBuffers(GLsizei n, GLuint* buffers);
    void glDeleteBuffers(GLsizei n, const GLuint* buffers);
    void glBindBuffer(GLenum target, GLuint buffer);
    void glBufferData(GLenum target, GLsizeiptr size, const void* data, GLenum usage);
    void glBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, const void* data);
    void glActiveTexture(GLenum texture);
    void glClientActiveTexture(GLenum texture);
    void glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q);
    void glCompressedTexImage2D(GLenum target, GLint level, GLenum internalFormat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const void* data);
    void glGenerateMipmap(GLenum target);
    void glSampleCoverage(GLfloat value, GLboolean invert);
    void glPointSize(GLfloat size);
    void glLineWidth(GLfloat width);
    void glPolygonOffset(GLfloat factor, GLfloat units);
    void glClipPlanef(GLenum plane, const GLfloat* equation);
    void glTexGenf(GLenum coord, GLenum pname, GLfloat param);
    void glGetFloatv(GLenum pname, GLfloat* params);
    void glGetIntegerv(GLenum pname, GLint* params);
    void glReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void* pixels);
    void glCopyTexImage2D(GLenum target, GLint level, GLenum internalFormat, GLint x, GLint y, GLsizei width, GLsizei height, GLint border);
    void glCopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height);
    void glPushAttrib(GLbitfield mask);
    void glPopAttrib();
    void glPushClientAttrib(GLbitfield mask);
    void glPopClientAttrib();
    void glLoadName(GLuint name);
    void glPushName(GLuint name);
    void glPopName();
    GLint glRenderMode(GLenum mode);
    void glInitNames();
    void glSelectBuffer(GLsizei size, GLuint* buffer);
    void glFeedbackBuffer(GLsizei size, GLenum type, GLfloat* buffer);
    void glPassThrough(GLfloat token);
    void glAccum(GLenum op, GLfloat value);
    void glMap1f(GLenum target, GLfloat u1, GLfloat u2, GLint stride, GLint order, const GLfloat* points);
    void glMap2f(GLenum target, GLfloat u1, GLfloat u2, GLint ustride, GLint uorder, GLfloat v1, GLfloat v2, GLint vstride, GLint vorder, const GLfloat* points);
    void glMapGrid1f(GLint un, GLfloat u1, GLfloat u2);
    void glMapGrid2f(GLint un, GLfloat u1, GLfloat u2, GLint vn, GLfloat v1, GLfloat v2);
    void glEvalMesh1(GLenum mode, GLint i1, GLint i2);
    void glEvalMesh2(GLenum mode, GLint i1, GLint i2, GLint j1, GLint j2);
    void glEvalPoint1(GLint i);
    void glEvalPoint2(GLint i, GLint j);
    void glEvalCoord1f(GLfloat u);
    void glEvalCoord2f(GLfloat u, GLfloat v);
    void glBeginQuery(GLenum target, GLuint id);
    void glEndQuery(GLenum target);
    void glGetQueryiv(GLenum target, GLenum pname, GLint* params);
    void glMultiDrawArrays(GLenum mode, const GLint* first, const GLsizei* count, GLsizei drawcount);
    void glMultiDrawElements(GLenum mode, const GLsizei* count, GLenum type, const void* const* indices, GLsizei drawcount);
    void glFramebufferRenderbuffer(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer);
    void glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
    GLenum glCheckFramebufferStatus(GLenum target);
    void glGenFramebuffers(GLsizei n, GLuint* framebuffers);
    void glBindFramebuffer(GLenum target, GLuint framebuffer);
    void glDeleteFramebuffers(GLsizei n, const GLuint* framebuffers);
    void glGenRenderbuffers(GLsizei n, GLuint* renderbuffers);
    void glBindRenderbuffer(GLenum target, GLuint renderbuffer);
    void glDeleteRenderbuffers(GLsizei n, const GLuint* renderbuffers);
    void glRenderbufferStorage(GLenum target, GLenum internalFormat, GLsizei width, GLsizei height);
    void glGetRenderbufferParameteriv(GLenum target, GLenum pname, GLint* params);
    void glBlitFramebuffer(GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter);
    void glGetTexParameteriv(GLenum target, GLenum pname, GLint* params);
    void glGetTexLevelParameteriv(GLenum target, GLint level, GLenum pname, GLint* params);
    GLboolean glIsTexture(GLuint texture);
    GLboolean glIsBuffer(GLuint buffer);
    GLboolean glIsEnabled(GLenum cap);
    void glDrawBuffer(GLenum mode);
    void glReadBuffer(GLenum mode);
    void glPolygonMode(GLenum face, GLenum mode);
    void glGetBooleanv(GLenum pname, GLboolean* params);
    void glGetDoublev(GLenum pname, GLdouble* params);
    void glGetClipPlanef(GLenum plane, GLfloat* equation);
    void glGetTexGenfv(GLenum coord, GLenum pname, GLfloat* params);
    void glGetTexImage(GLenum target, GLint level, GLenum format, GLenum type, void* pixels);
    void glGetBufferParameteriv(GLenum target, GLenum pname, GLint* params);
    void glDrawArraysIndirect(GLenum mode, const void* indirect);
    void glDrawElementsIndirect(GLenum mode, GLenum type, const void* indirect);
    void glGetShaderiv(GLuint shader, GLenum pname, GLint* params);
    void glGetProgramiv(GLuint program, GLenum pname, GLint* params);
    void glShaderSource(GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length);
    void glCompileShader(GLuint shader);
    void glAttachShader(GLuint program, GLuint shader);
    void glLinkProgram(GLuint program);
    void glUseProgram(GLuint program);
    GLuint glCreateProgram();
    GLuint glCreateShader(GLenum type);
    void glDeleteShader(GLuint shader);
    void glDeleteProgram(GLuint program);

private:
    void applyMaliWorkarounds();
    void flushImmediateBatch();

    EGLDisplay m_eglDisplay;
    EGLSurface m_eglSurface;
    EGLContext m_eglContext;
    ANativeWindow* m_window;

    std::unique_ptr<ShaderGenerator> m_shaderGen;
    std::unique_ptr<BufferManager> m_bufferMgr;
    std::unique_ptr<TextureManager> m_textureMgr;
    std::unique_ptr<MatrixStack> m_modelview;
    std::unique_ptr<MatrixStack> m_projection;
    std::unique_ptr<MatrixStack> m_textureStack;

    // Immediate mode batch
    struct Vertex {
        float x,y,z;
        float nx,ny,nz;
        float s,t;
        float r,g,b,a;
    };
    std::vector<Vertex> m_batch;
    GLenum m_currentMode;
    bool m_inBeginEnd;

    Color4 m_currentColor;
    Vec3 m_currentNormal;
    Vec2 m_currentTexCoord;

    bool m_isMali;
    GLint m_viewport[4];
    std::string m_cacheDir;
};

} // namespace minecraft_renderer
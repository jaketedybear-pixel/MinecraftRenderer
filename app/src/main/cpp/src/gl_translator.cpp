#include "gl_translator.h"
#include "shader_generator.h"
#include "buffer_manager.h"
#include "texture_manager.h"
#include "matrix_stack.h"
#include "utils.h"
#include <cstring>
#include <algorithm>

using namespace minecraft_renderer;

GLTranslator::GLTranslator()
    : m_eglDisplay(EGL_NO_DISPLAY), m_eglSurface(EGL_NO_SURFACE), m_eglContext(EGL_NO_CONTEXT),
      m_window(nullptr), m_currentMode(GL_TRIANGLES), m_inBeginEnd(false), m_isMali(false) {
    m_currentColor = {1.0f, 1.0f, 1.0f, 1.0f};
    m_currentNormal = {0.0f, 0.0f, 1.0f};
    m_currentTexCoord = {0.0f, 0.0f};
    m_viewport[0] = m_viewport[1] = 0;
    m_viewport[2] = m_viewport[3] = 1;
}

GLTranslator::~GLTranslator() = default;

void GLTranslator::setCacheDir(const std::string& dir) {
    m_cacheDir = dir;
    if (m_shaderGen) m_shaderGen->setCacheDir(dir);
}

bool GLTranslator::init(ANativeWindow* window, int width, int height) {
    m_window = window;

    m_eglDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint major, minor;
    if (!eglInitialize(m_eglDisplay, &major, &minor)) return false;

    const EGLint attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_BLUE_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_RED_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8,
        EGL_NONE
    };
    EGLConfig config;
    EGLint numConfigs;
    eglChooseConfig(m_eglDisplay, attribs, &config, 1, &numConfigs);
    m_eglSurface = eglCreateWindowSurface(m_eglDisplay, config, window, nullptr);
    eglSurfaceAttrib(m_eglDisplay, m_eglSurface, EGL_SWAP_BEHAVIOR, EGL_BUFFER_DESTROYED);

    EGLint ctxAttribs[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    m_eglContext = eglCreateContext(m_eglDisplay, config, EGL_NO_CONTEXT, ctxAttribs);
    eglMakeCurrent(m_eglDisplay, m_eglSurface, m_eglSurface, m_eglContext);

    applyMaliWorkarounds();

    m_shaderGen = std::make_unique<ShaderGenerator>(m_isMali);
    if (!m_cacheDir.empty()) m_shaderGen->setCacheDir(m_cacheDir);
    m_bufferMgr = std::make_unique<BufferManager>(3);
    m_textureMgr = std::make_unique<TextureManager>();
    m_modelview = std::make_unique<MatrixStack>();
    m_projection = std::make_unique<MatrixStack>();
    m_textureStack = std::make_unique<MatrixStack>();

    onSurfaceChanged(width, height);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);

    return true;
}

void GLTranslator::applyMaliWorkarounds() {
    const char* renderer = (const char*)glGetString(GL_RENDERER);
    if (renderer && strstr(renderer, "Mali")) {
        m_isMali = true;
        LOGI("Mali-G52 detected – enabling workarounds (mediump, no anisotropic, discard swap)");
        glDisable(GL_TEXTURE_FILTER_ANISOTROPIC_EXT);
        glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_FASTEST);
    } else {
        m_isMali = false;
    }
}

void GLTranslator::shutdown() {
    eglMakeCurrent(m_eglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    if (m_eglContext != EGL_NO_CONTEXT) eglDestroyContext(m_eglDisplay, m_eglContext);
    if (m_eglSurface != EGL_NO_SURFACE) eglDestroySurface(m_eglDisplay, m_eglSurface);
    eglTerminate(m_eglDisplay);
}

void GLTranslator::onSurfaceChanged(int width, int height) {
    m_viewport[2] = width;
    m_viewport[3] = height;
    glViewport(0, 0, width, height);
    glScissor(0, 0, width, height);
}

void GLTranslator::beginFrame() {
    // nothing needed; state is set by Minecraft calls
}

void GLTranslator::endFrame() {
    flushImmediateBatch();
    eglSwapBuffers(m_eglDisplay, m_eglSurface);
    if (m_isMali) glFlush(); // Mali tiler stall avoidance
}

void GLTranslator::flushImmediateBatch() {
    if (m_batch.empty() || !m_inBeginEnd) return;
    m_inBeginEnd = false;

    GLuint vbo = m_bufferMgr->uploadVertices(m_batch.data(), m_batch.size() * sizeof(Vertex));
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glEnableVertexAttribArray(0); // pos
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, x));
    glEnableVertexAttribArray(1); // normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, nx));
    glEnableVertexAttribArray(2); // texcoord
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, s));
    glEnableVertexAttribArray(3); // color
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, r));

    glDrawArrays(m_currentMode, 0, (GLsizei)m_batch.size());

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glDisableVertexAttribArray(3);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    m_batch.clear();
}

// --- GL entry points ---
void GLTranslator::glClear(GLbitfield mask) { ::glClear(mask); }
void GLTranslator::glClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { ::glClearColor(r,g,b,a); }
void GLTranslator::glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { m_currentColor = {r,g,b,a}; }
void GLTranslator::glVertex3f(GLfloat x, GLfloat y, GLfloat z) {
    if (!m_inBeginEnd) return;
    Vertex v{x,y,z, m_currentNormal.x,m_currentNormal.y,m_currentNormal.z,
             m_currentTexCoord.s,m_currentTexCoord.t, m_currentColor.r,m_currentColor.g,m_currentColor.b,m_currentColor.a};
    m_batch.push_back(v);
}
void GLTranslator::glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz) { m_currentNormal = {nx,ny,nz}; }
void GLTranslator::glTexCoord2f(GLfloat s, GLfloat t) { m_currentTexCoord = {s,t}; }
void GLTranslator::glBegin(GLenum mode) {
    flushImmediateBatch();
    m_currentMode = mode;
    m_inBeginEnd = true;
    m_batch.clear();
}
void GLTranslator::glEnd() {
    flushImmediateBatch();
}
void GLTranslator::glDrawArrays(GLenum mode, GLint first, GLsizei count) { ::glDrawArrays(mode, first, count); }
void GLTranslator::glDrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices) { ::glDrawElements(mode, count, type, indices); }
void GLTranslator::glBindTexture(GLenum target, GLuint texture) { ::glBindTexture(target, texture); }
void GLTranslator::glTexImage2D(GLenum target, GLint level, GLint internalFormat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void* data) {
    m_textureMgr->uploadTexture(target, level, internalFormat, width, height, format, type, data);
}
void GLTranslator::glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void* data) {
    ::glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, data);
}
void GLTranslator::glTexParameteri(GLenum target, GLenum pname, GLint param) { ::glTexParameteri(target, pname, param); }
void GLTranslator::glPixelStorei(GLenum pname, GLint param) { ::glPixelStorei(pname, param); }
void GLTranslator::glEnable(GLenum cap) { ::glEnable(cap); }
void GLTranslator::glDisable(GLenum cap) { ::glDisable(cap); }
void GLTranslator::glDepthFunc(GLenum func) { ::glDepthFunc(func); }
void GLTranslator::glBlendFunc(GLenum sfactor, GLenum dfactor) { ::glBlendFunc(sfactor, dfactor); }
void GLTranslator::glCullFace(GLenum mode) { ::glCullFace(mode); }
void GLTranslator::glShadeModel(GLenum mode) { /* ignore, always smooth */ }
void GLTranslator::glHint(GLenum target, GLenum mode) { ::glHint(target, mode); }
void GLTranslator::glViewport(GLint x, GLint y, GLsizei width, GLsizei height) { ::glViewport(x,y,width,height); }
void GLTranslator::glScissor(GLint x, GLint y, GLsizei width, GLsizei height) { ::glScissor(x,y,width,height); }
void GLTranslator::glClearDepth(GLfloat depth) { ::glClearDepthf(depth); }
void GLTranslator::glClearStencil(GLint s) { ::glClearStencil(s); }
void GLTranslator::glStencilFunc(GLenum func, GLint ref, GLuint mask) { ::glStencilFunc(func, ref, mask); }
void GLTranslator::glStencilOp(GLenum fail, GLenum zfail, GLenum zpass) { ::glStencilOp(fail, zfail, zpass); }
void GLTranslator::glColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a) { ::glColorMask(r,g,b,a); }
void GLTranslator::glDepthMask(GLboolean flag) { ::glDepthMask(flag); }
void GLTranslator::glStencilMask(GLuint mask) { ::glStencilMask(mask); }
void GLTranslator::glFogf(GLenum pname, GLfloat param) { ::glFogf(pname, param); }
void GLTranslator::glFogfv(GLenum pname, const GLfloat* params) { ::glFogfv(pname, params); }
void GLTranslator::glLightfv(GLenum light, GLenum pname, const GLfloat* params) { ::glLightfv(light, pname, params); }
void GLTranslator::glMaterialfv(GLenum face, GLenum pname, const GLfloat* params) { ::glMaterialfv(face, pname, params); }
void GLTranslator::glTexEnvf(GLenum target, GLenum pname, GLfloat param) { ::glTexEnvf(target, pname, param); }
void GLTranslator::glTexEnvfv(GLenum target, GLenum pname, const GLfloat* params) { ::glTexEnvfv(target, pname, params); }
void GLTranslator::glColorMaterial(GLenum face, GLenum mode) { ::glColorMaterial(face, mode); }
void GLTranslator::glFrustumf(GLfloat l, GLfloat r, GLfloat b, GLfloat t, GLfloat n, GLfloat f) {
    m_projection->frustum(l,r,b,t,n,f);
}
void GLTranslator::glOrthof(GLfloat l, GLfloat r, GLfloat b, GLfloat t, GLfloat n, GLfloat f) {
    m_projection->ortho(l,r,b,t,n,f);
}
void GLTranslator::glRotatef(GLfloat angle, GLfloat x, GLfloat y, GLfloat z) { m_modelview->rotate(angle,x,y,z); }
void GLTranslator::glTranslatef(GLfloat x, GLfloat y, GLfloat z) { m_modelview->translate(x,y,z); }
void GLTranslator::glScalef(GLfloat x, GLfloat y, GLfloat z) { m_modelview->scale(x,y,z); }
void GLTranslator::glPushMatrix() { m_modelview->push(); }
void GLTranslator::glPopMatrix() { m_modelview->pop(); }
void GLTranslator::glLoadIdentity() { m_modelview->loadIdentity(); }
void GLTranslator::glLoadMatrixf(const GLfloat* m) { m_modelview->loadMatrix(m); }
void GLTranslator::glMultMatrixf(const GLfloat* m) { m_modelview->multMatrix(m); }
GLenum GLTranslator::glGetError() { return ::glGetError(); }
const GLubyte* GLTranslator::glGetString(GLenum name) { return ::glGetString(name); }
void GLTranslator::glFlush() { ::glFlush(); }
void GLTranslator::glFinish() { ::glFinish(); }
void GLTranslator::glGenTextures(GLsizei n, GLuint* textures) { ::glGenTextures(n, textures); }
void GLTranslator::glDeleteTextures(GLsizei n, const GLuint* textures) { ::glDeleteTextures(n, textures); }
void GLTranslator::glGenBuffers(GLsizei n, GLuint* buffers) { ::glGenBuffers(n, buffers); }
void GLTranslator::glDeleteBuffers(GLsizei n, const GLuint* buffers) { ::glDeleteBuffers(n, buffers); }
void GLTranslator::glBindBuffer(GLenum target, GLuint buffer) { ::glBindBuffer(target, buffer); }
void GLTranslator::glBufferData(GLenum target, GLsizeiptr size, const void* data, GLenum usage) { ::glBufferData(target, size, data, usage); }
void GLTranslator::glBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, const void* data) { ::glBufferSubData(target, offset, size, data); }
void GLTranslator::glActiveTexture(GLenum texture) { ::glActiveTexture(texture); }
void GLTranslator::glClientActiveTexture(GLenum texture) { ::glClientActiveTexture(texture); }
void GLTranslator::glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) { ::glMultiTexCoord4f(target, s,t,r,q); }
void GLTranslator::glCompressedTexImage2D(GLenum target, GLint level, GLenum internalFormat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const void* data) {
    m_textureMgr->uploadCompressed(target, level, internalFormat, width, height, imageSize, data);
}
void GLTranslator::glGenerateMipmap(GLenum target) { ::glGenerateMipmap(target); }
void GLTranslator::glSampleCoverage(GLfloat value, GLboolean invert) { ::glSampleCoverage(value, invert); }
void GLTranslator::glPointSize(GLfloat size) { ::glPointSize(size); }
void GLTranslator::glLineWidth(GLfloat width) { ::glLineWidth(width); }
void GLTranslator::glPolygonOffset(GLfloat factor, GLfloat units) { ::glPolygonOffset(factor, units); }
void GLTranslator::glClipPlanef(GLenum plane, const GLfloat* equation) { ::glClipPlanef(plane, equation); }
void GLTranslator::glTexGenf(GLenum coord, GLenum pname, GLfloat param) { /* stub, typically unused */ }
void GLTranslator::glGetFloatv(GLenum pname, GLfloat* params) { ::glGetFloatv(pname, params); }
void GLTranslator::glGetIntegerv(GLenum pname, GLint* params) { ::glGetIntegerv(pname, params); }
void GLTranslator::glReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void* pixels) { ::glReadPixels(x,y,width,height,format,type,pixels); }
void GLTranslator::glCopyTexImage2D(GLenum target, GLint level, GLenum internalFormat, GLint x, GLint y, GLsizei width, GLsizei height, GLint border) { ::glCopyTexImage2D(target, level, internalFormat, x, y, width, height, border); }
void GLTranslator::glCopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height) { ::glCopyTexSubImage2D(target, level, xoffset, yoffset, x, y, width, height); }
void GLTranslator::glPushAttrib(GLbitfield mask) { ::glPushAttrib(mask); }
void GLTranslator::glPopAttrib() { ::glPopAttrib(); }
void GLTranslator::glPushClientAttrib(GLbitfield mask) { ::glPushClientAttrib(mask); }
void GLTranslator::glPopClientAttrib() { ::glPopClientAttrib(); }
void GLTranslator::glLoadName(GLuint name) { ::glLoadName(name); }
void GLTranslator::glPushName(GLuint name) { ::glPushName(name); }
void GLTranslator::glPopName() { ::glPopName(); }
GLint GLTranslator::glRenderMode(GLenum mode) { return ::glRenderMode(mode); }
void GLTranslator::glInitNames() { ::glInitNames(); }
void GLTranslator::glSelectBuffer(GLsizei size, GLuint* buffer) { ::glSelectBuffer(size, buffer); }
void GLTranslator::glFeedbackBuffer(GLsizei size, GLenum type, GLfloat* buffer) { ::glFeedbackBuffer(size, type, buffer); }
void GLTranslator::glPassThrough(GLfloat token) { ::glPassThrough(token); }
void GLTranslator::glAccum(GLenum op, GLfloat value) { ::glAccum(op, value); }
void GLTranslator::glMap1f(GLenum target, GLfloat u1, GLfloat u2, GLint stride, GLint order, const GLfloat* points) { ::glMap1f(target, u1, u2, stride, order, points); }
void GLTranslator::glMap2f(GLenum target, GLfloat u1, GLfloat u2, GLint ustride, GLint uorder, GLfloat v1, GLfloat v2, GLint vstride, GLint vorder, const GLfloat* points) { ::glMap2f(target, u1, u2, ustride, uorder, v1, v2, vstride, vorder, points); }
void GLTranslator::glMapGrid1f(GLint un, GLfloat u1, GLfloat u2) { ::glMapGrid1f(un, u1, u2); }
void GLTranslator::glMapGrid2f(GLint un, GLfloat u1, GLfloat u2, GLint vn, GLfloat v1, GLfloat v2) { ::glMapGrid2f(un, u1, u2, vn, v1, v2); }
void GLTranslator::glEvalMesh1(GLenum mode, GLint i1, GLint i2) { ::glEvalMesh1(mode, i1, i2); }
void GLTranslator::glEvalMesh2(GLenum mode, GLint i1, GLint i2, GLint j1, GLint j2) { ::glEvalMesh2(mode, i1, i2, j1, j2); }
void GLTranslator::glEvalPoint1(GLint i) { ::glEvalPoint1(i); }
void GLTranslator::glEvalPoint2(GLint i, GLint j) { ::glEvalPoint2(i, j); }
void GLTranslator::glEvalCoord1f(GLfloat u) { ::glEvalCoord1f(u); }
void GLTranslator::glEvalCoord2f(GLfloat u, GLfloat v) { ::glEvalCoord2f(u, v); }
void GLTranslator::glBeginQuery(GLenum target, GLuint id) { ::glBeginQuery(target, id); }
void GLTranslator::glEndQuery(GLenum target) { ::glEndQuery(target); }
void GLTranslator::glGetQueryiv(GLenum target, GLenum pname, GLint* params) { ::glGetQueryiv(target, pname, params); }
void GLTranslator::glMultiDrawArrays(GLenum mode, const GLint* first, const GLsizei* count, GLsizei drawcount) { ::glMultiDrawArrays(mode, first, count, drawcount); }
void GLTranslator::glMultiDrawElements(GLenum mode, const GLsizei* count, GLenum type, const void* const* indices, GLsizei drawcount) { ::glMultiDrawElements(mode, count, type, indices, drawcount); }
void GLTranslator::glFramebufferRenderbuffer(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer) { ::glFramebufferRenderbuffer(target, attachment, renderbuffertarget, renderbuffer); }
void GLTranslator::glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level) { ::glFramebufferTexture2D(target, attachment, textarget, texture, level); }
GLenum GLTranslator::glCheckFramebufferStatus(GLenum target) { return ::glCheckFramebufferStatus(target); }
void GLTranslator::glGenFramebuffers(GLsizei n, GLuint* framebuffers) { ::glGenFramebuffers(n, framebuffers); }
void GLTranslator::glBindFramebuffer(GLenum target, GLuint framebuffer) { ::glBindFramebuffer(target, framebuffer); }
void GLTranslator::glDeleteFramebuffers(GLsizei n, const GLuint* framebuffers) { ::glDeleteFramebuffers(n, framebuffers); }
void GLTranslator::glGenRenderbuffers(GLsizei n, GLuint* renderbuffers) { ::glGenRenderbuffers(n, renderbuffers); }
void GLTranslator::glBindRenderbuffer(GLenum target, GLuint renderbuffer) { ::glBindRenderbuffer(target, renderbuffer); }
void GLTranslator::glDeleteRenderbuffers(GLsizei n, const GLuint* renderbuffers) { ::glDeleteRenderbuffers(n, renderbuffers); }
void GLTranslator::glRenderbufferStorage(GLenum target, GLenum internalFormat, GLsizei width, GLsizei height) { ::glRenderbufferStorage(target, internalFormat, width, height); }
void GLTranslator::glGetRenderbufferParameteriv(GLenum target, GLenum pname, GLint* params) { ::glGetRenderbufferParameteriv(target, pname, params); }
void GLTranslator::glBlitFramebuffer(GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter) { ::glBlitFramebuffer(srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, mask, filter); }
void GLTranslator::glGetTexParameteriv(GLenum target, GLenum pname, GLint* params) { ::glGetTexParameteriv(target, pname, params); }
void GLTranslator::glGetTexLevelParameteriv(GLenum target, GLint level, GLenum pname, GLint* params) { ::glGetTexLevelParameteriv(target, level, pname, params); }
GLboolean GLTranslator::glIsTexture(GLuint texture) { return ::glIsTexture(texture); }
GLboolean GLTranslator::glIsBuffer(GLuint buffer) { return ::glIsBuffer(buffer); }
GLboolean GLTranslator::glIsEnabled(GLenum cap) { return ::glIsEnabled(cap); }
void GLTranslator::glDrawBuffer(GLenum mode) { ::glDrawBuffer(mode); }
void GLTranslator::glReadBuffer(GLenum mode) { ::glReadBuffer(mode); }
void GLTranslator::glPolygonMode(GLenum face, GLenum mode) { ::glPolygonMode(face, mode); }
void GLTranslator::glGetBooleanv(GLenum pname, GLboolean* params) { ::glGetBooleanv(pname, params); }
void GLTranslator::glGetDoublev(GLenum pname, GLdouble* params) { ::glGetDoublev(pname, params); }
void GLTranslator::glGetClipPlanef(GLenum plane, GLfloat* equation) { ::glGetClipPlanef(plane, equation); }
void GLTranslator::glGetTexGenfv(GLenum coord, GLenum pname, GLfloat* params) { ::glGetTexGenfv(coord, pname, params); }
void GLTranslator::glGetTexImage(GLenum target, GLint level, GLenum format, GLenum type, void* pixels) { ::glGetTexImage(target, level, format, type, pixels); }
void GLTranslator::glGetBufferParameteriv(GLenum target, GLenum pname, GLint* params) { ::glGetBufferParameteriv(target, pname, params); }
void GLTranslator::glDrawArraysIndirect(GLenum mode, const void* indirect) { ::glDrawArraysIndirect(mode, indirect); }
void GLTranslator::glDrawElementsIndirect(GLenum mode, GLenum type, const void* indirect) { ::glDrawElementsIndirect(mode, type, indirect); }
void GLTranslator::glGetShaderiv(GLuint shader, GLenum pname, GLint* params) { ::glGetShaderiv(shader, pname, params); }
void GLTranslator::glGetProgramiv(GLuint program, GLenum pname, GLint* params) { ::glGetProgramiv(program, pname, params); }
void GLTranslator::glShaderSource(GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length) { ::glShaderSource(shader, count, string, length); }
void GLTranslator::glCompileShader(GLuint shader) { ::glCompileShader(shader); }
void GLTranslator::glAttachShader(GLuint program, GLuint shader) { ::glAttachShader(program, shader); }
void GLTranslator::glLinkProgram(GLuint program) { ::glLinkProgram(program); }
void GLTranslator::glUseProgram(GLuint program) { ::glUseProgram(program); }
GLuint GLTranslator::glCreateProgram() { return ::glCreateProgram(); }
GLuint GLTranslator::glCreateShader(GLenum type) { return ::glCreateShader(type); }
void GLTranslator::glDeleteShader(GLuint shader) { ::glDeleteShader(shader); }
void GLTranslator::glDeleteProgram(GLuint program) { ::glDeleteProgram(program); }
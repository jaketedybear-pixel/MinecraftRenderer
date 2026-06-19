#include <jni.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include "gl_translator.h"

static minecraft_renderer::GLTranslator* g_translator = nullptr;

// Macro to forward every GL function from Java to the translator
#define JNI_GL_FUNC(name, ...) \
    extern "C" JNIEXPORT void JNICALL Java_com_minecraft_renderer_NativeRenderer_##name(JNIEnv* env, jobject thiz, __VA_ARGS__) { \
        if (g_translator) g_translator->gl##name(__VA_ARGS__); \
    }

#define JNI_GL_FUNC_RET(ret, name, ...) \
    extern "C" JNIEXPORT ret JNICALL Java_com_minecraft_renderer_NativeRenderer_##name(JNIEnv* env, jobject thiz, __VA_ARGS__) { \
        return g_translator ? g_translator->gl##name(__VA_ARGS__) : ret(); \
    }

extern "C" {

JNIEXPORT void JNICALL
Java_com_minecraft_renderer_NativeRenderer_setCacheDir(JNIEnv* env, jobject thiz, jstring path) {
    const char* cpath = env->GetStringUTFChars(path, nullptr);
    if (g_translator) g_translator->setCacheDir(cpath);
    env->ReleaseStringUTFChars(path, cpath);
}

JNIEXPORT void JNICALL
Java_com_minecraft_renderer_NativeRenderer_initRenderer(JNIEnv* env, jobject thiz, jobject surface) {
    ANativeWindow* window = ANativeWindow_fromSurface(env, surface);
    g_translator = new minecraft_renderer::GLTranslator();
    g_translator->init(window, 800, 600);
}

JNIEXPORT void JNICALL
Java_com_minecraft_renderer_NativeRenderer_shutdownRenderer(JNIEnv* env, jobject thiz) {
    if (g_translator) {
        g_translator->shutdown();
        delete g_translator;
        g_translator = nullptr;
    }
}

JNIEXPORT void JNICALL
Java_com_minecraft_renderer_NativeRenderer_onSurfaceChanged(JNIEnv* env, jobject thiz, jint w, jint h) {
    if (g_translator) g_translator->onSurfaceChanged(w, h);
}

JNIEXPORT void JNICALL
Java_com_minecraft_renderer_NativeRenderer_drawFrame(JNIEnv* env, jobject thiz) {
    if (g_translator) {
        g_translator->beginFrame();
        g_translator->endFrame();
    }
}

// --- All GL functions ---
JNI_GL_FUNC(glClear, jint mask)
JNI_GL_FUNC(glClearColor, jfloat r, jfloat g, jfloat b, jfloat a)
JNI_GL_FUNC(glColor4f, jfloat r, jfloat g, jfloat b, jfloat a)
JNI_GL_FUNC(glVertex3f, jfloat x, jfloat y, jfloat z)
JNI_GL_FUNC(glNormal3f, jfloat nx, jfloat ny, jfloat nz)
JNI_GL_FUNC(glTexCoord2f, jfloat s, jfloat t)
JNI_GL_FUNC(glBegin, jint mode)
JNI_GL_FUNC(glEnd)
JNI_GL_FUNC(glDrawArrays, jint mode, jint first, jint count)
JNI_GL_FUNC(glDrawElements, jint mode, jint count, jint type, jlong indices)
JNI_GL_FUNC(glBindTexture, jint target, jint texture)
JNI_GL_FUNC(glTexImage2D, jint target, jint level, jint internalFormat, jint width, jint height, jint border, jint format, jint type, jbyteArray data)
JNI_GL_FUNC(glTexSubImage2D, jint target, jint level, jint xoffset, jint yoffset, jint width, jint height, jint format, jint type, jbyteArray data)
JNI_GL_FUNC(glTexParameteri, jint target, jint pname, jint param)
JNI_GL_FUNC(glPixelStorei, jint pname, jint param)
JNI_GL_FUNC(glEnable, jint cap)
JNI_GL_FUNC(glDisable, jint cap)
JNI_GL_FUNC(glDepthFunc, jint func)
JNI_GL_FUNC(glBlendFunc, jint sfactor, jint dfactor)
JNI_GL_FUNC(glCullFace, jint mode)
JNI_GL_FUNC(glShadeModel, jint mode)
JNI_GL_FUNC(glHint, jint target, jint mode)
JNI_GL_FUNC(glViewport, jint x, jint y, jint width, jint height)
JNI_GL_FUNC(glScissor, jint x, jint y, jint width, jint height)
JNI_GL_FUNC(glClearDepth, jfloat depth)
JNI_GL_FUNC(glClearStencil, jint s)
JNI_GL_FUNC(glStencilFunc, jint func, jint ref, jint mask)
JNI_GL_FUNC(glStencilOp, jint fail, jint zfail, jint zpass)
JNI_GL_FUNC(glColorMask, jboolean r, jboolean g, jboolean b, jboolean a)
JNI_GL_FUNC(glDepthMask, jboolean flag)
JNI_GL_FUNC(glStencilMask, jint mask)
JNI_GL_FUNC(glFogf, jint pname, jfloat param)
JNI_GL_FUNC(glFogfv, jint pname, jfloatArray params)
JNI_GL_FUNC(glLightfv, jint light, jint pname, jfloatArray params)
JNI_GL_FUNC(glMaterialfv, jint face, jint pname, jfloatArray params)
JNI_GL_FUNC(glTexEnvf, jint target, jint pname, jfloat param)
JNI_GL_FUNC(glTexEnvfv, jint target, jint pname, jfloatArray params)
JNI_GL_FUNC(glColorMaterial, jint face, jint mode)
JNI_GL_FUNC(glFrustumf, jfloat l, jfloat r, jfloat b, jfloat t, jfloat n, jfloat f)
JNI_GL_FUNC(glOrthof, jfloat l, jfloat r, jfloat b, jfloat t, jfloat n, jfloat f)
JNI_GL_FUNC(glRotatef, jfloat angle, jfloat x, jfloat y, jfloat z)
JNI_GL_FUNC(glTranslatef, jfloat x, jfloat y, jfloat z)
JNI_GL_FUNC(glScalef, jfloat x, jfloat y, jfloat z)
JNI_GL_FUNC(glPushMatrix)
JNI_GL_FUNC(glPopMatrix)
JNI_GL_FUNC(glLoadIdentity)
JNI_GL_FUNC(glLoadMatrixf, jfloatArray m)
JNI_GL_FUNC(glMultMatrixf, jfloatArray m)
JNI_GL_FUNC(glFlush)
JNI_GL_FUNC(glFinish)
JNI_GL_FUNC(glGenTextures, jint n, jintArray textures)
JNI_GL_FUNC(glDeleteTextures, jint n, jintArray textures)
JNI_GL_FUNC(glGenBuffers, jint n, jintArray buffers)
JNI_GL_FUNC(glDeleteBuffers, jint n, jintArray buffers)
JNI_GL_FUNC(glBindBuffer, jint target, jint buffer)
JNI_GL_FUNC(glBufferData, jint target, jlong size, jbyteArray data, jint usage)
JNI_GL_FUNC(glBufferSubData, jint target, jlong offset, jlong size, jbyteArray data)
JNI_GL_FUNC(glActiveTexture, jint texture)
JNI_GL_FUNC(glClientActiveTexture, jint texture)
JNI_GL_FUNC(glMultiTexCoord4f, jint target, jfloat s, jfloat t, jfloat r, jfloat q)
JNI_GL_FUNC(glCompressedTexImage2D, jint target, jint level, jint internalFormat, jint width, jint height, jint border, jint imageSize, jbyteArray data)
JNI_GL_FUNC(glGenerateMipmap, jint target)
JNI_GL_FUNC(glSampleCoverage, jfloat value, jboolean invert)
JNI_GL_FUNC(glPointSize, jfloat size)
JNI_GL_FUNC(glLineWidth, jfloat width)
JNI_GL_FUNC(glPolygonOffset, jfloat factor, jfloat units)
JNI_GL_FUNC(glClipPlanef, jint plane, jfloatArray equation)
JNI_GL_FUNC(glTexGenf, jint coord, jint pname, jfloat param)
JNI_GL_FUNC(glGetFloatv, jint pname, jfloatArray params)
JNI_GL_FUNC(glGetIntegerv, jint pname, jintArray params)
JNI_GL_FUNC(glReadPixels, jint x, jint y, jint width, jint height, jint format, jint type, jbyteArray pixels)
JNI_GL_FUNC(glCopyTexImage2D, jint target, jint level, jint internalFormat, jint x, jint y, jint width, jint height, jint border)
JNI_GL_FUNC(glCopyTexSubImage2D, jint target, jint level, jint xoffset, jint yoffset, jint x, jint y, jint width, jint height)
JNI_GL_FUNC(glPushAttrib, jint mask)
JNI_GL_FUNC(glPopAttrib)
JNI_GL_FUNC(glPushClientAttrib, jint mask)
JNI_GL_FUNC(glPopClientAttrib)
JNI_GL_FUNC(glLoadName, jint name)
JNI_GL_FUNC(glPushName, jint name)
JNI_GL_FUNC(glPopName)
JNI_GL_FUNC_RET(jint, glRenderMode, jint mode)
JNI_GL_FUNC(glInitNames)
JNI_GL_FUNC(glSelectBuffer, jint size, jintArray buffer)
JNI_GL_FUNC(glFeedbackBuffer, jint size, jint type, jfloatArray buffer)
JNI_GL_FUNC(glPassThrough, jfloat token)
JNI_GL_FUNC(glAccum, jint op, jfloat value)
JNI_GL_FUNC(glMap1f, jint target, jfloat u1, jfloat u2, jint stride, jint order, jfloatArray points)
JNI_GL_FUNC(glMap2f, jint target, jfloat u1, jfloat u2, jint ustride, jint uorder, jfloat v1, jfloat v2, jint vstride, jint vorder, jfloatArray points)
JNI_GL_FUNC(glMapGrid1f, jint un, jfloat u1, jfloat u2)
JNI_GL_FUNC(glMapGrid2f, jint un, jfloat u1, jfloat u2, jint vn, jfloat v1, jfloat v2)
JNI_GL_FUNC(glEvalMesh1, jint mode, jint i1, jint i2)
JNI_GL_FUNC(glEvalMesh2, jint mode, jint i1, jint i2, jint j1, jint j2)
JNI_GL_FUNC(glEvalPoint1, jint i)
JNI_GL_FUNC(glEvalPoint2, jint i, jint j)
JNI_GL_FUNC(glEvalCoord1f, jfloat u)
JNI_GL_FUNC(glEvalCoord2f, jfloat u, jfloat v)
JNI_GL_FUNC(glBeginQuery, jint target, jint id)
JNI_GL_FUNC(glEndQuery, jint target)
JNI_GL_FUNC(glGetQueryiv, jint target, jint pname, jintArray params)
JNI_GL_FUNC(glMultiDrawArrays, jint mode, jintArray first, jintArray count, jint drawcount)
JNI_GL_FUNC(glMultiDrawElements, jint mode, jintArray count, jint type, jlongArray indices, jint drawcount)
JNI_GL_FUNC(glFramebufferRenderbuffer, jint target, jint attachment, jint renderbuffertarget, jint renderbuffer)
JNI_GL_FUNC(glFramebufferTexture2D, jint target, jint attachment, jint textarget, jint texture, jint level)
JNI_GL_FUNC_RET(jint, glCheckFramebufferStatus, jint target)
JNI_GL_FUNC(glGenFramebuffers, jint n, jintArray framebuffers)
JNI_GL_FUNC(glBindFramebuffer, jint target, jint framebuffer)
JNI_GL_FUNC(glDeleteFramebuffers, jint n, jintArray framebuffers)
JNI_GL_FUNC(glGenRenderbuffers, jint n, jintArray renderbuffers)
JNI_GL_FUNC(glBindRenderbuffer, jint target, jint renderbuffer)
JNI_GL_FUNC(glDeleteRenderbuffers, jint n, jintArray renderbuffers)
JNI_GL_FUNC(glRenderbufferStorage, jint target, jint internalFormat, jint width, jint height)
JNI_GL_FUNC(glGetRenderbufferParameteriv, jint target, jint pname, jintArray params)
JNI_GL_FUNC(glBlitFramebuffer, jint srcX0, jint srcY0, jint srcX1, jint srcY1, jint dstX0, jint dstY0, jint dstX1, jint dstY1, jint mask, jint filter)
JNI_GL_FUNC(glGetTexParameteriv, jint target, jint pname, jintArray params)
JNI_GL_FUNC(glGetTexLevelParameteriv, jint target, jint level, jint pname, jintArray params)
JNI_GL_FUNC_RET(jboolean, glIsTexture, jint texture)
JNI_GL_FUNC_RET(jboolean, glIsBuffer, jint buffer)
JNI_GL_FUNC_RET(jboolean, glIsEnabled, jint cap)
JNI_GL_FUNC(glDrawBuffer, jint mode)
JNI_GL_FUNC(glReadBuffer, jint mode)
JNI_GL_FUNC(glPolygonMode, jint face, jint mode)
JNI_GL_FUNC(glGetBooleanv, jint pname, jbooleanArray params)
JNI_GL_FUNC(glGetDoublev, jint pname, jdoubleArray params)
JNI_GL_FUNC(glGetClipPlanef, jint plane, jfloatArray equation)
JNI_GL_FUNC(glGetTexGenfv, jint coord, jint pname, jfloatArray params)
JNI_GL_FUNC(glGetTexImage, jint target, jint level, jint format, jint type, jbyteArray pixels)
JNI_GL_FUNC(glGetBufferParameteriv, jint target, jint pname, jintArray params)
JNI_GL_FUNC(glDrawArraysIndirect, jint mode, jlong indirect)
JNI_GL_FUNC(glDrawElementsIndirect, jint mode, jint type, jlong indirect)
JNI_GL_FUNC(glGetShaderiv, jint shader, jint pname, jintArray params)
JNI_GL_FUNC(glGetProgramiv, jint program, jint pname, jintArray params)
JNI_GL_FUNC(glShaderSource, jint shader, jstring source)
JNI_GL_FUNC(glCompileShader, jint shader)
JNI_GL_FUNC(glAttachShader, jint program, jint shader)
JNI_GL_FUNC(glLinkProgram, jint program)
JNI_GL_FUNC(glUseProgram, jint program)
JNI_GL_FUNC_RET(jint, glCreateProgram)
JNI_GL_FUNC_RET(jint, glCreateShader, jint type)
JNI_GL_FUNC(glDeleteShader, jint shader)
JNI_GL_FUNC(glDeleteProgram, jint program)

// JNI for glGetString returns a string
extern "C" JNIEXPORT jstring JNICALL
Java_com_minecraft_renderer_NativeRenderer_glGetString(JNIEnv* env, jobject thiz, jint name) {
    if (!g_translator) return env->NewStringUTF("");
    const GLubyte* str = g_translator->glGetString(name);
    return str ? env->NewStringUTF((const char*)str) : env->NewStringUTF("");
}

// JNI for glGetError returns an int
extern "C" JNIEXPORT jint JNICALL
Java_com_minecraft_renderer_NativeRenderer_glGetError(JNIEnv* env, jobject thiz) {
    return g_translator ? g_translator->glGetError() : GL_NO_ERROR;
}

} // extern "C"
#include "texture_manager.h"
#include "utils.h"
#include <cstring>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

using namespace minecraft_renderer;

TextureManager::TextureManager() : m_currentBound(0) {}

TextureManager::~TextureManager() = default;

void TextureManager::convertBGRAtoRGBA(void* data, size_t width, size_t height) {
    size_t total = width * height;
    uint8_t* pixels = (uint8_t*)data;
#ifdef __ARM_NEON
    // NEON swap: BGRA -> RGBA (swap R and B)
    for (size_t i = 0; i < total; i += 8) {
        uint8x16x4_t quad = vld4q_u8(&pixels[i * 4]);
        // Swap R and B: q0 = B, q1 = G, q2 = R, q3 = A
        uint8x16_t tmp = quad.val[0];
        quad.val[0] = quad.val[2]; // R becomes B
        quad.val[2] = tmp;         // B becomes R
        vst4q_u8(&pixels[i * 4], quad);
    }
#else
    // C fallback
    for (size_t i = 0; i < total; ++i) {
        uint8_t b = pixels[i*4];
        uint8_t r = pixels[i*4+2];
        pixels[i*4] = r;
        pixels[i*4+2] = b;
    }
#endif
}

void TextureManager::uploadTexture(GLenum target, GLint level, GLint internalFormat,
                                   GLsizei width, GLsizei height, GLenum format,
                                   GLenum type, const void* data) {
    if (format == GL_BGRA_EXT || format == GL_BGRA) {
        // Convert BGRA to RGBA (Mali doesn't like BGRA)
        size_t size = width * height * 4;
        void* converted = malloc(size);
        memcpy(converted, data, size);
        convertBGRAtoRGBA(converted, width, height);
        glTexImage2D(target, level, GL_RGBA, width, height, 0, GL_RGBA, type, converted);
        free(converted);
    } else {
        glTexImage2D(target, level, internalFormat, width, height, 0, format, type, data);
    }
}

void TextureManager::uploadCompressed(GLenum target, GLint level, GLenum internalFormat,
                                      GLsizei width, GLsizei height, GLsizei imageSize,
                                      const void* data) {
    glCompressedTexImage2D(target, level, internalFormat, width, height, 0, imageSize, data);
}

void TextureManager::generateMipmap(GLenum target) {
    glGenerateMipmap(target);
}

void TextureManager::bindTexture(GLenum target, GLuint texture) {
    if (m_currentBound != texture) {
        glBindTexture(target, texture);
        m_currentBound = texture;
    }
}

GLuint TextureManager::createTexture() {
    GLuint tex;
    glGenTextures(1, &tex);
    return tex;
}

void TextureManager::deleteTexture(GLuint texture) {
    glDeleteTextures(1, &texture);
}
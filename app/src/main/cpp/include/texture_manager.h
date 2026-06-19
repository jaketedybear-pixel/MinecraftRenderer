#pragma once

#include <GLES3/gl3.h>
#include <unordered_map>
#include <string>

namespace minecraft_renderer {

class TextureManager {
public:
    TextureManager();
    ~TextureManager();

    void uploadTexture(GLenum target, GLint level, GLint internalFormat, GLsizei width, GLsizei height,
                       GLenum format, GLenum type, const void* data);
    void uploadCompressed(GLenum target, GLint level, GLenum internalFormat, GLsizei width, GLsizei height,
                          GLsizei imageSize, const void* data);
    void generateMipmap(GLenum target);
    void bindTexture(GLenum target, GLuint texture);
    GLuint createTexture();
    void deleteTexture(GLuint texture);

    // Mali-specific BGRA conversion
    static void convertBGRAtoRGBA(void* data, size_t width, size_t height);

private:
    GLuint m_currentBound;
};

} // namespace minecraft_renderer
#pragma once

#include <GLES3/gl3.h>
#include <vector>
#include <array>

namespace minecraft_renderer {

class BufferManager {
public:
    explicit BufferManager(int ringSize);
    ~BufferManager();

    GLuint uploadVertices(const void* data, size_t size);
    void bindBuffer(GLuint buffer);
    void unbindBuffer();

private:
    static constexpr size_t MAX_VERTEX_SIZE = 1024 * 1024 * 4; // 4MB ring
    int m_ringSize;
    int m_currentSlot;
    std::vector<GLuint> m_buffers;
    GLuint m_currentBound;
};

} // namespace minecraft_renderer
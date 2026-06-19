#include "buffer_manager.h"
#include "utils.h"
#include <cstring>

using namespace minecraft_renderer;

BufferManager::BufferManager(int ringSize) : m_ringSize(ringSize), m_currentSlot(0), m_currentBound(0) {
    m_buffers.resize(ringSize);
    glGenBuffers(ringSize, m_buffers.data());
    for (int i = 0; i < ringSize; ++i) {
        glBindBuffer(GL_ARRAY_BUFFER, m_buffers[i]);
        glBufferData(GL_ARRAY_BUFFER, MAX_VERTEX_SIZE, nullptr, GL_DYNAMIC_DRAW);
    }
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

BufferManager::~BufferManager() {
    if (!m_buffers.empty()) {
        glDeleteBuffers((GLsizei)m_buffers.size(), m_buffers.data());
    }
}

GLuint BufferManager::uploadVertices(const void* data, size_t size) {
    if (size > MAX_VERTEX_SIZE) {
        LOGE("Vertex buffer overflow! Size %zu > %zu", size, MAX_VERTEX_SIZE);
        return 0;
    }
    int slot = m_currentSlot % m_ringSize;
    GLuint buffer = m_buffers[slot];
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferSubData(GL_ARRAY_BUFFER, 0, size, data);
    m_currentSlot++;
    m_currentBound = buffer;
    return buffer;
}

void BufferManager::bindBuffer(GLuint buffer) {
    if (m_currentBound != buffer) {
        glBindBuffer(GL_ARRAY_BUFFER, buffer);
        m_currentBound = buffer;
    }
}

void BufferManager::unbindBuffer() {
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    m_currentBound = 0;
}
#pragma once

#include <array>
#include <stack>
#include <cstdint>

namespace minecraft_renderer {

class MatrixStack {
public:
    MatrixStack();
    void push();
    void pop();
    void loadIdentity();
    void loadMatrix(const float* m);
    void multMatrix(const float* m);
    void translate(float x, float y, float z);
    void rotate(float angle, float x, float y, float z);
    void scale(float x, float y, float z);
    void frustum(float left, float right, float bottom, float top, float near, float far);
    void ortho(float left, float right, float bottom, float top, float near, float far);
    const float* getCurrent() const { return m_stack.top().data(); }
    void getCurrent(float* out) const;

private:
    std::stack<std::array<float, 16>> m_stack;
};

void mat4MulNeon(const float* a, const float* b, float* result);
void mat4Identity(float* m);
void mat4Translate(float* m, float x, float y, float z);
void mat4Scale(float* m, float x, float y, float z);

} // namespace minecraft_renderer
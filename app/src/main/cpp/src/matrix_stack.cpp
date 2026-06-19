#include "matrix_stack.h"
#include <cmath>
#include <cstring>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

using namespace minecraft_renderer;

MatrixStack::MatrixStack() {
    std::array<float, 16> ident;
    mat4Identity(ident.data());
    m_stack.push(ident);
}

void MatrixStack::push() {
    if (m_stack.size() < 32) {
        m_stack.push(m_stack.top());
    }
}

void MatrixStack::pop() {
    if (m_stack.size() > 1) {
        m_stack.pop();
    }
}

void MatrixStack::loadIdentity() {
    mat4Identity(m_stack.top().data());
}

void MatrixStack::loadMatrix(const float* m) {
    std::memcpy(m_stack.top().data(), m, sizeof(float) * 16);
}

void MatrixStack::multMatrix(const float* m) {
    float result[16];
    mat4MulNeon(m_stack.top().data(), m, result);
    std::memcpy(m_stack.top().data(), result, sizeof(float) * 16);
}

void MatrixStack::translate(float x, float y, float z) {
    float m[16];
    mat4Identity(m);
    mat4Translate(m, x, y, z);
    multMatrix(m);
}

void MatrixStack::rotate(float angle, float x, float y, float z) {
    float rad = angle * 0.0174532925f; // degrees to radians
    float c = cosf(rad), s = sinf(rad);
    float len = sqrtf(x*x + y*y + z*z);
    if (len == 0.0f) return;
    x /= len; y /= len; z /= len;
    float m[16] = {
        x*x*(1-c)+c,   x*y*(1-c)-z*s, x*z*(1-c)+y*s, 0,
        y*x*(1-c)+z*s, y*y*(1-c)+c,   y*z*(1-c)-x*s, 0,
        z*x*(1-c)-y*s, z*y*(1-c)+x*s, z*z*(1-c)+c,   0,
        0,             0,             0,             1
    };
    multMatrix(m);
}

void MatrixStack::scale(float x, float y, float z) {
    float m[16];
    mat4Identity(m);
    mat4Scale(m, x, y, z);
    multMatrix(m);
}

void MatrixStack::frustum(float left, float right, float bottom, float top, float near, float far) {
    float m[16] = {
        2*near/(right-left), 0,                   (right+left)/(right-left), 0,
        0,                   2*near/(top-bottom), (top+bottom)/(top-bottom), 0,
        0,                   0,                   -(far+near)/(far-near),    -2*far*near/(far-near),
        0,                   0,                   -1,                        0
    };
    multMatrix(m);
}

void MatrixStack::ortho(float left, float right, float bottom, float top, float near, float far) {
    float m[16] = {
        2/(right-left), 0,               0,                -(right+left)/(right-left),
        0,              2/(top-bottom),  0,                -(top+bottom)/(top-bottom),
        0,              0,               -2/(far-near),    -(far+near)/(far-near),
        0,              0,               0,                1
    };
    multMatrix(m);
}

void MatrixStack::getCurrent(float* out) const {
    std::memcpy(out, m_stack.top().data(), sizeof(float) * 16);
}

void mat4Identity(float* m) {
    std::memset(m, 0, sizeof(float) * 16);
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

void mat4Translate(float* m, float x, float y, float z) {
    m[12] = x; m[13] = y; m[14] = z;
}

void mat4Scale(float* m, float x, float y, float z) {
    m[0] = x; m[5] = y; m[10] = z;
}

#ifdef __ARM_NEON
void mat4MulNeon(const float* a, const float* b, float* result) {
    float32x4_t row0 = vld1q_f32(a);
    float32x4_t row1 = vld1q_f32(a + 4);
    float32x4_t row2 = vld1q_f32(a + 8);
    float32x4_t row3 = vld1q_f32(a + 12);
    for (int i = 0; i < 4; ++i) {
        float32x4_t b_col = vld1q_f32(b + i * 4);
        vst1q_f32(result + i * 4,
            vaddq_f32(
                vaddq_f32(
                    vmulq_f32(vdupq_n_f32(vgetq_lane_f32(row0, i)), b_col),
                    vmulq_f32(vdupq_n_f32(vgetq_lane_f32(row1, i)), b_col)
                ),
                vaddq_f32(
                    vmulq_f32(vdupq_n_f32(vgetq_lane_f32(row2, i)), b_col),
                    vmulq_f32(vdupq_n_f32(vgetq_lane_f32(row3, i)), b_col)
                )
            )
        );
    }
}
#else
void mat4MulNeon(const float* a, const float* b, float* result) {
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            result[i*4+j] = a[i*4+0]*b[0*4+j] + a[i*4+1]*b[1*4+j] +
                            a[i*4+2]*b[2*4+j] + a[i*4+3]*b[3*4+j];
        }
    }
}
#endif
#include "shader_generator.h"
#include "utils.h"
#include <fstream>
#include <filesystem>
#include <sstream>

using namespace minecraft_renderer;

ShaderGenerator::ShaderGenerator(bool useMediump) : m_useMediump(useMediump) {}

void ShaderGenerator::setCacheDir(const std::string& dir) {
    m_cacheDir = dir;
    if (!m_cacheDir.empty()) {
        std::filesystem::create_directories(m_cacheDir);
    }
}

GLuint ShaderGenerator::getOrCreateProgram(const std::string& signature) {
    auto it = m_programCache.find(signature);
    if (it != m_programCache.end()) return it->second;

    // Try binary load
    GLuint program = loadBinary(signature);
    if (program != 0) {
        m_programCache[signature] = program;
        return program;
    }

    // Compile from source
    program = compileFromSource(signature);
    if (program != 0) {
        saveBinary(program, signature);
        m_programCache[signature] = program;
    }
    return program;
}

GLuint ShaderGenerator::loadBinary(const std::string& key) {
    if (m_cacheDir.empty()) return 0;
    std::string path = m_cacheDir + "/" + std::to_string(crc32(key.data(), key.size())) + ".bin";
    if (!std::filesystem::exists(path)) return 0;

    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return 0;
    GLsizei length;
    file.read((char*)&length, sizeof(length));
    std::vector<char> binary(length);
    file.read(binary.data(), length);
    file.close();

    GLuint program = glCreateProgram();
    glProgramBinary(program, GL_PROGRAM_BINARY_GLES, binary.data(), length);
    GLint status;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    if (status == GL_TRUE) {
        LOGI("Loaded binary shader: %s", path.c_str());
        return program;
    }
    glDeleteProgram(program);
    return 0;
}

bool ShaderGenerator::saveBinary(GLuint program, const std::string& key) {
    if (m_cacheDir.empty()) return false;
    GLsizei binLen;
    GLenum binFormat;
    glGetProgramiv(program, GL_PROGRAM_BINARY_LENGTH, &binLen);
    if (binLen <= 0) return false;

    std::vector<char> binary(binLen);
    glGetProgramBinary(program, binLen, &binLen, &binFormat, binary.data());
    std::string path = m_cacheDir + "/" + std::to_string(crc32(key.data(), key.size())) + ".bin";
    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) return false;
    file.write((char*)&binLen, sizeof(binLen));
    file.write(binary.data(), binLen);
    file.close();
    LOGI("Saved binary shader: %s", path.c_str());
    return true;
}

GLuint ShaderGenerator::compileFromSource(const std::string& signature) {
    std::string vsrc = buildVertexShader();
    std::string fsrc = buildFragmentShader();

    GLuint vsh = compileShader(GL_VERTEX_SHADER, vsrc);
    GLuint fsh = compileShader(GL_FRAGMENT_SHADER, fsrc);
    if (!vsh || !fsh) return 0;

    GLuint program = glCreateProgram();
    glAttachShader(program, vsh);
    glAttachShader(program, fsh);
    glLinkProgram(program);

    GLint linked;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[512];
        glGetProgramInfoLog(program, 512, nullptr, log);
        LOGE("Link error: %s", log);
        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vsh);
    glDeleteShader(fsh);
    return program;
}

GLuint ShaderGenerator::compileShader(GLenum type, const std::string& src) {
    GLuint shader = glCreateShader(type);
    const char* srcPtr = src.c_str();
    glShaderSource(shader, 1, &srcPtr, nullptr);
    glCompileShader(shader);
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[512];
        glGetShaderInfoLog(shader, 512, nullptr, log);
        LOGE("Shader compile error: %s", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

std::string ShaderGenerator::buildVertexShader() {
    std::stringstream ss;
    ss << "#version 300 es\n";
    if (m_useMediump) ss << "precision mediump float;\n";
    ss << "uniform mat4 u_modelView;\n";
    ss << "uniform mat4 u_projection;\n";
    ss << "uniform mat4 u_textureMatrix;\n";
    ss << "in vec3 a_position;\n";
    ss << "in vec3 a_normal;\n";
    ss << "in vec2 a_texCoord;\n";
    ss << "in vec4 a_color;\n";
    ss << "out vec3 v_normal;\n";
    ss << "out vec2 v_texCoord;\n";
    ss << "out vec4 v_color;\n";
    ss << "void main() {\n";
    ss << "  vec4 pos = u_modelView * vec4(a_position, 1.0);\n";
    ss << "  gl_Position = u_projection * pos;\n";
    ss << "  v_normal = mat3(u_modelView) * a_normal;\n";
    ss << "  v_texCoord = (u_textureMatrix * vec4(a_texCoord, 0.0, 1.0)).xy;\n";
    ss << "  v_color = a_color;\n";
    ss << "}\n";
    return ss.str();
}

std::string ShaderGenerator::buildFragmentShader() {
    std::stringstream ss;
    ss << "#version 300 es\n";
    if (m_useMediump) ss << "precision mediump float;\n";
    else ss << "precision highp float;\n";
    ss << "in vec3 v_normal;\n";
    ss << "in vec2 v_texCoord;\n";
    ss << "in vec4 v_color;\n";
    ss << "out vec4 fragColor;\n";
    ss << "uniform sampler2D u_texture;\n";
    ss << "void main() {\n";
    ss << "  vec4 texColor = texture(u_texture, v_texCoord);\n";
    ss << "  fragColor = texColor * v_color;\n";
    ss << "}\n";
    return ss.str();
}

void ShaderGenerator::saveCache() { /* individual binaries already saved */ }
void ShaderGenerator::loadCache() { /* loaded per-program lazily */ }
#pragma once

#include <GLES3/gl3.h>
#include <string>
#include <unordered_map>
#include <memory>
#include <vector>

namespace minecraft_renderer {

class ShaderGenerator {
public:
    explicit ShaderGenerator(bool useMediump);
    ~ShaderGenerator();

    void setCacheDir(const std::string& dir);
    GLuint getOrCreateProgram(const std::string& signature);
    void saveCache();
    void loadCache();

private:
    GLuint compileFromSource(const std::string& signature);
    GLuint compileShader(GLenum type, const std::string& src);
    std::string buildVertexShader();
    std::string buildFragmentShader();
    bool saveBinary(GLuint program, const std::string& key);
    GLuint loadBinary(const std::string& key);

    std::unordered_map<std::string, GLuint> m_programCache;
    std::unordered_map<std::string, std::string> m_shaderSignatures;
    std::string m_cacheDir;
    bool m_useMediump;
};

} // namespace minecraft_renderer
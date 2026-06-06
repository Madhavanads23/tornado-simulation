#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <string>

using GLuint = unsigned int;

class TextRenderer {
public:
    TextRenderer();
    ~TextRenderer();

    // Initialize renderer with glyph pixel size (e.g., 16)
    void init(int glyphSize);

    // Render a string at screen position (pixel coordinates, bottom-left origin)
    // Color is RGB float values in [0,1]
    void render_text(const std::string& text,
                     const glm::vec2& pos,
                     const glm::vec3& color);

private:
    void create_shader();
    void create_texture();

    GLuint shaderProgram_ = 0;
    GLuint tex_ = 0;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    int glyphSize_ = 0;
};

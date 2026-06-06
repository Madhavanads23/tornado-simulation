#include "utils/text_renderer.hpp"

#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>

// Simple 5x5 bitmap font for ASCII 32..126 (95 characters)
// Each byte encodes one row (LSB is leftmost pixel)
static const uint8_t FONT_DATA[95][5] = {
    // Space (32)
    {0x00,0x00,0x00,0x00,0x00},
    // !
    {0x04,0x04,0x04,0x00,0x04},
    // "
    {0x0A,0x0A,0x00,0x00,0x00},
    // #
    {0x0A,0x1F,0x0A,0x1F,0x0A},
    // $
    {0x07,0x0E,0x07,0x0E,0x07},
    // %
    {0x19,0x0C,0x06,0x13,0x00},
    // &
    {0x0D,0x12,0x0D,0x12,0x09},
    // '
    {0x04,0x04,0x00,0x00,0x00},
    // (
    {0x02,0x04,0x04,0x04,0x02},
    // )
    {0x08,0x04,0x04,0x04,0x08},
    // *
    {0x00,0x0A,0x04,0x0A,0x00},
    // +
    {0x00,0x04,0x0E,0x04,0x00},
    // ,
    {0x00,0x00,0x00,0x04,0x08},
    // -
    {0x00,0x00,0x0E,0x00,0x00},
    // .
    {0x00,0x00,0x00,0x04,0x00},
    // /
    {0x01,0x02,0x04,0x08,0x10},
    // 0
    {0x0E,0x13,0x15,0x19,0x0E},
    // 1
    {0x04,0x0C,0x04,0x04,0x0E},
    // 2
    {0x0E,0x11,0x06,0x08,0x1F},
    // 3
    {0x1F,0x02,0x04,0x11,0x0E},
    // 4
    {0x02,0x06,0x0A,0x1F,0x02},
    // 5
    {0x1F,0x10,0x1E,0x01,0x1E},
    // 6
    {0x07,0x08,0x1E,0x11,0x0E},
    // 7
    {0x1F,0x01,0x02,0x04,0x04},
    // 8
    {0x0E,0x11,0x0E,0x11,0x0E},
    // 9
    {0x0E,0x11,0x0F,0x01,0x0E},
    // :
    {0x00,0x04,0x00,0x04,0x00},
    // ;
    {0x00,0x04,0x00,0x04,0x08},
    // <
    {0x02,0x04,0x08,0x04,0x02},
    // =
    {0x00,0x0E,0x00,0x0E,0x00},
    // >
    {0x08,0x04,0x02,0x04,0x08},
    // ?
    {0x0E,0x11,0x02,0x00,0x04},
    // @
    {0x0E,0x13,0x1D,0x10,0x0E},
    // A
    {0x0E,0x11,0x1F,0x11,0x11},
    // B
    {0x1E,0x11,0x1E,0x11,0x1E},
    // C
    {0x0E,0x10,0x10,0x10,0x0E},
    // D
    {0x1C,0x12,0x11,0x12,0x1C},
    // E
    {0x1F,0x10,0x1E,0x10,0x1F},
    // F
    {0x1F,0x10,0x1E,0x10,0x10},
    // G
    {0x0E,0x10,0x17,0x11,0x0F},
    // H
    {0x11,0x11,0x1F,0x11,0x11},
    // I
    {0x0E,0x04,0x04,0x04,0x0E},
    // J
    {0x07,0x02,0x02,0x12,0x0C},
    // K
    {0x11,0x12,0x1C,0x12,0x11},
    // L
    {0x10,0x10,0x10,0x10,0x1F},
    // M
    {0x11,0x1B,0x15,0x11,0x11},
    // N
    {0x11,0x19,0x15,0x13,0x11},
    // O
    {0x0E,0x11,0x11,0x11,0x0E},
    // P
    {0x1E,0x11,0x1E,0x10,0x10},
    // Q
    {0x0E,0x11,0x11,0x15,0x0E},
    // R
    {0x1E,0x11,0x1E,0x12,0x11},
    // S
    {0x0F,0x10,0x0E,0x01,0x1E},
    // T
    {0x1F,0x04,0x04,0x04,0x04},
    // U
    {0x11,0x11,0x11,0x11,0x0E},
    // V
    {0x11,0x11,0x11,0x0A,0x04},
    // W
    {0x11,0x11,0x15,0x1B,0x11},
    // X
    {0x11,0x0A,0x04,0x0A,0x11},
    // Y
    {0x11,0x0A,0x04,0x04,0x04},
    // Z
    {0x1F,0x02,0x04,0x08,0x1F},
    // [
    {0x0C,0x08,0x08,0x08,0x0C},
    // \
    {0x10,0x08,0x04,0x02,0x01},
    // ]
    {0x03,0x01,0x01,0x01,0x03},
    // ^
    {0x04,0x0A,0x11,0x00,0x00},
    // _
    {0x00,0x00,0x00,0x00,0x1F},
    // `
    {0x08,0x04,0x00,0x00,0x00},
    // a
    {0x00,0x0E,0x01,0x0F,0x0F},
    // b
    {0x10,0x1E,0x11,0x11,0x1E},
    // c
    {0x00,0x0F,0x10,0x10,0x0F},
    // d
    {0x01,0x0F,0x11,0x11,0x0F},
    // e
    {0x0E,0x11,0x1F,0x10,0x0E},
    // f
    {0x06,0x08,0x1E,0x08,0x08},
    // g
    {0x0F,0x11,0x0F,0x01,0x0E},
    // h
    {0x10,0x1E,0x11,0x11,0x11},
    // i
    {0x04,0x00,0x0C,0x04,0x0E},
    // j
    {0x02,0x00,0x06,0x02,0x12},
    // k
    {0x10,0x12,0x1C,0x12,0x11},
    // l
    {0x0C,0x04,0x04,0x04,0x0E},
    // m
    {0x00,0x1B,0x15,0x15,0x15},
    // n
    {0x00,0x1E,0x11,0x11,0x11},
    // o
    {0x00,0x0E,0x11,0x11,0x0E},
    // p
    {0x00,0x1E,0x11,0x1E,0x10},
    // q
    {0x00,0x0F,0x11,0x0F,0x01},
    // r
    {0x00,0x1B,0x14,0x10,0x10},
    // s
    {0x00,0x0F,0x10,0x0E,0x1F},
    // t
    {0x08,0x1E,0x08,0x08,0x06},
    // u
    {0x00,0x11,0x11,0x13,0x0D},
    // v
    {0x00,0x11,0x11,0x0A,0x04},
    // w
    {0x00,0x11,0x15,0x1B,0x11},
    // x
    {0x00,0x11,0x0A,0x04,0x0A},
    // y
    {0x00,0x11,0x0F,0x01,0x0E},
    // z
    {0x00,0x1F,0x04,0x08,0x1F},
    // {
    {0x02,0x04,0x04,0x08,0x04},
    // |
    {0x04,0x04,0x04,0x04,0x04},
    // }
    {0x08,0x04,0x04,0x02,0x04},
    // ~
    {0x00,0x00,0x09,0x06,0x00}
};

static const char* VERTEX_SHADER_SRC = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTex;
out vec2 TexCoord;
uniform mat4 projection;
void main() {
    gl_Position = projection * vec4(aPos, 0.0, 1.0);
    TexCoord = aTex;
}
)";

static const char* FRAGMENT_SHADER_SRC = R"(
#version 330 core
in vec2 TexCoord;
out vec4 FragColor;
uniform sampler2D text;
uniform vec3 textColor;
void main() {
    float alpha = texture(text, TexCoord).r;
    FragColor = vec4(textColor, alpha);
}
)";

TextRenderer::TextRenderer() {
    // empty
}

TextRenderer::~TextRenderer() {
    if (shaderProgram_) glDeleteProgram(shaderProgram_);
    if (tex_) glDeleteTextures(1, &tex_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
}

void TextRenderer::create_shader() {
    GLuint vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &VERTEX_SHADER_SRC, nullptr);
    glCompileShader(vertex);
    GLint success; glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512]; glGetShaderInfoLog(vertex, 512, nullptr, infoLog);
        std::cerr << "Vertex shader compile error: " << infoLog << std::endl;
    }
    GLuint fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &FRAGMENT_SHADER_SRC, nullptr);
    glCompileShader(fragment);
    glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512]; glGetShaderInfoLog(fragment, 512, nullptr, infoLog);
        std::cerr << "Fragment shader compile error: " << infoLog << std::endl;
    }
    shaderProgram_ = glCreateProgram();
    glAttachShader(shaderProgram_, vertex);
    glAttachShader(shaderProgram_, fragment);
    glLinkProgram(shaderProgram_);
    glGetProgramiv(shaderProgram_, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512]; glGetProgramInfoLog(shaderProgram_, 512, nullptr, infoLog);
        std::cerr << "Shader program link error: " << infoLog << std::endl;
    }
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

void TextRenderer::create_texture() {
    const int glyphW = 5;
    const int glyphH = 5;
    const int cols = 95;
    const int texW = glyphW * cols;
    const int texH = glyphH;
    std::vector<unsigned char> texData(texW * texH, 0);
    for (int i = 0; i < cols; ++i) {
        for (int row = 0; row < glyphH; ++row) {
            uint8_t bits = FONT_DATA[i][row];
            for (int col = 0; col < glyphW; ++col) {
                bool on = bits & (1 << (4 - col));
                // Flip vertically so the top row (row 0) goes to the top of the texture
                texData[((glyphH - 1 - row) * texW) + i * glyphW + col] = on ? 255 : 0;
            }
        }
    }
    glGenTextures(1, &tex_);
    glBindTexture(GL_TEXTURE_2D, tex_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, texW, texH, 0, GL_RED, GL_UNSIGNED_BYTE, texData.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void TextRenderer::init(int glyphSize) {
    glyphSize_ = glyphSize;
    create_shader();
    create_texture();
    // VAO/VBO setup for a quad (2 triangles)
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, nullptr, GL_DYNAMIC_DRAW);
    // attribute 0: position (x, y)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4, (void*)0);
    // attribute 1: texcoord (u, v)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4, (void*)(sizeof(float) * 2));
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void TextRenderer::render_text(const std::string& text, const glm::vec2& pos, const glm::vec3& color) {
    if (!shaderProgram_) return;
    glUseProgram(shaderProgram_);

    // Save OpenGL states that we will modify
    GLboolean blend_enabled = glIsEnabled(GL_BLEND);
    GLboolean depth_enabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean cull_enabled = glIsEnabled(GL_CULL_FACE);
    GLint blend_src, blend_dst;
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &blend_src);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &blend_dst);

    // Set states for rendering translucent 2D text overlay
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    // Orthographic projection for window size 1920x1080 (hard‑coded for this demo)
    glm::mat4 proj = glm::ortho(0.0f, 1920.0f, 0.0f, 1080.0f);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram_, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(shaderProgram_, "textColor"), 1, glm::value_ptr(color));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex_);
    glUniform1i(glGetUniformLocation(shaderProgram_, "text"), 0);

    glBindVertexArray(vao_);
    float x = pos.x;
    float y = pos.y;
    const float scale = static_cast<float>(glyphSize_);
    const float texW = 5.0f * 95.0f; // total width in texels
    const float texH = 5.0f;
    for (char ch : text) {
        if (ch < 32 || ch > 126) continue;
        int idx = ch - 32;
        float u0 = (idx * 5.0f) / texW;
        float u1 = (idx * 5.0f + 5.0f) / texW;
        float v0 = 0.0f;
        float v1 = 1.0f; // texH == 5, so v1 = 5/5 = 1
        // quad vertices (two triangles)
        float vertices[6 * 4] = {
            // x,    y,        u,   v
            x,         y,          u0, v0,
            x + scale, y,          u1, v0,
            x + scale, y + scale,  u1, v1,

            x,         y,          u0, v0,
            x + scale, y + scale,  u1, v1,
            x,         y + scale,  u0, v1
        };
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        x += scale; // advance cursor
    }
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);

    // Restore modified OpenGL states
    if (!blend_enabled) {
        glDisable(GL_BLEND);
    } else {
        glBlendFunc(blend_src, blend_dst);
    }
    if (depth_enabled) {
        glEnable(GL_DEPTH_TEST);
    }
    if (cull_enabled) {
        glEnable(GL_CULL_FACE);
    }
}

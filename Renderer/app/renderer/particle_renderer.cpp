#include "./particle_renderer.hpp"
#include "./shader_header.hpp"
#include "glcore/framebuffer.hpp"
#include "glcore/rasterizer.hpp"
#include "glcore/context.hpp"
#include <iostream>

auto get_shader_code() -> std::pair<std::string, std::string>
{
    const auto vertex_shader1 =  R"( layout (location = 0)  in vec3 position;
                                layout (location = 1)  in vec3 color;
                                uniform mat4 mvp;
                                out vec3 VColor;
                                void main(void)
                                {                
                                    gl_Position = mvp * vec4(position, 1.0);  
                                    VColor = color;
                                } )";

    const auto frag_shader1 =   R"( in vec3 VColor;
                                uniform vec4 m_col;
                                out vec4 color;     
                                void main(void) 
                                {  
                                    // color = m_col;  
                                    color = vec4(VColor, 1.0);
                                } )";
                                
    return {vertex_shader1, frag_shader1};
}    

ParticleRenderer::ParticleRenderer(Window  &window_)
    :_window{window_}
    ,_vert_arrays{[]() -> std::vector<Vert_Arr>
    {
        using namespace nitros;
        #if !defined(__EMSCRIPTEN__)
            glcore::load_context(glfwGetProcAddress);
        #endif
        return {};
    }()}
    ,_srt{ glm::vec3{1,1,1}, glm::vec3{0, 0, 0}, glm::vec3{0, 0, 0} }
    ,_shader{[]()
    {
        auto [vertex_shader1, frag_shader1] = get_shader_code();
        auto shader = std::make_unique<nitros::glcore::Shader>(vert_header + vertex_shader1, frag_header + frag_shader1);
        return shader;
    }()}
{
    using namespace nitros;

    auto&& raster = glcore::Rasterizer::get_instance();
    raster.set_cull_face(glcore::Rasterizer::cull::front_and_back);
    raster.set_polygonMode(glcore::Rasterizer::polygonMode::fill);
    raster.set_point_size(5);

    std::cout<< glcore::get_renderer() << std::endl;;
    _window.camera.Position = {0, 0, 4};
}

auto ParticleRenderer::insert_vertex_meshes(Vert_Arr  &&vao) -> std::size_t
{
    _vert_arrays.push_back(std::move(vao));
    return _vert_arrays.size() - 1;
}

void ParticleRenderer::render()
{
    using namespace nitros;

    auto&& frame_buffer = glcore::FrameBuffer::get_default();
    frame_buffer.bind();
    frame_buffer.clear_color({0.1f, 0.1, 0.1, 0.0f});
    frame_buffer.clear_depth();

    auto delta_time = Time2::delta_time();
    float dt = delta_time.count() / 1000.0f;

    auto&& srt = _srt;

    srt.rotate.y += (glm::radians(10.f)*dt);
    auto model = model_matrix(srt);

    _shader->use();
    auto&& cam    = _window.camera;
    auto view_mat = cam.GetViewMatrix();

    auto [width, height] = _window.window_dim();

    auto _fovy      = 45.0f;
    auto near_plane = 0.1f;
    auto far_plane  = 200.0f;
    auto projection = perspective_projection_matrix(_fovy, static_cast<float>(width), static_cast<float>(height), near_plane, far_plane);

    _shader->set_uniform_matrix4fv("mvp", projection * view_mat *  model);

    for(auto&& vao : _vert_arrays)
    {
        // _shader->set_uniform("m_col", vao.col_val);
        vao.vert_array->draw();
    }

    return ;
}

auto ParticleRenderer::is_key_pressed(int  glfw_key) -> bool
{
    return glfwGetKey(_window.window, glfw_key) == GLFW_PRESS;
}
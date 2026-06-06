/*----------------------------------------------------------------------------------------------------
Copyright © 2017-2020 Janakiraman Sankara Narayanan (johny.manasee@gmail.com). All Rights Reserved.
----------------------------------------------------------------------------------------------------*/

#include "renderer/window_wrapper.hpp"
#include "renderer/particle_renderer.hpp"
#include "particle_updater/ParticleSystem_3.hpp"
#include "utilities/rand/rand.hpp"
#include "utilities/data/vecs.hpp"
#include <glm/glm.hpp>

#include "renderer/objs/creator.hpp"
#include "renderer/transforms/transform.hpp"
// #include "camera/camera.hpp"

#include <iostream>
#include <thread>
#include <cstdint>
#include <random>
#include <memory>



namespace nitros
{
    auto generate_cube_lines(const utils::vec3f  &bounds) -> std::tuple< std::vector<utils::vec3f>, std::vector<utils::vec3f>, std::vector<utils::vec2Ui> >
    {
        auto pos = std::vector<utils::vec3f> {
            {-1, 2, -1}, // 0: Back-Top-Left
            { 1, 2, -1}, // 1: Back-Top-Right
            { 1,-1, -1}, // 2: Back-Bottom-Right
            {-1,-1, -1}, // 3: Back-Bottom-Left

            {-1, 2,  1}, // 4: Front-Top-Left
            { 1, 2,  1}, // 5: Front-Top-Right
            { 1,-1,  1}, // 6: Front-Bottom-Right
            {-1,-1,  1}, // 7: Front-Bottom-Left
        };

        auto col = std::vector<utils::vec3f> {
            { 1, 0, 0}, // 0: Back-Top-Left
            { 1, 0, 0}, // 1: Back-Top-Right
            { 1, 0, 0}, // 2: Back-Bottom-Right
            { 1, 0, 0}, // 3: Back-Bottom-Left

            { 1, 0, 0}, // 4: Front-Top-Left
            { 1, 0, 0}, // 5: Front-Top-Right
            { 1, 0, 0}, // 6: Front-Bottom-Right
            { 1, 0, 0}, // 7: Front-Bottom-Left
        };

        auto ins = std::vector<utils::vec2Ui> {
            // Back face
            {0, 1}, {1, 2}, {2, 3}, {3, 0},
            // Front face
            {4, 5}, {5, 6}, {6, 7}, {7, 4},
            // Connecting edges
            {0, 4}, {1, 5}, {2, 6}, {3, 7}
        };

        return {pos, col, ins};
    }

    std::vector<utils::vec3f> base_positions;

    auto generate_obstacles_particles() 
        -> std::pair<std::vector<utils::vec3f>, std::vector<utils::vec3f>>
    {
        std::vector<utils::vec3f> positions;
        std::vector<utils::vec3f> colors;
        
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> dis(-1.0f, 1.0f);
        
        // Define obstacles matching ParticleSystem_3.hpp
        struct ObstacleData {
            glm::vec3 position;
            float radius;
            bool is_tree;
        };
        std::vector<ObstacleData> obs_list = {
            { {0.7f, -0.8f, 0.7f}, 0.2f, false },    // Mountain 1
            { {-0.7f, -0.5f, -0.7f}, 0.15f, true },  // Tree 1
            { {0.0f, -0.7f, 0.8f}, 0.3f, false },    // Mountain 2
            { {0.7f, -0.5f, -0.7f}, 0.15f, true },   // Tree 2
            { {-0.7f, -0.5f, 0.7f}, 0.15f, true },   // Tree 3
            { {0.5f, -0.5f, -0.5f}, 0.15f, true },   // Tree 4 (new)
            { {-0.5f, -0.5f, 0.5f}, 0.15f, true }    // Tree 5 (new)
        };
        
        for (const auto& obs : obs_list) {
            if (obs.is_tree) {
                // Trunk: cylinder of particles going down to the ground (y = -1.0f)
                float trunk_base_y = -1.0f;
                float trunk_top_y = obs.position.y;
                int trunk_particles = 100;
                for (int p = 0; p < trunk_particles; ++p) {
                    float t = static_cast<float>(p) / trunk_particles;
                    float y = trunk_base_y + t * (trunk_top_y - trunk_base_y);
                    float angle = dis(gen) * 3.14159f;
                    float r = 0.02f * (dis(gen) + 1.0f) * 0.5f;
                    float x = obs.position.x + r * cos(angle);
                    float z = obs.position.z + r * sin(angle);
                    positions.push_back({x, y, z});
                    // Brown trunk color: (0.4f, 0.25f, 0.15f)
                    float val = (dis(gen) + 1.0f) * 0.5f;
                    colors.push_back({0.4f + val * 0.05f, 0.25f + val * 0.03f, 0.15f});
                }
                
                // Canopy: sphere centered at tree position (y = -0.5f)
                int canopy_particles = 250;
                for (int p = 0; p < canopy_particles; ++p) {
                    float u = (dis(gen) + 1.0f) * 0.5f;
                    float v = (dis(gen) + 1.0f) * 0.5f;
                    float theta = u * 2.0f * 3.14159f;
                    float phi = acos(2.0f * v - 1.0f);
                    float r = obs.radius * pow((dis(gen) + 1.0f) * 0.5f, 0.333f);
                    
                    float x = obs.position.x + r * sin(phi) * cos(theta);
                    float y = obs.position.y + r * sin(phi) * sin(theta);
                    float z = obs.position.z + r * cos(phi);
                    
                    positions.push_back({x, y, z});
                    // Green foliage: (0.1f, 0.6f, 0.2f)
                    float val = (dis(gen) + 1.0f) * 0.5f;
                    colors.push_back({0.1f + val * 0.05f, 0.6f + val * 0.15f, 0.2f});
                }
            } else {
                // Mountain: cone centered at obs.position (X and Z) resting on the ground y = -1.0
                float h = obs.radius * 2.5f;
                int mountain_particles = 200;
                for (int p = 0; p < mountain_particles; ++p) {
                    float t = static_cast<float>(p) / mountain_particles;
                    float y = -1.0f + t * h;
                    float tapered_r = obs.radius * (1.0f - t);
                    
                    float angle = dis(gen) * 3.14159f;
                    float r = tapered_r * sqrtf((dis(gen) + 1.0f) * 0.5f);
                    float x = obs.position.x + r * cos(angle);
                    float z = obs.position.z + r * sin(angle);
                    
                    positions.push_back({x, y, z});
                    if (t > 0.7f) {
                        // Snow capped peak
                        colors.push_back({0.95f, 0.95f, 0.95f});
                    } else {
                        // Gray mountain rock
                        float val = (dis(gen) + 1.0f) * 0.5f;
                        colors.push_back({0.4f + val * 0.08f, 0.4f + val * 0.08f, 0.42f + val * 0.08f});
                    }
                }
            }
        }
        
        base_positions = positions;
        return {positions, colors};
    }
} // namespace nitros

int main(int argc, char const *argv[])
{
    try {
        auto window = Window{1920, 1080};
        if (!window.window) {
            std::cerr << "Error: GLFW Window could not be created. Exiting." << std::endl;
#ifdef _WIN32
            system("pause");
#endif
            return 1;
        }

        using namespace nitros;
        using namespace std::string_literals;

        std::cout << "[1/6] CUDA device selected" << std::endl;
        CUDA_CHECK( cudaSetDevice(0) );
        std::cout << "[2/6] ParticleRenderer init..." << std::endl;
        auto particle_renderer = ParticleRenderer{window};
        std::cout << "[2/6] ParticleRenderer ready" << std::endl;

    auto creator = Creator::get_instance();
    auto cube = creator.indexed_cube2({2, 2, 2}, {2, 2, 2});

    // Setting Mesh Object 1
    std::cout << "[3/6] Setting up boundary wireframe VAO..." << std::endl;
    auto vao = std::make_unique<nitros::glcore::VertexArray>();
    auto [pos, col, ind] = generate_cube_lines({2, 2, 2});
    vao->buffers[0] = [&]() 
    {
        auto buf_ = std::make_shared<glcore::Buffer>();
        buf_->write_data(pos);
        return buf_;
    }() ;
    vao->buffers[1] = [&]() 
    {
        auto buf_ = std::make_shared<glcore::Buffer>();
        buf_->write_data(col);
        return buf_;
    }() ;
    vao->index = [&]() 
    {
        auto buf_ = std::make_shared<glcore::Buffer>();
        buf_->write_data(ind);
        return buf_;
    }() ;
    vao->bind();
    vao->set_draw_mode(nitros::glcore::VertexArray::draw_mode::line);

    particle_renderer.insert_vertex_meshes(
        ParticleRenderer::Vert_Arr{
            .vert_array = std::move(vao),
        } );

    // Setting Mesh Object 2 (Tornado Particles)
    std::cout << "[4/6] Setting up particle system..." << std::endl;
    auto vao_2 = std::make_unique<nitros::glcore::VertexArray>();
    auto particle_system = cudatr::ParticleSystem{vao_2.get(), true};

    auto rand_gen = [&ps = particle_system, vo= vao_2.get()]() 
    {
        // Moderate particle count for clear motion
        ps.generate_random(250, {0.8, 0.8, 0.8});
        vo->bind();
        return ;
    };

    std::cout << "[4/6] Generating random particles..." << std::endl;
    rand_gen();
    std::cout << "[4/6] Particles ready" << std::endl;
    vao_2->set_draw_mode(nitros::glcore::VertexArray::draw_mode::points);
    particle_renderer.insert_vertex_meshes(
        ParticleRenderer::Vert_Arr{
            .vert_array = std::move(vao_2),
        } );

    // Setting Mesh Object 3 (Obstacles: Rocks and Trees as Particle Clusters)
    std::cout << "[5/6] Setting up environment obstacles..." << std::endl;
    auto vao_3 = std::make_unique<nitros::glcore::VertexArray>();
    auto vao_3_ptr = vao_3.get();
    auto [obs_pos, obs_col] = generate_obstacles_particles();
    vao_3->buffers[0] = [&]() 
    {
        auto buf_ = std::make_shared<glcore::Buffer>();
        buf_->write_data(obs_pos);
        return buf_;
    }();
    vao_3->buffers[1] = [&]() 
    {
        auto buf_ = std::make_shared<glcore::Buffer>();
        buf_->write_data(obs_col);
        return buf_;
    }();
    vao_3->bind();
    vao_3->set_draw_mode(nitros::glcore::VertexArray::draw_mode::points);
    particle_renderer.insert_vertex_meshes(
        ParticleRenderer::Vert_Arr{
            .vert_array = std::move(vao_3),
        } );

    auto t1 = std::chrono::steady_clock::now();
    bool was_active = false;

    std::cout << "[6/6] Entering render loop. Window should be visible now..." << std::endl;
    // loop
    window.run([&]()
    {   
        if(particle_renderer.is_key_pressed(GLFW_KEY_R) == GLFW_PRESS) {
            rand_gen();
        }

        // ============================================
        // 🆕 ADDED SECTION: AIR SPEED / WIND CONTROLS
        // ============================================
        if (particle_renderer.is_key_pressed(GLFW_KEY_PAGE_UP) == GLFW_PRESS) {
            float speed = particle_system.get_swirl_strength();
            particle_system.set_swirl_strength(std::min(speed + 0.2f, 40.0f));
        }
        if (particle_renderer.is_key_pressed(GLFW_KEY_PAGE_DOWN) == GLFW_PRESS) {
            float speed = particle_system.get_swirl_strength();
            particle_system.set_swirl_strength(std::max(speed - 0.2f, 5.0f));
        }

        float speed = particle_system.get_swirl_strength();
        bool is_active = (speed >= 25.0f);
        if (is_active != was_active)
        {
            was_active = is_active;
            if (is_active)
            {
                std::cout << "\n============================================================" << std::endl;
                std::cout << " TORNADO STATUS: ACTIVE (Swirl Strength: " << speed << ")" << std::endl;
                std::cout << "  - Orange Crate: SUCKED IN & SWIRLING (Cyan/Blue & Orange)" << std::endl;
                std::cout << "  - Red Barrel:   SUCKED IN & SWIRLING (Cyan/Blue & Red)" << std::endl;
                std::cout << "============================================================\n" << std::endl;
            }
            else
            {
                std::cout << "\n============================================================" << std::endl;
                std::cout << " TORNADO STATUS: DORMANT (Swirl Strength: " << speed << ")" << std::endl;
                std::cout << "  - Orange Crate: RESTING on ground (Front-Right Corner)" << std::endl;
                std::cout << "  - Red Barrel:   RESTING on ground (Back-Left Corner)" << std::endl;
                std::cout << "============================================================\n" << std::endl;
            }
        }

        // ============================================
        // 🆕 ADDED SECTION: TREE BENDING/SWAY UPDATE
        // ============================================
        auto current_positions = base_positions;
        float time = glfwGetTime();
        float swirl = particle_system.get_swirl_strength();
        float bend_factor = fmaxf(0.0f, (swirl - 15.0f) / 25.0f);
        
        struct LocalObstacleData {
            glm::vec3 position;
            bool is_tree;
        };
        std::vector<LocalObstacleData> local_obs = {
            { {0.7f, -0.8f, 0.7f}, false },    // Mountain 1
            { {-0.7f, -0.5f, -0.7f}, true },   // Tree 1
            { {0.0f, -0.7f, 0.8f}, false },    // Mountain 2
            { {0.7f, -0.5f, -0.7f}, true },    // Tree 2
            { {-0.7f, -0.5f, 0.7f}, true },    // Tree 3
            { {0.5f, -0.5f, -0.5f}, true },    // Tree 4
            { {-0.5f, -0.5f, 0.5f}, true }     // Tree 5
        };
        
        size_t p_idx = 0;
        for (const auto& obs : local_obs) {
            if (obs.is_tree) {
                glm::vec3 diff = obs.position - glm::vec3(0.0f);
                float radius_xz = sqrtf(diff.x * diff.x + diff.z * diff.z);
                glm::vec3 tangent = glm::vec3(0.0f);
                if (radius_xz > 0.001f) {
                    tangent = glm::vec3(-diff.z / radius_xz, 0.0f, diff.x / radius_xz);
                }
                
                float sway = sinf(time * (5.0f + swirl * 0.8f)) * 0.06f * bend_factor;
                
                int num_tree_particles = 350; // trunk (100) + canopy (250)
                for (int p = 0; p < num_tree_particles; ++p) {
                    float y = base_positions[p_idx][1];
                    float height_factor = (y - (-1.0f)) / 1.5f;
                    height_factor = fmaxf(0.0f, height_factor);
                    
                    glm::vec3 offset = tangent * (bend_factor * 0.16f + sway) * height_factor;
                    
                    current_positions[p_idx][0] = base_positions[p_idx][0] + offset.x;
                    current_positions[p_idx][1] = base_positions[p_idx][1] + offset.y;
                    current_positions[p_idx][2] = base_positions[p_idx][2] + offset.z;
                    p_idx++;
                }
            } else {
                int num_mountain_particles = 200;
                for (int p = 0; p < num_mountain_particles; ++p) {
                    p_idx++;
                }
            }
        }
        
        vao_3_ptr->buffers[0]->write_data(current_positions);

        // Update particle simulation
        particle_system.update();

        // Rendering
        particle_renderer.render();



        using namespace std::chrono_literals;
        std::this_thread::sleep_until(t1 + 10ms);
        t1 = std::chrono::steady_clock::now();
    });

    } catch (const std::exception& e) {
        std::cerr << "\nException caught: " << e.what() << std::endl;
#ifdef _WIN32
        system("pause");
#endif
        return 1;
    } catch (...) {
        std::cerr << "\nUnknown exception caught." << std::endl;
#ifdef _WIN32
        system("pause");
#endif
        return 1;
    }

    return 0;
}
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define APIENTRY
#define WINGDIAPI

#include "ParticleSystem_3.hpp"
#include <random>
#include <cmath>
#include <memory>
#include <iostream>
#include <stdexcept>

#undef APIENTRY
#undef WINGDIAPI

namespace cudatr
{
    void ParticleSystem::generate_grid(const nitros::utils::vec3f& bounds, float step)
    {
        auto particles = std::vector<cudatr::Particle>{};

        for(auto i = -bounds[0] ; i <= bounds[0]; i += step)
        {
            for(auto j = -bounds[1] ; j <= bounds[1]; j += step)
            {
                for(auto k = -bounds[2] ; k <= bounds[2]; k += step)
                {
                    particles.push_back(
                        Particle
                        {
                            .position = {i, j, k},
                            .color    = {1, 1, 1},
                            .velocity = glm::vec3{0.f} 
                        });
                }
            }
        }

        part_updater->init_particles(particles);

        auto positions = std::vector<nitros::utils::vec3f>{};
        positions.reserve(particles.size());

        for (const auto& p : particles) {
            positions.push_back(p.position);
        }

        auto colors = std::vector<nitros::utils::vec3f>{};
        colors.reserve(particles.size());

        for (const auto& p : particles){
            colors.push_back(p.color);
        } 

        update_gl_buffers(positions, colors);
    }

    void ParticleSystem::generate_random(uint32_t count, const nitros::utils::vec3f& bounds)
    {
        auto particles = std::vector<cudatr::Particle>{};
        particles.reserve(count);

        for (uint32_t i = 0; i < count; ++i)
        {
            if (i >= count - 50 && i < count - 35)
            {
                // Lightweight Object 1: Orange Crate
                particles.push_back(Particle{
                    .position = {
                        0.7f + get_random(-0.04f, 0.04f),
                        -0.8f + get_random(-0.04f, 0.04f),
                        -0.7f + get_random(-0.04f, 0.04f)
                    },
                    .color = {1.0f, 0.5f, 0.0f}, // orange
                    .velocity = glm::vec3{0.0f}
                });
            }
            else if (i >= count - 35 && i < count - 20)
            {
                // Lightweight Object 2: Red Barrel
                particles.push_back(Particle{
                    .position = {
                        -0.7f + get_random(-0.04f, 0.04f),
                        -0.8f + get_random(-0.04f, 0.04f),
                        0.7f + get_random(-0.04f, 0.04f)
                    },
                    .color = {1.0f, 0.1f, 0.1f}, // red
                    .velocity = glm::vec3{0.0f}
                });
            }
            else if (i >= count - 20)
            {
                // Lightweight Object 3: Grey Rock Debris
                particles.push_back(Particle{
                    .position = {
                        get_random(-0.1f, 0.1f),
                        -0.8f + get_random(-0.04f, 0.04f),
                        get_random(-0.1f, 0.1f)
                    },
                    .color = {0.6f, 0.6f, 0.6f}, // grey rock/debris
                    .velocity = glm::vec3{0.0f}
                });
            }
            else
            {
                particles.push_back(Particle{
                    .position = {
                        get_random(-bounds[0], bounds[0]),
                        get_random(-bounds[1], bounds[1]),
                        get_random(-bounds[2], bounds[2])
                    },
                    .color = {1, 1, 1},
                    .velocity = glm::vec3{
                        get_random(-2.0f, 2.0f),
                        get_random(-2.0f, 2.0f),
                        get_random(-2.0f, 2.0f)
                    }
                });
            }
        }

        part_updater->init_particles(particles);

        auto positions = std::vector<nitros::utils::vec3f>{};
        positions.reserve(particles.size());

        auto colors = std::vector<nitros::utils::vec3f>{};
        colors.reserve(particles.size());

        for (const auto& p : particles){
            positions.push_back(p.position);
            colors.push_back(p.color);
        } 
        
        update_gl_buffers(positions, colors);
    }

    void ParticleSystem::update_gl_buffers(
        const std::vector<nitros::utils::vec3f> &positions,
        const std::vector<nitros::utils::vec3f> &colors)
    {
        // Skip if already registered
        if (cuda_vbo_1 != nullptr && cuda_vbo_2 != nullptr) {
            return;
        }

        pos_buffer = std::make_shared<nitros::glcore::Buffer>();
        pos_buffer->write_data(positions);
        vert_array->buffers[0] = pos_buffer;

        col_buffer = std::make_shared<nitros::glcore::Buffer>();
        col_buffer->write_data(colors);
        vert_array->buffers[1] = col_buffer;

        vert_array->bind();

        CUDA_CHECK(cudaGraphicsGLRegisterBuffer(
            &cuda_vbo_1,
            pos_buffer->get_id(),
            cudaGraphicsRegisterFlagsWriteDiscard));

        CUDA_CHECK(cudaGraphicsGLRegisterBuffer(
            &cuda_vbo_2,
            col_buffer->get_id(),
            cudaGraphicsRegisterFlagsWriteDiscard));
    }

    void ParticleSystem::update_gpu(float dt)
    {
        CUDA_CHECK(cudaGraphicsMapResources(1, &cuda_vbo_1, 0));
        CUDA_CHECK(cudaGraphicsMapResources(1, &cuda_vbo_2, 0));
        
        void* cuda_vbo_pos_data;
        size_t cuda_vbo_pos_size;
        CUDA_CHECK(cudaGraphicsResourceGetMappedPointer(
            &cuda_vbo_pos_data,
            &cuda_vbo_pos_size,
            cuda_vbo_1));

        void* cuda_vbo_col_data;
        size_t cuda_vbo_col_size;
        CUDA_CHECK(cudaGraphicsResourceGetMappedPointer(
            &cuda_vbo_col_data,
            &cuda_vbo_col_size,
            cuda_vbo_2));
        
        if (cuda_vbo_pos_size != part_updater->size() * sizeof(nitros::utils::vec3f)) {
            throw std::runtime_error(
                "ParticleSystem: VBO size mismatch — expected " +
                std::to_string(part_updater->size() * sizeof(nitros::utils::vec3f)) +
                " bytes, got " + std::to_string(cuda_vbo_pos_size) + " bytes.");
        }

        auto out_result = OutResult
        {
            .out_positions = std::span<nitros::utils::vec3f>{
                static_cast<nitros::utils::vec3f*>(cuda_vbo_pos_data),
                cuda_vbo_pos_size / sizeof(nitros::utils::vec3f)
            },
            .out_colors = std::span<nitros::utils::vec3f>{
                static_cast<nitros::utils::vec3f*>(cuda_vbo_col_data),
                cuda_vbo_col_size / sizeof(nitros::utils::vec3f)
            },
        };

        // =====================================================
        // 🆕 OBSTACLE BINDING (THIS IS THE REQUIRED ADDITION)
        // =====================================================
        sim_params.obstacles = obstacles.data();
        sim_params.obstacle_count = static_cast<int>(obstacles.size());

        // =====================================================
        // 🆕 TORNADO BINDING (PASS HOST SETTINGS TO GPU)
        // =====================================================
        sim_params.tornado_center = tornado_center;
        sim_params.swirl_strength = swirl_strength;
        sim_params.inward_strength = inward_strength;
        sim_params.vertical_lift = vertical_lift;
        sim_params.tornado_enabled = tornado_enabled ? 1 : 0;

        // =====================================================
        // 🆕 WIND BINDING (PASS HOST SETTINGS TO GPU)
        // =====================================================
        sim_params.wind_direction = wind_direction;
        sim_params.wind_strength = wind_strength;

        // =====================================================
        // GPU UPDATE CALL
        // =====================================================
        part_updater->update(std::move(out_result), sim_params, dt);

        CUDA_CHECK(cudaGraphicsUnmapResources(1, &cuda_vbo_1, 0));
        CUDA_CHECK(cudaGraphicsUnmapResources(1, &cuda_vbo_2, 0));
    }

    void ParticleSystem::update()
    {
        float dt = 1.f / 50.f;
        update_gpu(dt);
    }

    void ParticleSystem::update_cpu(float dt)
    {
        auto particles = std::vector<nitros::utils::vec3f>(part_updater->size());
        auto colors = std::vector<nitros::utils::vec3f>(part_updater->size());

        auto out_result = OutResult{
            .out_positions = particles,
            .out_colors = colors
        };

        part_updater->update(std::move(out_result), sim_params, dt);

        vert_array->buffers[0]->write_data(particles);
        vert_array->buffers[1]->write_data(colors);
        vert_array->bind();
    }

    auto ParticleSystem::get_positions() const
        -> std::vector<nitros::utils::vec3f>
    {
        return {};
    }

    auto ParticleSystem::get_random(float min, float max) -> float
    {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        std::uniform_real_distribution<float> dis(min, max);
        return dis(gen);
    }
}
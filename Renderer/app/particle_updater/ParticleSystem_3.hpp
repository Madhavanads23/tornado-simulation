#ifndef NITROS_PARTICLE_SYSTEM_HPP
#define NITROS_PARTICLE_SYSTEM_HPP

#include "./particle_data.hpp"
#include "./cpu_/particle_updater_cpu.hpp"
#include "./gpu_/particle_updater_gpu.hpp"
#include "host_src/dev_memory.hpp"
#include "glcore/vertexarray.hpp"
#include "utilities/data/vecs.hpp"
#include <glm/glm.hpp>
#include <vector>
#include <cuda_runtime.h>
#include <cuda_gl_interop.h>

namespace cudatr
{

    class ParticleSystem
    {
    public:
        ParticleSystem(nitros::glcore::VertexArray* vertex_array, bool gpu_sim = true)
            : vert_array{vertex_array}
            , gpu_update_{gpu_sim}
            , cuda_vbo_1{nullptr}
            , cuda_vbo_2{nullptr}
        {
            if (gpu_update_)
                part_updater = std::make_unique<ParticleUpdaterGPU>();
            else
                part_updater = std::make_unique<ParticleUpdaterCPU>();
        }

        void generate_grid(const nitros::utils::vec3f& bounds, float step);
        void generate_random(uint32_t count, const nitros::utils::vec3f& bounds);

        void set_swirl_strength(float val)
        {
            swirl_strength = val;
            inward_strength = val * 0.8f;
            vertical_lift = val * 0.5f;
        }
        auto get_swirl_strength() const -> float { return swirl_strength; }

        void update();
        void update_gpu(float dt);
        void update_cpu(float dt);

        auto get_positions() const -> std::vector<nitros::utils::vec3f>;

    private:
        void update_gl_buffers(
            const std::vector<nitros::utils::vec3f> &positions,
            const std::vector<nitros::utils::vec3f> &colors);
        nitros::glcore::VertexArray* vert_array;
        bool gpu_update_;
        std::unique_ptr<IParticleUpdater> part_updater;

        cudaGraphicsResource_t cuda_vbo_1;
        cudaGraphicsResource_t cuda_vbo_2;

        // Keep buffers alive
        std::shared_ptr<nitros::glcore::Buffer> pos_buffer;
        std::shared_ptr<nitros::glcore::Buffer> col_buffer;

        // ============================================
        // 🆕 MODIFIED SECTION: OBSTACLES (3 TREES, 2 MOUNTAINS)
        // ============================================
        std::vector<Obstacle> obstacles =
        {
            { {0.7f, -0.8f, 0.7f}, 0.2f },    // Mountain 1
            { {-0.7f, -0.5f, -0.7f}, 0.15f }, // Tree 1
            { {0.0f, -0.7f, 0.8f}, 0.3f },    // Mountain 2
            { {0.7f, -0.5f, -0.7f}, 0.15f },  // Tree 2
            { {-0.7f, -0.5f, 0.7f}, 0.15f }   // Tree 3
        };

        // =========================
        // 🆕 TORNADO CONTROLS (HOST)
        // =========================
        glm::vec3 tornado_center = {0.0f, 0.0f, 0.0f};
        float swirl_strength = 15.0f;      // Increased from 6.0f
        float inward_strength = 12.0f;     // Increased from 4.0f
        float vertical_lift = 8.0f;        // Increased from 2.0f
        bool tornado_enabled = true;

        // =========================
        // 🆕 WIND FORCE (HOST)
        // =========================
        glm::vec3 wind_direction = {1.0f, 0.0f, 0.0f};  // Wind blows in +X direction
        float wind_strength = 3.0f;

        SimulationParams sim_params =
        {
            0.0f,                       // dt
            -2.8f,                      // gravity
            0.95f,                      // damping
            0.25f,                      // repulsion_radius
            15.0f,                      // repulsion_strength
            1.0f,                       // boundary
            0.5f,                       // bounce
            0.001f,                     // epsilon
            nullptr,                    // obstacles
            0,                          // obstacle_count
            glm::vec3(0.0f),            // tornado_center
            0.0f,                       // swirl_strength
            0.0f,                       // inward_strength
            0.0f,                       // vertical_lift
            0                           // tornado_enabled
        };

        static auto get_random(float min, float max) -> float;
    };
}

#endif
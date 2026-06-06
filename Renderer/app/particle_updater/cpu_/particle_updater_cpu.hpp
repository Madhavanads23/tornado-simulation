#pragma once

#include "../particle_data.hpp"
#include "../particle_updater.hpp"
#include <span>

namespace cudatr
{
    class ParticleUpdaterCPU final : public IParticleUpdater
    {
        private:
        /* data */
        std::vector<Particle>   _particles;

        public:
        ParticleUpdaterCPU()
            :IParticleUpdater{}
            ,_particles{}
        {}
        ~ParticleUpdaterCPU()
        {}

        void init_particles(std::span<Particle>  particles) final
        {
            _particles.resize(particles.size());
            std::copy( particles.begin(), particles.end(), _particles.begin() );
        }

        auto size() const -> std::size_t final 
        {
            return _particles.size();
        }

        void update(OutResult  out_result, const cudatr::SimulationParams  &sim_params, float dt) final
        {
            auto&& out_positions = out_result.out_positions;
            auto&& cur_positions = out_positions.begin();
            assert(out_positions.size() >= _particles.size());
            for (auto&& p : _particles)
            {
                // Apply gravity
                p.velocity.y += sim_params.gravity * dt;

                // Simple repulsion from other particles
                for (auto&& other : _particles)
                {
                    if (&p == &other) continue;
                    // auto& other = particles[j];
                    
                    glm::vec3 diff = {p.position[0] - other.position[0], p.position[1] - other.position[1], p.position[2] - other.position[2]};
                    float distSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
                    
                    if (distSq < sim_params.repulsion_radius * sim_params.repulsion_radius && distSq > 0.0001f)
                    {
                        float dist = std::sqrt(distSq);
                        glm::vec3 force = (diff / dist) * sim_params.repulsion_strength * (1.0f - dist / sim_params.repulsion_radius);
                        p.velocity += force * dt;
                    }
                }

                // Update position
                p.position[0] += p.velocity.x * dt;
                p.position[1] += p.velocity.y * dt;
                p.position[2] += p.velocity.z * dt;

                // Boundary collisions
                if (p.position[0] > sim_params.boundary && p.velocity.x > 0) { p.position[0] = sim_params.boundary - sim_params.epsilon; p.velocity.x *= -sim_params.bounce; }
                if (p.position[0] < -sim_params.boundary && p.velocity.x < 0) { p.position[0] = -sim_params.boundary + sim_params.epsilon; p.velocity.x *= -sim_params.bounce; }
                if (p.position[1] > sim_params.boundary && p.velocity.y > 0) { p.position[1] = sim_params.boundary - sim_params.epsilon; p.velocity.y *= -sim_params.bounce; }
                if (p.position[1] < -sim_params.boundary && p.velocity.y < 0) { p.position[1] = -sim_params.boundary + sim_params.epsilon; p.velocity.y *= -sim_params.bounce; }
                if (p.position[2] > sim_params.boundary && p.velocity.z > 0) { p.position[2] = sim_params.boundary - sim_params.epsilon; p.velocity.z *= -sim_params.bounce; }
                if (p.position[2] < -sim_params.boundary && p.velocity.z < 0) { p.position[2] = -sim_params.boundary + sim_params.epsilon; p.velocity.z *= -sim_params.bounce; }

                // Damping
                p.velocity *= sim_params.damping;

                *cur_positions = p.position;
                cur_positions++;
            }
        }
    };
} // namespace nitros

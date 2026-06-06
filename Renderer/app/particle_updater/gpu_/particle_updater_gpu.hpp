#pragma once

#include "../particle_data.hpp"
#include "../particle_updater.hpp"
#include "host_src/dev_memory.hpp"
#include <span>

namespace cudatr
{
    class ParticleUpdaterGPU final : public IParticleUpdater
    {
        private:
        GpuMemWrap_t<Particle>  _particles;
        GpuMemWrap_t<Obstacle>  _obstacles;

        public:
        ParticleUpdaterGPU();
        ~ParticleUpdaterGPU();

        void init_particles(std::span<Particle>  particles) final;
        auto size() const -> std::size_t final;
        void update(OutResult  gpu_out_positions, const cudatr::SimulationParams  &sim_params, float dt) final;
    };
} // namespace nitros

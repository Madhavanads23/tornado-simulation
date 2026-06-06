#include "./particle_updater_gpu.hpp"

extern "C" void launch_update_particles(cudatr::Particle* particles, nitros::utils::vec3f  *out_positions, nitros::utils::vec3f  *out_colors, std::uint64_t count, cudatr::SimulationParams params, float dt);

namespace cudatr
{
    ParticleUpdaterGPU::ParticleUpdaterGPU()
        :IParticleUpdater{}
        ,_particles{create_gpu_mem_wrap<Particle>(0)}
        ,_obstacles{create_gpu_mem_wrap<Obstacle>(0)}
    {}
    ParticleUpdaterGPU::~ParticleUpdaterGPU() = default;

    void ParticleUpdaterGPU::init_particles(std::span<Particle>  particles) 
    {
        _particles->copy_from_host_to_device( particles );
    }

    auto ParticleUpdaterGPU::size() const -> std::size_t  
    {
        return _particles->count();
    }

    void ParticleUpdaterGPU::update(OutResult  gpu_out_positions, const cudatr::SimulationParams  &sim_params, float dt)
    {
        cudatr::SimulationParams local_params = sim_params;
        if (sim_params.obstacle_count > 0 && sim_params.obstacles != nullptr)
        {
            _obstacles->copy_from_host_to_device(std::span<Obstacle>{sim_params.obstacles, static_cast<size_t>(sim_params.obstacle_count)});
            local_params.obstacles = _obstacles->gpu_ptr();
        }
        else
        {
            local_params.obstacles = nullptr;
        }

        launch_update_particles(_particles->gpu_ptr(), gpu_out_positions.out_positions.data(), gpu_out_positions.out_colors.data(), static_cast<std::uint64_t>( _particles->count() ), local_params, dt);
    }   
} // namespace cudatr

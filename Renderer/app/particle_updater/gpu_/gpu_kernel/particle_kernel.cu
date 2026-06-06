#include "../../particle_data.hpp"
#include <cuda_runtime.h>
#include <device_launch_parameters.h>
#include <span>
#include <cmath>

namespace cudatr
{
    __global__ void update_particles_kernel(
        Particle* particles,
        nitros::utils::vec3f *out_positions,
        nitros::utils::vec3f *out_colors,
        std::uint64_t count,
        SimulationParams params,
        float dt)
    {
        int i = blockIdx.x * blockDim.x + threadIdx.x;
        if (i >= count) return;

        Particle& p = particles[i];

        // ==============================================
        // 🆕 NEW: IDENTIFY TALL TORNADO & LIGHTWEIGHTS
        // ==============================================
        bool is_crate = (i >= count - 50 && i < count - 35);
        bool is_barrel = (i >= count - 35 && i < count - 20);
        bool is_rock = (i >= count - 20);
        bool is_lightweight = is_crate || is_barrel || is_rock;

        // Orange crate starts at front-right ground corner, Red barrel at back-left, Grey rock near the center
        glm::vec3 start_pos = is_crate ? glm::vec3(0.7f, -0.8f, -0.7f) : 
                              (is_barrel ? glm::vec3(-0.7f, -0.8f, 0.7f) : glm::vec3(0.0f, -0.8f, 0.0f));
        bool is_released = !is_lightweight || (params.swirl_strength >= 10.0f);

        // =========================
        // TORNADO PHYSICS
        // =========================
        glm::vec3 pos = {p.position[0], p.position[1], p.position[2]};
        glm::vec3 c = params.tornado_center;
        
        glm::vec3 diff = {pos.x - c.x, 0.0f, pos.z - c.z};
        float r = sqrtf(diff.x * diff.x + diff.z * diff.z);
        
        glm::vec3 swirl_accel(0.0f);
        glm::vec3 inward_accel(0.0f);
        glm::vec3 lift_accel(0.0f);
        glm::vec3 gravity_accel(0.0f);
        
        if (params.tornado_enabled)
        {
            // Taller top boundary: y goes from -1.0 to 2.0 (total height = 3.0)
            float norm_y = (pos.y - (-params.boundary)) / 3.0f;
            norm_y = fmaxf(0.0f, fminf(1.0f, norm_y)); // clamp to [0, 1]
            float target_radius = 0.05f + 0.6f * norm_y; // funnel cone radius at height y
            
            if (r > 0.001f)
            {
                // 1. Swirl force: tangent direction (-diff.z, 0.0f, diff.x)
                glm::vec3 tangent = {-diff.z / r, 0.0f, diff.x / r};
                
                // Rankine Vortex Model: swirl speed rises inside target_radius, decays outside
                float swirl_factor = (r < target_radius) ? (r / target_radius) : (target_radius / r);
                swirl_accel = tangent * params.swirl_strength * swirl_factor;
                
                // 2. Inward force towards target funnel radius (restoring spring force)
                float r_diff = r - target_radius;
                glm::vec3 inward_dir = -diff / r;
                inward_accel = inward_dir * params.inward_strength * r_diff;
            }
            else
            {
                swirl_accel = glm::vec3(0.1f, 0.0f, 0.0f) * params.swirl_strength;
            }
            
            // 3. Upward lift force (decays exponentially away from vortex core)
            float lift_factor = expf(-(r * r) / (2.0f * target_radius * target_radius));
            lift_accel = glm::vec3(0.0f, params.vertical_lift * lift_factor, 0.0f);
            
            // 4. Gravity force (downward vertical acceleration)
            gravity_accel = glm::vec3(0.0f, params.gravity, 0.0f); // params.gravity is negative (-2.8f)
        }
        else
        {
            gravity_accel = glm::vec3(0.0f, params.gravity, 0.0f);
        }
        
        // ==============================================
        // 🆕 NEW: APPLIED ONLY IF OBJECT IS RELEASED
        // ==============================================
        if (is_released)
        {
            p.velocity += (swirl_accel + inward_accel + lift_accel + gravity_accel) * dt;

            // =========================
            // REPULSION
            // =========================
            for (auto&& other : std::span<Particle>{particles, count})
            {
                if (&p == &other) continue;

                glm::vec3 other_diff = {
                    p.position[0] - other.position[0],
                    p.position[1] - other.position[1],
                    p.position[2] - other.position[2]
                };

                float distSq = other_diff.x * other_diff.x + other_diff.y * other_diff.y + other_diff.z * other_diff.z;

                if (distSq < params.repulsion_radius * params.repulsion_radius && distSq > 0.0001f)
                {
                    float dist = sqrtf(distSq);
                    glm::vec3 force = (other_diff / dist) *
                        params.repulsion_strength *
                        (1.0f - dist / params.repulsion_radius);

                    p.velocity += force * dt;
                }
            }

            // =========================
            // OBSTACLE COLLISIONS
            // =========================
            for (int j = 0; j < params.obstacle_count; ++j)
            {
                Obstacle obs = params.obstacles[j];
                glm::vec3 obs_pos = obs.position;
                float obs_rad = obs.radius;
                
                glm::vec3 p_pos = {p.position[0], p.position[1], p.position[2]};
                glm::vec3 obs_diff = p_pos - obs_pos;
                float dist = sqrtf(obs_diff.x * obs_diff.x + obs_diff.y * obs_diff.y + obs_diff.z * obs_diff.z);
                
                if (dist < obs_rad + 0.01f && dist > 0.0001f)
                {
                    glm::vec3 normal = obs_diff / dist;
                    
                    // Move particle to the surface of the obstacle
                    p_pos = obs_pos + normal * (obs_rad + 0.01f);
                    p.position[0] = p_pos.x;
                    p.position[1] = p_pos.y;
                    p.position[2] = p_pos.z;
                    
                    // Reflect velocity
                    float dot_val = p.velocity.x * normal.x + p.velocity.y * normal.y + p.velocity.z * normal.z;
                    if (dot_val < 0.0f)
                    {
                        glm::vec3 normal_vel = normal * dot_val;
                        glm::vec3 tangent_vel = p.velocity - normal_vel;
                        p.velocity = tangent_vel * params.damping - normal_vel * params.bounce;
                    }
                }
            }

            // =========================
            // POSITION UPDATE
            // =========================
            p.position[0] += p.velocity[0] * dt;
            p.position[1] += p.velocity[1] * dt;
            p.position[2] += p.velocity[2] * dt;

            // ==============================================
            // 🆕 MODIFIED: BOUNDARY COLLISIONS & RECYCLING
            // ==============================================
            if (p.position[1] > 2.0f) // Recycle at height = 2.0
            {
                if (is_lightweight)
                {
                    // Recycle lightweight object back to its corner
                    p.position[0] = start_pos.x;
                    p.position[1] = start_pos.y;
                    p.position[2] = start_pos.z;
                    p.velocity = glm::vec3(0.0f);
                }
                else
                {
                    // Recycle normal particles to bottom of funnel
                    p.position[1] = -params.boundary + params.epsilon;
                    
                    // Random offset using thread ID
                    unsigned int seed = i * 1664525u + 1013904223u;
                    float rand_x = (float)(seed % 1000) / 1000.0f - 0.5f;
                    float rand_z = (float)((seed / 1000) % 1000) / 1000.0f - 0.5f;
                    p.position[0] = params.tornado_center.x + rand_x * 0.1f;
                    p.position[2] = params.tornado_center.z + rand_z * 0.1f;
                    p.velocity = glm::vec3(0.0f);
                }
            }

            if (p.position[0] > params.boundary && p.velocity[0] > 0) { p.position[0] = params.boundary - params.epsilon; p.velocity[0] *= -params.bounce; }
            if (p.position[0] < -params.boundary && p.velocity[0] < 0) { p.position[0] = -params.boundary + params.epsilon; p.velocity[0] *= -params.bounce; }
            if (p.position[1] < -params.boundary && p.velocity[1] < 0) { p.position[1] = -params.boundary + params.epsilon; p.velocity[1] *= -params.bounce; }
            if (p.position[2] > params.boundary && p.velocity[2] > 0) { p.position[2] = params.boundary - params.epsilon; p.velocity[2] *= -params.bounce; }
            if (p.position[2] < -params.boundary && p.velocity[2] < 0) { p.position[2] = -params.boundary + params.epsilon; p.velocity[2] *= -params.bounce; }

            // =========================
            // DAMPING
            // =========================
            p.velocity *= params.damping;
        }
        else
        {
            // Keep at starting corner
            p.position[0] = start_pos.x;
            p.position[1] = start_pos.y;
            p.position[2] = start_pos.z;
            p.velocity = glm::vec3(0.0f);
        }

        // ==============================================
        // 🆕 MODIFIED: COLOR STYLING (CYAN VS ORANGE VS RED)
        // ==============================================
        nitros::utils::vec3f velocity_color;
        if (is_crate)
        {
            // Orange Crate
            velocity_color[0] = 1.0f;
            velocity_color[1] = 0.5f;
            velocity_color[2] = 0.0f;
        }
        else if (is_barrel)
        {
            // Red Barrel
            velocity_color[0] = 1.0f;
            velocity_color[1] = 0.1f;
            velocity_color[2] = 0.1f;
        }
        else if (is_rock)
        {
            // Grey Rock Debris
            velocity_color[0] = 0.6f;
            velocity_color[1] = 0.6f;
            velocity_color[2] = 0.6f;
        }
        else
        {
            float speed = sqrtf(p.velocity.x * p.velocity.x + 
                                p.velocity.y * p.velocity.y + 
                                p.velocity.z * p.velocity.z);
            float speed_factor = fminf(speed / 15.0f, 1.0f);
            
            // Blend from light blue to bright cyan based on speed
            velocity_color[0] = 0.0f + 0.3f * speed_factor;
            velocity_color[1] = 0.7f + 0.3f * speed_factor;
            velocity_color[2] = 1.0f;

            // Modulate brightness by distance from tornado center
            glm::vec3 rel_pos = {p.position[0] - params.tornado_center.x, 0.0f, p.position[2] - params.tornado_center.z};
            float radial_dist = sqrtf(rel_pos.x * rel_pos.x + rel_pos.z * rel_pos.z);
            float size_brightness = fmaxf(0.4f, 1.0f - (radial_dist / 1.5f));
            
            velocity_color[0] *= size_brightness;
            velocity_color[1] *= size_brightness;
            velocity_color[2] *= size_brightness;
        }

        out_positions[i] = p.position;
        out_colors[i] = velocity_color;
    }
}

// =========================
// LAUNCH FUNCTION (UNCHANGED)
// =========================
extern "C" void launch_update_particles(
    cudatr::Particle* particles,
    nitros::utils::vec3f *out_pos,
    nitros::utils::vec3f *out_cols,
    std::uint64_t count,
    cudatr::SimulationParams params,
    float dt)
{
    if (count == 0) return;

    int threads = 1024;
    int blocks = (count + threads - 1) / threads;

    cudatr::update_particles_kernel<<<blocks, threads>>>(
        particles, out_pos, out_cols, count, params, dt);
}
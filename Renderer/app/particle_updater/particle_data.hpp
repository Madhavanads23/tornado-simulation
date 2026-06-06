#ifndef NITROS_PARTICLE_DATA_HPP
#define NITROS_PARTICLE_DATA_HPP

#include "utilities/data/vecs.hpp"
#include <glm/glm.hpp>

namespace cudatr
{
    struct Particle
    {
        nitros::utils::vec3f position;
        nitros::utils::vec3f color;
        glm::vec3 velocity;
    };

    // =========================
    // 🆕 NEW: OBSTACLE STRUCT
    // =========================
    struct Obstacle
    {
        glm::vec3 position;
        float radius;
    };

    struct SimulationParams
    {
        float dt;
        float gravity;
        float damping;
        float repulsion_radius;
        float repulsion_strength;
        float boundary;
        float bounce;
        float epsilon;

        // =========================
        // 🆕 NEW OBSTACLE DATA
        // =========================
        Obstacle* obstacles;
        int obstacle_count;

        // =========================
        // 🆕 TORNADO PARAMETERS
        // =========================
        glm::vec3 tornado_center;
        float swirl_strength;
        float inward_strength;
        float vertical_lift;
        int tornado_enabled;

        // =========================
        // 🆕 WIND PARAMETERS
        // =========================
        glm::vec3 wind_direction;
        float wind_strength;
    };
};

#endif
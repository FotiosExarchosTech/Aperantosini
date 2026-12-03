#pragma once

#include <string>

#include "AstralBody.hpp"

class Asteroid : public AstralBody
{
private:
    // World units per second. Straight-line drift for now; orbits come later.
    Vector3 velocity{ 0.0f, 0.0f, 0.0f };

    // Asteroids tumble. The axis is fixed, the angle is what update advances.
    Vector3 spin_axis{ 0.0f, 1.0f, 0.0f };
    float spin_radians_per_second = 0.0f;
    float spin_radians = 0.0f;

    // Decides the lumpy shape. Nothing reads it yet, because an irregular shape
    // needs a real generated mesh rather than DrawSphere. Kept here so the
    // shape stays the same asteroid once that lands.
    unsigned int shape_seed = 0;

    // How far the surface strays from a clean sphere, 0 being a perfect ball.
    // Also waiting on the generated mesh.
    float lumpiness = 0.35f;

public:
    void set_velocity(Vector3 new_velocity);
    void set_spin(Vector3 new_spin_axis, float new_spin_radians_per_second);
    void set_shape_seed(unsigned int new_shape_seed);
    void set_lumpiness(float new_lumpiness);

    Vector3 get_velocity() const;
    Vector3 get_spin_axis() const;
    float get_spin_radians_per_second() const;
    float get_spin_radians() const;
    unsigned int get_shape_seed() const;
    float get_lumpiness() const;

    void draw() const override;
    void update(float delta_seconds) override;

    Asteroid() = default;
    Asteroid(std::string name, Vector3 position, float radius, Color surface_color, unsigned int shape_seed);
};

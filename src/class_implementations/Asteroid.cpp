#include "Asteroid.hpp"

#include "raymath.h"

namespace
{
    // Few enough bands that the sphere looks faceted, which reads as rock
    // better than a smooth ball does. A stand-in until the generated mesh.
    const int rock_horizontal_bands = 7;
    const int rock_vertical_bands = 9;

    // A full turn, used to keep the spin angle from growing without limit.
    const float full_turn_radians = 2.0f * PI;
}

Asteroid::Asteroid(std::string name, Vector3 position, float radius, Color surface_color, unsigned int shape_seed)
    : AstralBody(name, position, radius, surface_color)
{
    this->shape_seed = shape_seed;

    // Goes through the setter so the model is rebuilt faceted. Assigning the
    // members directly would leave the smooth mesh the base already built.
    this->set_mesh_detail(rock_horizontal_bands, rock_vertical_bands);
}

void Asteroid::set_velocity(Vector3 new_velocity)
{
    this->velocity = new_velocity;
}

void Asteroid::set_spin(Vector3 new_spin_axis, float new_spin_radians_per_second)
{
    this->spin_axis = Vector3Normalize(new_spin_axis);
    this->spin_radians_per_second = new_spin_radians_per_second;
}

void Asteroid::set_shape_seed(unsigned int new_shape_seed)
{
    this->shape_seed = new_shape_seed;
}

void Asteroid::set_lumpiness(float new_lumpiness)
{
    this->lumpiness = new_lumpiness;
}

Vector3 Asteroid::get_velocity() const
{
    return this->velocity;
}

Vector3 Asteroid::get_spin_axis() const
{
    return this->spin_axis;
}

float Asteroid::get_spin_radians_per_second() const
{
    return this->spin_radians_per_second;
}

float Asteroid::get_spin_radians() const
{
    return this->spin_radians;
}

unsigned int Asteroid::get_shape_seed() const
{
    return this->shape_seed;
}

float Asteroid::get_lumpiness() const
{
    return this->lumpiness;
}

void Asteroid::draw() const
{
    // A faceted ball, lit like anything else. The spin is tracked but not shown
    // yet, and the lumpy shape still needs its own generated mesh rather than a
    // sphere.
    AstralBody::draw();
}

void Asteroid::update(float delta_seconds)
{
    this->position = Vector3Add(this->position, Vector3Scale(this->velocity, delta_seconds));

    this->spin_radians = this->spin_radians + this->spin_radians_per_second * delta_seconds;

    // Wrapping keeps the angle small enough that float precision stays good
    // over a long session.
    while (this->spin_radians >= full_turn_radians)
    {
        this->spin_radians = this->spin_radians - full_turn_radians;
    }
}

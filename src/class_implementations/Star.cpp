#include "Star.hpp"

#include "raymath.h"

namespace
{
    // Below this a vector is too short to normalise.
    const float smallest_usable_length_squared = 0.000001f;

    // How much wider than the star itself the glow reaches.
    const float glow_radius_multiplier = 1.12f;

    // How faint the glow shell is.
    const unsigned char glow_alpha = 70;
}

Star::Star(std::string name, Vector3 position, float radius, Color surface_color, Color light_color)
    : AstralBody(name, position, radius, surface_color)
{
    this->light_color = light_color;
}

void Star::set_light_color(Color new_light_color)
{
    this->light_color = new_light_color;
}

void Star::set_light_intensity(float new_light_intensity)
{
    this->light_intensity = new_light_intensity;
}

void Star::set_light_half_distance(float new_light_half_distance)
{
    this->light_half_distance = new_light_half_distance;
}

Color Star::get_light_color() const
{
    return this->light_color;
}

float Star::get_light_intensity() const
{
    return this->light_intensity;
}

float Star::get_light_half_distance() const
{
    return this->light_half_distance;
}

Vector3 Star::get_light_direction_at(Vector3 world_position) const
{
    Vector3 offset_from_star = Vector3Subtract(world_position, this->position);

    // Standing exactly at the centre of a star is not a thing, but returning a
    // zero vector here would break whatever normalises it next.
    if (Vector3LengthSqr(offset_from_star) <= smallest_usable_length_squared)
    {
        return Vector3{ 0.0f, -1.0f, 0.0f };
    }

    return Vector3Normalize(offset_from_star);
}

float Star::get_light_strength_at(Vector3 world_position) const
{
    float distance_from_star = Vector3Distance(world_position, this->position);

    // Inside the star itself there is nothing to fall off yet.
    if (distance_from_star <= this->radius)
    {
        return this->light_intensity;
    }

    float distance_past_surface = distance_from_star - this->radius;

    return this->light_intensity * this->light_half_distance / (this->light_half_distance + distance_past_surface);
}

void Star::draw() const
{
    // A faint shell a little wider than the star stands in for a glow. A real
    // bloom would need a second render pass, which is not worth it yet.
    Color shell_color = this->light_color;
    shell_color.a = glow_alpha;

    DrawSphere(this->position, this->radius * glow_radius_multiplier, shell_color);

    // A star never has the lighting shader attached, so the base draws it with
    // raylib's default unlit shader, which is exactly what a star wants.
    AstralBody::draw();
}

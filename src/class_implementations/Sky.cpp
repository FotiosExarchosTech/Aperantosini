#include "Sky.hpp"

#include "raymath.h"

#include <cmath>

namespace
{
    // Mixes two colours. weight 0 gives the first, 1 gives the second.
    Color mix_colors(Color first_color, Color second_color, float weight)
    {
        Color mixed_color{ 0, 0, 0, 255 };

        mixed_color.r = (unsigned char)(first_color.r + (second_color.r - first_color.r) * weight);
        mixed_color.g = (unsigned char)(first_color.g + (second_color.g - first_color.g) * weight);
        mixed_color.b = (unsigned char)(first_color.b + (second_color.b - first_color.b) * weight);
        mixed_color.a = (unsigned char)(first_color.a + (second_color.a - first_color.a) * weight);

        return mixed_color;
    }
}

Sky::Sky(int star_count, unsigned int seed, float atmosphere_thickness)
{
    this->atmosphere_thickness = atmosphere_thickness;

    SetRandomSeed(seed);

    for (int star_index = 0; star_index < star_count; ++star_index)
    {
        // Picking the height first and the angle second spreads the stars
        // evenly over the sphere. Picking two angles instead would bunch them
        // up at the poles.
        float height_on_axis = (float)GetRandomValue(-10000, 10000) / 10000.0f;
        float angle_around_axis = (float)GetRandomValue(0, 10000) / 10000.0f * 2.0f * PI;
        float ring_radius = sqrtf(1.0f - height_on_axis * height_on_axis);

        Vector3 star_direction{ ring_radius * cosf(angle_around_axis), height_on_axis, ring_radius * sinf(angle_around_axis) };

        this->star_directions.push_back(star_direction);
    }
}

void Sky::set_atmosphere_color(Color new_atmosphere_color)
{
    this->atmosphere_color = new_atmosphere_color;
}

void Sky::set_space_color(Color new_space_color)
{
    this->space_color = new_space_color;
}

void Sky::set_atmosphere_thickness(float new_atmosphere_thickness)
{
    this->atmosphere_thickness = new_atmosphere_thickness;
}

void Sky::set_star_distance(float new_star_distance)
{
    this->star_distance = new_star_distance;
}

Color Sky::get_atmosphere_color() const
{
    return this->atmosphere_color;
}

Color Sky::get_space_color() const
{
    return this->space_color;
}

float Sky::get_atmosphere_thickness() const
{
    return this->atmosphere_thickness;
}

int Sky::get_star_count() const
{
    return (int)this->star_directions.size();
}

Color Sky::get_background_color(float height_above_surface) const
{
    return mix_colors(this->atmosphere_color, this->space_color, this->read_altitude_fraction(height_above_surface));
}

void Sky::draw_stars(Vector3 camera_position, float height_above_surface) const
{
    float altitude_fraction = this->read_altitude_fraction(height_above_surface);

    // Daylight near the ground washes them out completely, so there is nothing
    // to draw and no reason to walk the list.
    if (altitude_fraction <= 0.0f)
    {
        return;
    }

    unsigned char star_alpha = (unsigned char)(altitude_fraction * 255.0f);
    Color star_color{ 255, 255, 240, star_alpha };

    for (int star_index = 0; star_index < (int)this->star_directions.size(); ++star_index)
    {
        // Measured from the camera rather than from the world origin, so the
        // stars never move however far the creator travels.
        Vector3 star_position = Vector3Add(camera_position, Vector3Scale(this->star_directions[star_index], this->star_distance));

        DrawPoint3D(star_position, star_color);
    }
}

float Sky::read_altitude_fraction(float height_above_surface) const
{
    if (this->atmosphere_thickness <= 0.0f)
    {
        return 1.0f;
    }

    return Clamp(height_above_surface / this->atmosphere_thickness, 0.0f, 1.0f);
}

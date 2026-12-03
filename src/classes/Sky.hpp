#pragma once

#include <vector>

#include "raylib.h"

class Sky
{
private:
    // Unit directions, one per star. Drawn far enough away that they never get
    // any closer, so they read as fixed points rather than nearby objects.
    std::vector<Vector3> star_directions;

    // What the sky fades between. The atmosphere colour is what you see
    // standing on the ground, the space colour is what you see once you are
    // clear of it.
    Color atmosphere_color{ 92, 148, 214, 255 };
    Color space_color{ 2, 3, 8, 255 };

    // How far up the atmosphere reaches. Above this the sky is fully space and
    // the stars are at full brightness.
    float atmosphere_thickness = 150.0f;

    // How far out the stars sit. Must stay inside the far clip distance.
    float star_distance = 40000.0f;

    // 0 on the ground, 1 once clear of the atmosphere. Everything that fades
    // with altitude is driven from this.
    float read_altitude_fraction(float height_above_surface) const;

public:
    void set_atmosphere_color(Color new_atmosphere_color);
    void set_space_color(Color new_space_color);
    void set_atmosphere_thickness(float new_atmosphere_thickness);
    void set_star_distance(float new_star_distance);

    Color get_atmosphere_color() const;
    Color get_space_color() const;
    float get_atmosphere_thickness() const;
    int get_star_count() const;

    // The colour to clear the screen with at this altitude. Daylight blue on
    // the ground, almost black in space.
    Color get_background_color(float height_above_surface) const;

    // Call inside a 3D mode block. Stars fade in as the atmosphere thins, the
    // same way they do at dusk.
    void draw_stars(Vector3 camera_position, float height_above_surface) const;

    Sky() = default;
    Sky(int star_count, unsigned int seed, float atmosphere_thickness);
};

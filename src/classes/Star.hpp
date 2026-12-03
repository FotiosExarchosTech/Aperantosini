#pragma once

#include <string>

#include "AstralBody.hpp"

class Star : public AstralBody
{
private:
    // What this star lights the system with. Kept apart from surface_color so a
    // star can glow one colour and light the worlds in another.
    Color light_color{ 255, 244, 214, 255 };

    // Brightness at the star's own surface. Everything lit by it falls off from
    // here with distance.
    float light_intensity = 1.0f;

    // Distance at which the light has fallen to half strength. Real light falls
    // off with the square of distance, which goes black far too fast at these
    // scales, so this is a hand-tuned stand-in.
    float light_half_distance = 20000.0f;

public:
    void set_light_color(Color new_light_color);
    void set_light_intensity(float new_light_intensity);
    void set_light_half_distance(float new_light_half_distance);

    Color get_light_color() const;
    float get_light_intensity() const;
    float get_light_half_distance() const;

    // Which way the light travels to reach world_position. This is what a lit
    // surface needs to work out how bright it should be.
    Vector3 get_light_direction_at(Vector3 world_position) const;

    // Brightness reaching world_position, falling off with distance.
    float get_light_strength_at(Vector3 world_position) const;

    void draw() const override;

    Star() = default;
    Star(std::string name, Vector3 position, float radius, Color surface_color, Color light_color);
};

#pragma once

#include "raylib.h"

class AstralBody;
class Star;

class Lighting
{
private:
    Shader surface_shader{};
    bool shader_ready = false;

    // Where each uniform lives in the compiled shader. Looked up once, because
    // looking them up by name every frame is wasted work.
    int star_position_slot = -1;
    int star_light_color_slot = -1;
    int star_intensity_slot = -1;
    int star_radius_slot = -1;
    int star_half_distance_slot = -1;
    int ambient_color_slot = -1;
    int terminator_softness_slot = -1;

    // How much light a surface gets with no star on it at all. Without this the
    // night side is pure black and reads as a hole in the screen rather than as
    // ground.
    Vector4 ambient_color{ 0.07f, 0.08f, 0.12f, 1.0f };

    // How wide the day to night edge is. 0 would be a razor line, which looks
    // wrong on anything with an atmosphere.
    float terminator_softness = 0.14f;

    void look_up_uniform_slots();

public:
    void set_ambient_color(Vector4 new_ambient_color);
    void set_terminator_softness(float new_terminator_softness);

    Shader get_shader() const;
    bool get_shader_ready() const;
    Vector4 get_ambient_color() const;
    float get_terminator_softness() const;

    // Points the shader at a star. Call once a frame before drawing anything
    // lit, or whenever the star moves.
    void apply_star(const Star & star);

    // Makes a body draw with this shader. Bodies that give off their own light,
    // like stars, are simply never attached.
    void attach_to(AstralBody & body);

    // Loads and compiles the shader, so a window must already be open.
    Lighting();

    // Holds a compiled shader on the GPU, which has to be handed back.
    ~Lighting();

    // Copying would hand the same GPU shader to two owners and unload it twice.
    Lighting(const Lighting & other) = delete;
    Lighting & operator=(const Lighting & other) = delete;
};

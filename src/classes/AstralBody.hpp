#pragma once

#include <string>

#include "raylib.h"

class AstralBody
{
protected:
    std::string name{ "Unnamed" };

    // Centre of the body, in world units.
    Vector3 position{ 0.0f, 0.0f, 0.0f };

    // Distance from the centre to the surface, in world units.
    float radius{ 1.0f };

    Color surface_color{ 128, 128, 128, 255 };

    // How finely the sphere is subdivided when drawn. More bands means a
    // rounder shape and more triangles.
    int horizontal_bands = 32;
    int vertical_bands = 32;

    // A sphere of radius 1, scaled up to the real radius when drawn. Building
    // it at radius 1 means changing the radius costs nothing. DrawSphere cannot
    // be lit because raylib's immediate mode sends no normals, which is the
    // whole reason this model exists.
    Model sphere_model{};
    bool model_ready = false;

    void build_sphere_model();
    void release_sphere_model();

public:
    void set_position(Vector3 new_position);
    void set_radius(float new_radius);
    void set_surface_color(Color new_surface_color);
    void set_mesh_detail(int new_horizontal_bands, int new_vertical_bands);
    virtual void set_shader(Shader new_shader);

    const std::string & get_name() const;
    Vector3 get_position() const;
    float get_radius() const;
    Color get_surface_color() const;
    bool get_model_ready() const;

    // Straight away from this body's centre. Gravity is the negation, and it is
    // the same calculation whatever kind of body this is.
    Vector3 get_up_direction_at(Vector3 world_position) const;
    float get_height_above_surface(Vector3 world_position) const;

    // How far the ground is from the centre, under this point. A plain body is
    // a sphere, so it is just the radius, but a planet with terrain is not.
    // Anything standing on a body must ask this rather than the radius.
    virtual float get_surface_distance_from_center(Vector3 world_position) const;

    // Every kind of body draws itself differently. Asteroids also move, so
    // update lives here too and does nothing by default.
    virtual void draw() const;
    virtual void update(float delta_seconds);

    AstralBody() = default;
    AstralBody(std::string name, Vector3 position, float radius, Color surface_color);

    // Bodies are held and deleted through AstralBody pointers, so this has to be
    // virtual. Without it the derived part of the object would never be
    // destroyed. It also hands the model back to the GPU, so it does real work.
    virtual ~AstralBody();

    // Copying would hand the same GPU model to two owners and unload it twice.
    AstralBody(const AstralBody & other) = delete;
    AstralBody & operator=(const AstralBody & other) = delete;
};

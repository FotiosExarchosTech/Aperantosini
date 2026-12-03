#pragma once

#include <string>

#include "AstralBody.hpp"
#include "TerrainNoise.hpp"

class Planet : public AstralBody
{
private:
    // What the ground looks like. The mesh is built from this, and so is
    // anything else that needs to know how high the ground is at a direction.
    TerrainNoise terrain;

    // Water, as its own sphere sitting at sea level. Terrain is never clamped
    // to the water line, so there is real sea floor underneath it.
    Model ocean_model{};
    bool ocean_model_ready = false;
    Color ocean_color{ 32, 74, 122, 175 };

    // Quads along one edge of one cube face. Six faces, so the real vertex
    // count is six times the square of this plus one. Raylib indices are 16 bit,
    // which is why each face is its own mesh rather than all six being one.
    int terrain_face_resolution = 160;

    // The wireframe drawn on top of the body. A debug aid, off by default.
    Color wire_color{ 95, 165, 225, 255 };
    bool wireframe_visible = false;

    void build_terrain_model();
    void build_ocean_model();
    void release_ocean_model();

    // One cube face, projected onto the sphere and pushed out by the terrain
    // height. Already uploaded to the GPU when it comes back.
    Mesh build_terrain_face_mesh(Vector3 face_forward, Vector3 face_right, Vector3 face_up) const;

    // Worked out from the height field rather than from the triangles, because
    // that depends only on the direction and so stays smooth across the seams
    // where two cube faces meet.
    Vector3 read_surface_normal(Vector3 direction, float sample_angle) const;

public:
    void set_wire_color(Color new_wire_color);
    void set_wireframe_visible(bool new_wireframe_visible);
    void set_ocean_color(Color new_ocean_color);
    void set_shader(Shader new_shader) override;

    Color get_wire_color() const;
    bool get_wireframe_visible() const;
    Color get_ocean_color() const;
    int get_terrain_face_resolution() const;

    // Read-only, because changing the terrain means rebuilding the mesh and
    // nothing here does that yet.
    const TerrainNoise & get_terrain() const;

    // Where the ground actually is along this direction, in world units from
    // the planet's centre. This is what anything standing on the planet needs.
    float get_ground_distance_from_center(Vector3 direction) const;

    // The terrain height counts, so walking follows the hills instead of a
    // smooth ball.
    float get_surface_distance_from_center(Vector3 world_position) const override;

    void draw() const override;

    Planet() = default; // Reminder: Usefull if you want to spawn many same planets. Dont touch idiot (if this becomes a group project or you read this from my github acount dont worry i dont mean you the idiot is me, i always change things that i forget how they work and wonder what is going on after. Ha, just wasted your time.).
    Planet(std::string name, Vector3 position, float radius, unsigned int terrain_seed);

    ~Planet() override;
};

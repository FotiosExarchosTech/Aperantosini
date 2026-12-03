#include "AstralBody.hpp"

#include "raymath.h"

namespace
{
    // Below this a vector is too short to normalise.
    const float smallest_usable_length_squared = 0.000001f;

    // The model is always built at radius 1 and scaled when drawn.
    const float unit_sphere_radius = 1.0f;
}

AstralBody::AstralBody(std::string name, Vector3 position, float radius, Color surface_color)
{
    this->name = name;
    this->position = position;
    this->radius = radius;
    this->surface_color = surface_color;

    this->build_sphere_model();
}

AstralBody::~AstralBody()
{
    this->release_sphere_model();
}

void AstralBody::set_position(Vector3 new_position)
{
    this->position = new_position;
}

void AstralBody::set_radius(float new_radius)
{
    // No rebuild needed. The model is a unit sphere and the radius is only a
    // draw-time scale.
    this->radius = new_radius;
}

void AstralBody::set_surface_color(Color new_surface_color)
{
    this->surface_color = new_surface_color;
}

void AstralBody::set_mesh_detail(int new_horizontal_bands, int new_vertical_bands)
{
    this->horizontal_bands = new_horizontal_bands;
    this->vertical_bands = new_vertical_bands;

    // The band counts are baked into the mesh, so this one does need a rebuild.
    if (this->model_ready)
    {
        this->release_sphere_model();
        this->build_sphere_model();
    }
}

void AstralBody::set_shader(Shader new_shader)
{
    if (!this->model_ready)
    {
        return;
    }

    this->sphere_model.materials[0].shader = new_shader;
}

const std::string & AstralBody::get_name() const
{
    return this->name;
}

Vector3 AstralBody::get_position() const
{
    return this->position;
}

float AstralBody::get_radius() const
{
    return this->radius;
}

Color AstralBody::get_surface_color() const
{
    return this->surface_color;
}

bool AstralBody::get_model_ready() const
{
    return this->model_ready;
}

Vector3 AstralBody::get_up_direction_at(Vector3 world_position) const
{
    Vector3 offset_from_center = Vector3Subtract(world_position, this->position);

    // Exactly at the centre there is no direction to give, so pick one rather
    // than hand back a zero vector that would break whatever normalises it.
    if (Vector3LengthSqr(offset_from_center) <= smallest_usable_length_squared)
    {
        return Vector3{ 0.0f, 1.0f, 0.0f };
    }

    return Vector3Normalize(offset_from_center);
}

float AstralBody::get_height_above_surface(Vector3 world_position) const
{
    return Vector3Distance(world_position, this->position) - this->get_surface_distance_from_center(world_position);
}

float AstralBody::get_surface_distance_from_center(Vector3 world_position) const
{
    // A plain body is a sphere, so where you are above it makes no difference.
    (void)world_position;

    return this->radius;
}

void AstralBody::draw() const
{
    // A default-constructed body never built a model, so it falls back to the
    // unlit helper rather than drawing nothing at all.
    if (!this->model_ready)
    {
        DrawSphere(this->position, this->radius, this->surface_color);
        return;
    }

    DrawModel(this->sphere_model, this->position, this->radius, this->surface_color);
}

void AstralBody::update(float delta_seconds)
{
    // Most bodies sit still. Asteroids override this.
    (void)delta_seconds;
}

void AstralBody::build_sphere_model()
{
    Mesh sphere_mesh = GenMeshSphere(unit_sphere_radius, this->horizontal_bands, this->vertical_bands);

    // LoadModelFromMesh takes the mesh over, so it must not be unloaded here.
    this->sphere_model = LoadModelFromMesh(sphere_mesh);
    this->model_ready = true;
}

void AstralBody::release_sphere_model()
{
    if (!this->model_ready)
    {
        return;
    }

    UnloadModel(this->sphere_model);
    this->model_ready = false;
}

#include "Planet.hpp"

#include "raymath.h"
#include "rlgl.h"

#include <cmath>

namespace
{
    // The six cube faces. Each is given as forward, right and up, chosen so
    // that right crossed with up gives forward. Keeping all six right-handed
    // means one triangle winding works for every face.
    const int cube_face_count = 6;

    const Vector3 face_forwards[cube_face_count] = {
        {  1.0f,  0.0f,  0.0f },
        { -1.0f,  0.0f,  0.0f },
        {  0.0f,  1.0f,  0.0f },
        {  0.0f, -1.0f,  0.0f },
        {  0.0f,  0.0f,  1.0f },
        {  0.0f,  0.0f, -1.0f }
    };

    const Vector3 face_rights[cube_face_count] = {
        {  0.0f,  0.0f, -1.0f },
        {  0.0f,  0.0f,  1.0f },
        {  0.0f,  0.0f,  1.0f },
        {  1.0f,  0.0f,  0.0f },
        {  1.0f,  0.0f,  0.0f },
        { -1.0f,  0.0f,  0.0f }
    };

    const Vector3 face_ups[cube_face_count] = {
        {  0.0f,  1.0f,  0.0f },
        {  0.0f,  1.0f,  0.0f },
        {  1.0f,  0.0f,  0.0f },
        {  0.0f,  0.0f,  1.0f },
        {  0.0f,  1.0f,  0.0f },
        {  0.0f,  1.0f,  0.0f }
    };

    // How finely the water sphere is subdivided. It is a plain sphere, so it
    // needs far less than the ground.
    const int ocean_bands = 64;

    const float unit_sphere_radius = 1.0f;
}

Planet::Planet(std::string name, Vector3 position, float radius, unsigned int terrain_seed)
    : AstralBody(name, position, radius, Color{ 255, 255, 255, 255 })
{
    this->terrain = TerrainNoise(terrain_seed, radius);

    // The base constructor already built a plain sphere. Replace it with the
    // real ground. This cannot be done by overriding, because a constructor
    // calling a virtual function gets the base version, never the override.
    this->build_terrain_model();
    this->build_ocean_model();
}

Planet::~Planet()
{
    this->release_ocean_model();
}

void Planet::set_wire_color(Color new_wire_color)
{
    this->wire_color = new_wire_color;
}

void Planet::set_wireframe_visible(bool new_wireframe_visible)
{
    this->wireframe_visible = new_wireframe_visible;
}

void Planet::set_ocean_color(Color new_ocean_color)
{
    this->ocean_color = new_ocean_color;
}

void Planet::set_shader(Shader new_shader)
{
    AstralBody::set_shader(new_shader);

    // The water is lit by the same star, so it gets the same shader. Without
    // this it would glow on the night side.
    if (this->ocean_model_ready)
    {
        this->ocean_model.materials[0].shader = new_shader;
    }
}

Color Planet::get_wire_color() const
{
    return this->wire_color;
}

bool Planet::get_wireframe_visible() const
{
    return this->wireframe_visible;
}

Color Planet::get_ocean_color() const
{
    return this->ocean_color;
}

int Planet::get_terrain_face_resolution() const
{
    return this->terrain_face_resolution;
}

const TerrainNoise & Planet::get_terrain() const
{
    return this->terrain;
}

float Planet::get_ground_distance_from_center(Vector3 direction) const
{
    return this->radius + this->terrain.get_height(direction);
}

float Planet::get_surface_distance_from_center(Vector3 world_position) const
{
    return this->get_ground_distance_from_center(this->get_up_direction_at(world_position));
}

void Planet::draw() const
{
    // The winding of the generated faces has not been eyeballed yet, and a
    // closed sphere loses almost nothing by drawing both sides. Turn this back
    // on once the terrain is known to face the right way.
    rlDisableBackfaceCulling();

    AstralBody::draw();

    rlEnableBackfaceCulling();

    if (this->ocean_model_ready)
    {
        float ocean_scale = this->radius + this->terrain.get_sea_level();

        DrawModel(this->ocean_model, this->position, ocean_scale, this->ocean_color);
    }

    if (this->wireframe_visible)
    {
        DrawSphereWires(this->position, this->radius, this->horizontal_bands, this->vertical_bands, this->wire_color);
    }
}

void Planet::build_terrain_model()
{
    this->release_sphere_model();

    Model terrain_model{};
    terrain_model.transform = MatrixIdentity();

    terrain_model.meshCount = cube_face_count;
    terrain_model.meshes = (Mesh *)MemAlloc(cube_face_count * sizeof(Mesh));

    // One material shared by all six faces, so one shader covers the planet.
    terrain_model.materialCount = 1;
    terrain_model.materials = (Material *)MemAlloc(sizeof(Material));
    terrain_model.materials[0] = LoadMaterialDefault();

    terrain_model.meshMaterial = (int *)MemAlloc(cube_face_count * sizeof(int));

    for (int face_index = 0; face_index < cube_face_count; ++face_index)
    {
        terrain_model.meshes[face_index] = this->build_terrain_face_mesh(face_forwards[face_index], face_rights[face_index], face_ups[face_index]);
        terrain_model.meshMaterial[face_index] = 0;
    }

    this->sphere_model = terrain_model;
    this->model_ready = true;
}

void Planet::build_ocean_model()
{
    this->release_ocean_model();

    Mesh ocean_mesh = GenMeshSphere(unit_sphere_radius, ocean_bands, ocean_bands);

    this->ocean_model = LoadModelFromMesh(ocean_mesh);
    this->ocean_model_ready = true;
}

void Planet::release_ocean_model()
{
    if (!this->ocean_model_ready)
    {
        return;
    }

    UnloadModel(this->ocean_model);
    this->ocean_model_ready = false;
}

Mesh Planet::build_terrain_face_mesh(Vector3 face_forward, Vector3 face_right, Vector3 face_up) const
{
    int points_along_edge = this->terrain_face_resolution + 1;
    int vertex_count = points_along_edge * points_along_edge;
    int triangle_count = this->terrain_face_resolution * this->terrain_face_resolution * 2;

    Mesh face_mesh{};
    face_mesh.vertexCount = vertex_count;
    face_mesh.triangleCount = triangle_count;

    // MemAlloc so that UnloadMesh can hand these back the way it expects to.
    face_mesh.vertices = (float *)MemAlloc(vertex_count * 3 * sizeof(float));
    face_mesh.normals = (float *)MemAlloc(vertex_count * 3 * sizeof(float));
    face_mesh.texcoords = (float *)MemAlloc(vertex_count * 2 * sizeof(float));
    face_mesh.colors = (unsigned char *)MemAlloc(vertex_count * 4 * sizeof(unsigned char));
    face_mesh.indices = (unsigned short *)MemAlloc(triangle_count * 3 * sizeof(unsigned short));

    // How far apart two neighbouring samples are, used when working out the
    // slope for the normals.
    float sample_angle = 2.0f / (float)this->terrain_face_resolution;

    for (int up_index = 0; up_index < points_along_edge; ++up_index)
    {
        for (int right_index = 0; right_index < points_along_edge; ++right_index)
        {
            // Across the face, -1 to 1 in both directions.
            float right_fraction = (float)right_index / (float)this->terrain_face_resolution * 2.0f - 1.0f;
            float up_fraction = (float)up_index / (float)this->terrain_face_resolution * 2.0f - 1.0f;

            // The point on the cube, then pushed out onto the sphere. This is
            // the whole cube-sphere trick: six squares, every vertex
            // normalised.
            Vector3 cube_point = Vector3Add(face_forward, Vector3Add(Vector3Scale(face_right, right_fraction), Vector3Scale(face_up, up_fraction)));
            Vector3 direction = Vector3Normalize(cube_point);

            float height = this->terrain.get_height(direction);

            // Built at radius 1 so that drawing can scale by the real radius,
            // which is what the base class already does.
            float unit_distance = 1.0f + height / this->radius;

            Vector3 vertex_position = Vector3Scale(direction, unit_distance);
            Vector3 vertex_normal = this->read_surface_normal(direction, sample_angle);
            Color vertex_color = this->terrain.get_ground_color(height);

            int vertex_index = up_index * points_along_edge + right_index;

            face_mesh.vertices[vertex_index * 3 + 0] = vertex_position.x;
            face_mesh.vertices[vertex_index * 3 + 1] = vertex_position.y;
            face_mesh.vertices[vertex_index * 3 + 2] = vertex_position.z;

            face_mesh.normals[vertex_index * 3 + 0] = vertex_normal.x;
            face_mesh.normals[vertex_index * 3 + 1] = vertex_normal.y;
            face_mesh.normals[vertex_index * 3 + 2] = vertex_normal.z;

            face_mesh.texcoords[vertex_index * 2 + 0] = (float)right_index / (float)this->terrain_face_resolution;
            face_mesh.texcoords[vertex_index * 2 + 1] = (float)up_index / (float)this->terrain_face_resolution;

            face_mesh.colors[vertex_index * 4 + 0] = vertex_color.r;
            face_mesh.colors[vertex_index * 4 + 1] = vertex_color.g;
            face_mesh.colors[vertex_index * 4 + 2] = vertex_color.b;
            face_mesh.colors[vertex_index * 4 + 3] = 255;
        }
    }

    int written_indices = 0;

    for (int up_index = 0; up_index < this->terrain_face_resolution; ++up_index)
    {
        for (int right_index = 0; right_index < this->terrain_face_resolution; ++right_index)
        {
            unsigned short bottom_left = (unsigned short)(up_index * points_along_edge + right_index);
            unsigned short bottom_right = (unsigned short)(bottom_left + 1);
            unsigned short top_left = (unsigned short)(bottom_left + points_along_edge);
            unsigned short top_right = (unsigned short)(top_left + 1);

            face_mesh.indices[written_indices + 0] = bottom_left;
            face_mesh.indices[written_indices + 1] = bottom_right;
            face_mesh.indices[written_indices + 2] = top_right;

            face_mesh.indices[written_indices + 3] = bottom_left;
            face_mesh.indices[written_indices + 4] = top_right;
            face_mesh.indices[written_indices + 5] = top_left;

            written_indices = written_indices + 6;
        }
    }

    UploadMesh(&face_mesh, false);

    return face_mesh;
}

Vector3 Planet::read_surface_normal(Vector3 direction, float sample_angle) const
{
    // A pair of directions along the surface, picked so they are never parallel
    // to the direction itself.
    Vector3 reference_axis{ 0.0f, 1.0f, 0.0f };

    if (fabsf(direction.y) > 0.99f)
    {
        reference_axis = Vector3{ 1.0f, 0.0f, 0.0f };
    }

    Vector3 along_surface_first = Vector3Normalize(Vector3CrossProduct(reference_axis, direction));
    Vector3 along_surface_second = Vector3CrossProduct(direction, along_surface_first);

    // Step a little way across the surface in both directions and see where the
    // ground ends up. Sampling the height field rather than the triangles is
    // what keeps the lighting smooth across the cube seams.
    Vector3 first_direction = Vector3Normalize(Vector3Add(direction, Vector3Scale(along_surface_first, sample_angle)));
    Vector3 second_direction = Vector3Normalize(Vector3Add(direction, Vector3Scale(along_surface_second, sample_angle)));

    Vector3 center_point = Vector3Scale(direction, this->get_ground_distance_from_center(direction));
    Vector3 first_point = Vector3Scale(first_direction, this->get_ground_distance_from_center(first_direction));
    Vector3 second_point = Vector3Scale(second_direction, this->get_ground_distance_from_center(second_direction));

    Vector3 surface_normal = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(first_point, center_point), Vector3Subtract(second_point, center_point)));

    // Force it to point away from the centre, so the winding of the samples
    // cannot leave a face lit from inside.
    if (Vector3DotProduct(surface_normal, direction) < 0.0f)
    {
        surface_normal = Vector3Negate(surface_normal);
    }

    return surface_normal;
}

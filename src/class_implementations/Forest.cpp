#include "Forest.hpp"

#include "Planet.hpp"
#include "TerrainNoise.hpp"

#include "raymath.h"

#include <cmath>

namespace
{
    // Both models are built at size 1 and scaled when drawn, so every tree can
    // be a different size without a mesh of its own.
    const float unit_size = 1.0f;

    // Raylib builds a cylinder and a cone standing on the Y axis, which is the
    // direction each tree has to be turned away from.
    const Vector3 model_up_direction{ 0.0f, 1.0f, 0.0f };

    const int trunk_sides = 6;
    const int foliage_sides = 7;

    // Where the leaves start up the trunk, as a fraction of the whole tree.
    const float foliage_start_fraction = 0.45f;

    // Rotating by less than this is not worth the trouble, and the axis would
    // be too short to normalise anyway.
    const float smallest_turn_radians = 0.0001f;
}

Forest::~Forest()
{
    this->release_models();
}

void Forest::set_trunk_color(Color new_trunk_color)
{
    this->trunk_color = new_trunk_color;
}

void Forest::set_visible_distance(float new_visible_distance)
{
    this->visible_distance = new_visible_distance;
}

Color Forest::get_trunk_color() const
{
    return this->trunk_color;
}

float Forest::get_visible_distance() const
{
    return this->visible_distance;
}

int Forest::get_tree_count() const
{
    return (int)this->trees.size();
}

int Forest::count_visible_trees(Vector3 camera_position) const
{
    int visible_count = 0;
    float visible_distance_squared = this->visible_distance * this->visible_distance;

    for (int tree_index = 0; tree_index < (int)this->trees.size(); ++tree_index)
    {
        if (Vector3DistanceSqr(this->trees[tree_index].base_position, camera_position) <= visible_distance_squared)
        {
            visible_count = visible_count + 1;
        }
    }

    return visible_count;
}

void Forest::set_shader(Shader new_shader)
{
    if (!this->models_ready)
    {
        return;
    }

    this->trunk_model.materials[0].shader = new_shader;
    this->foliage_model.materials[0].shader = new_shader;
}

void Forest::plant_on(const Planet & planet, int attempt_count, unsigned int seed)
{
    this->trees.clear();

    if (!this->models_ready)
    {
        this->build_models();
    }

    const TerrainNoise & terrain = planet.get_terrain();

    SetRandomSeed(seed);

    for (int attempt_index = 0; attempt_index < attempt_count; ++attempt_index)
    {
        // Picking the height first and the angle second spreads the attempts
        // evenly over the sphere. Two angles would bunch them at the poles.
        float height_on_axis = (float)GetRandomValue(-10000, 10000) / 10000.0f;
        float angle_around_axis = (float)GetRandomValue(0, 10000) / 10000.0f * 2.0f * PI;
        float ring_radius = sqrtf(1.0f - height_on_axis * height_on_axis);

        Vector3 direction{ ring_radius * cosf(angle_around_axis), height_on_axis, ring_radius * sinf(angle_around_axis) };

        float height_above_sea = terrain.get_height_above_sea(direction);

        // Nothing in the sea, nothing on the beach, nothing above the treeline.
        if (height_above_sea < this->smallest_height_above_sea)
        {
            continue;
        }
        if (height_above_sea > this->largest_height_above_sea)
        {
            continue;
        }

        Tree tree;

        // Sits on the ground the mesh actually built, so trees do not float or
        // sink into the hills.
        float ground_distance = planet.get_ground_distance_from_center(direction);

        tree.base_position = Vector3Add(planet.get_position(), Vector3Scale(direction, ground_distance));
        tree.up_direction = direction;

        tree.height = 4.0f + (float)GetRandomValue(0, 1000) / 1000.0f * 5.0f;
        tree.trunk_radius = tree.height * 0.055f;
        tree.foliage_radius = tree.height * 0.33f;

        // A little colour variation so a stand of trees is not one flat block.
        int green_shift = GetRandomValue(-16, 16);
        tree.foliage_color = Color{ (unsigned char)(58 + green_shift / 2), (unsigned char)(94 + green_shift), (unsigned char)(52 + green_shift / 3), 255 };

        this->trees.push_back(tree);
    }
}

void Forest::draw(Vector3 camera_position) const
{
    if (!this->models_ready)
    {
        return;
    }

    float visible_distance_squared = this->visible_distance * this->visible_distance;

    for (int tree_index = 0; tree_index < (int)this->trees.size(); ++tree_index)
    {
        const Tree & tree = this->trees[tree_index];

        if (Vector3DistanceSqr(tree.base_position, camera_position) > visible_distance_squared)
        {
            continue;
        }

        // Turn the model from standing on the Y axis to standing on the ground
        // here. The axis to turn about is perpendicular to both.
        Vector3 turn_axis = Vector3CrossProduct(model_up_direction, tree.up_direction);
        float turn_radians = acosf(Clamp(Vector3DotProduct(model_up_direction, tree.up_direction), -1.0f, 1.0f));

        // Already upright, or upside down at the far pole, leaves no axis to
        // turn about.
        if (Vector3LengthSqr(turn_axis) < smallest_turn_radians)
        {
            turn_axis = Vector3{ 1.0f, 0.0f, 0.0f };
        }

        float turn_degrees = turn_radians * RAD2DEG;

        Vector3 trunk_scale{ tree.trunk_radius, tree.height * foliage_start_fraction, tree.trunk_radius };
        DrawModelEx(this->trunk_model, tree.base_position, turn_axis, turn_degrees, trunk_scale, this->trunk_color);

        // The leaves start part way up the trunk.
        Vector3 foliage_base = Vector3Add(tree.base_position, Vector3Scale(tree.up_direction, tree.height * foliage_start_fraction));
        Vector3 foliage_scale{ tree.foliage_radius, tree.height * (1.0f - foliage_start_fraction), tree.foliage_radius };

        DrawModelEx(this->foliage_model, foliage_base, turn_axis, turn_degrees, foliage_scale, tree.foliage_color);
    }
}

void Forest::build_models()
{
    this->release_models();

    Mesh trunk_mesh = GenMeshCylinder(unit_size, unit_size, trunk_sides);
    Mesh foliage_mesh = GenMeshCone(unit_size, unit_size, foliage_sides);

    this->trunk_model = LoadModelFromMesh(trunk_mesh);
    this->foliage_model = LoadModelFromMesh(foliage_mesh);
    this->models_ready = true;
}

void Forest::release_models()
{
    if (!this->models_ready)
    {
        return;
    }

    UnloadModel(this->trunk_model);
    UnloadModel(this->foliage_model);
    this->models_ready = false;
}

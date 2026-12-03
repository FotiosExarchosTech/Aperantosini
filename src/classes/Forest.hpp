#pragma once

#include <vector>

#include "raylib.h"

class Planet;

// One tree, worked out once when the forest is planted and then left alone.
struct Tree
{
    Vector3 base_position{ 0.0f, 0.0f, 0.0f };

    // Straight up out of the ground here, which on a sphere is different for
    // every tree.
    Vector3 up_direction{ 0.0f, 1.0f, 0.0f };

    float height = 6.0f;
    float trunk_radius = 0.35f;
    float foliage_radius = 2.2f;
    Color foliage_color{ 58, 94, 52, 255 };
};

class Forest
{
private:
    std::vector<Tree> trees;

    // A trunk and a cone of leaves, built once at size 1 and scaled per tree.
    Model trunk_model{};
    Model foliage_model{};
    bool models_ready = false;

    Color trunk_color{ 74, 56, 42, 255 };

    // Trees further than this from the camera are skipped. Without it every
    // tree on the planet is drawn every frame, including the ones behind it.
    float visible_distance = 420.0f;

    // Trees are only planted on ground at least this far above the water, so
    // none of them stand in the sea or on the beach.
    float smallest_height_above_sea = 2.5f;

    // Nothing grows above this, so the mountain tops stay bare.
    float largest_height_above_sea = 46.0f;

    void build_models();
    void release_models();

public:
    void set_trunk_color(Color new_trunk_color);
    void set_visible_distance(float new_visible_distance);

    Color get_trunk_color() const;
    float get_visible_distance() const;
    int get_tree_count() const;

    // How many trees were actually drawn last time, which is the number worth
    // watching if the frame rate drops.
    int count_visible_trees(Vector3 camera_position) const;

    void set_shader(Shader new_shader);

    // Scatters attempt_count candidate spots over the planet and keeps the ones
    // that land on suitable ground, so the tree count comes out lower than the
    // number asked for.
    void plant_on(const Planet & planet, int attempt_count, unsigned int seed);

    void draw(Vector3 camera_position) const;

    Forest() = default;

    // Holds two models on the GPU, which have to be handed back.
    ~Forest();

    Forest(const Forest & other) = delete;
    Forest & operator=(const Forest & other) = delete;
};

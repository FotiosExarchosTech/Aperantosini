#pragma once

#include "raylib.h"

#include "FastNoiseLite.h"

class TerrainNoise
{
private:
    // Very low frequency. Decides land against ocean, nothing finer.
    FastNoiseLite continent_noise;

    // Low frequency. Decides where mountain ranges are allowed to exist, so
    // they come in a few ranges rather than spikes everywhere.
    FastNoiseLite mountain_mask_noise;

    // Ridged, mid frequency. The ranges themselves.
    FastNoiseLite ridge_noise;

    // High frequency. Roughness and hills.
    FastNoiseLite detail_noise;

    unsigned int seed = 1;

    // Everything below is in world units, measured from the planet's nominal
    // radius. Positive is up.
    float continent_amplitude = 26.0f;
    float mountain_amplitude = 95.0f;
    float detail_amplitude = 4.0f;

    // Where the water sits. Terrain is never clamped to this, so there is real
    // sea floor underneath and coastlines fall out on their own.
    float sea_level = 0.0f;

    // Mask values below this grow no mountains at all. Raising it leaves more
    // plains.
    float mountain_mask_threshold = 0.25f;

public:
    void set_sea_level(float new_sea_level);
    void set_continent_amplitude(float new_continent_amplitude);
    void set_mountain_amplitude(float new_mountain_amplitude);
    void set_detail_amplitude(float new_detail_amplitude);
    void set_mountain_mask_threshold(float new_mountain_mask_threshold);

    unsigned int get_seed() const;
    float get_sea_level() const;
    float get_continent_amplitude() const;
    float get_mountain_amplitude() const;
    float get_detail_amplitude() const;
    float get_mountain_mask_threshold() const;

    // Height above the nominal radius, in world units. A pure function of the
    // direction and the seed, which is what keeps every level of detail
    // agreeing with every other one.
    float get_height(Vector3 direction) const;

    // How far above water this height is. Negative means it is underwater.
    float get_height_above_sea(Vector3 direction) const;

    // Ground colour for a height, from sea floor through beach and grass to
    // bare rock and snow.
    Color get_ground_color(float height) const;

    TerrainNoise() = default;
    TerrainNoise(unsigned int seed, float planet_radius);
};

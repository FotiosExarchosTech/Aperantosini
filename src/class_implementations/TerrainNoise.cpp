#include "TerrainNoise.hpp"

#include "raymath.h"

#include <cmath>

namespace
{
    // Frequencies are quoted for a planet of this radius and scaled for any
    // other, so a bigger world gets more continents rather than bigger ones.
    const float reference_planet_radius = 1000.0f;

    const float continent_frequency = 0.9f;
    const float mountain_mask_frequency = 1.7f;
    const float ridge_frequency = 3.4f;
    const float detail_frequency = 14.0f;

    // Colours the ground fades between, lowest first.
    const Color sea_floor_color{ 58, 58, 52, 255 };
    const Color sand_color{ 186, 172, 130, 255 };
    const Color grass_color{ 86, 124, 74, 255 };
    const Color rock_color{ 112, 106, 98, 255 };
    const Color snow_color{ 236, 238, 242, 255 };

    Color mix_colors(Color first_color, Color second_color, float weight)
    {
        Color mixed_color{ 0, 0, 0, 255 };

        mixed_color.r = (unsigned char)(first_color.r + (second_color.r - first_color.r) * weight);
        mixed_color.g = (unsigned char)(first_color.g + (second_color.g - first_color.g) * weight);
        mixed_color.b = (unsigned char)(first_color.b + (second_color.b - first_color.b) * weight);
        mixed_color.a = 255;

        return mixed_color;
    }
}

TerrainNoise::TerrainNoise(unsigned int seed, float planet_radius)
{
    this->seed = seed;

    // Bigger planets get proportionally more features rather than larger ones.
    float frequency_scale = reference_planet_radius / planet_radius;

    this->continent_noise.SetSeed((int)seed);
    this->continent_noise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    this->continent_noise.SetFractalType(FastNoiseLite::FractalType_FBm);
    this->continent_noise.SetFractalOctaves(4);
    this->continent_noise.SetFrequency(continent_frequency * frequency_scale);

    // Offset seeds so the layers are independent. Reusing one seed would make
    // the mountains sit exactly on the continent edges.
    this->mountain_mask_noise.SetSeed((int)seed + 1031);
    this->mountain_mask_noise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    this->mountain_mask_noise.SetFractalType(FastNoiseLite::FractalType_FBm);
    this->mountain_mask_noise.SetFractalOctaves(2);
    this->mountain_mask_noise.SetFrequency(mountain_mask_frequency * frequency_scale);

    this->ridge_noise.SetSeed((int)seed + 7717);
    this->ridge_noise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    this->ridge_noise.SetFractalType(FastNoiseLite::FractalType_Ridged);
    this->ridge_noise.SetFractalOctaves(5);
    this->ridge_noise.SetFrequency(ridge_frequency * frequency_scale);

    this->detail_noise.SetSeed((int)seed + 4421);
    this->detail_noise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    this->detail_noise.SetFractalType(FastNoiseLite::FractalType_FBm);
    this->detail_noise.SetFractalOctaves(3);
    this->detail_noise.SetFrequency(detail_frequency * frequency_scale);
}

void TerrainNoise::set_sea_level(float new_sea_level)
{
    this->sea_level = new_sea_level;
}

void TerrainNoise::set_continent_amplitude(float new_continent_amplitude)
{
    this->continent_amplitude = new_continent_amplitude;
}

void TerrainNoise::set_mountain_amplitude(float new_mountain_amplitude)
{
    this->mountain_amplitude = new_mountain_amplitude;
}

void TerrainNoise::set_detail_amplitude(float new_detail_amplitude)
{
    this->detail_amplitude = new_detail_amplitude;
}

void TerrainNoise::set_mountain_mask_threshold(float new_mountain_mask_threshold)
{
    this->mountain_mask_threshold = new_mountain_mask_threshold;
}

unsigned int TerrainNoise::get_seed() const
{
    return this->seed;
}

float TerrainNoise::get_sea_level() const
{
    return this->sea_level;
}

float TerrainNoise::get_continent_amplitude() const
{
    return this->continent_amplitude;
}

float TerrainNoise::get_mountain_amplitude() const
{
    return this->mountain_amplitude;
}

float TerrainNoise::get_detail_amplitude() const
{
    return this->detail_amplitude;
}

float TerrainNoise::get_mountain_mask_threshold() const
{
    return this->mountain_mask_threshold;
}

float TerrainNoise::get_height(Vector3 direction) const
{
    // Sampled in 3D at the direction itself, never from a flat image wrapped
    // around the sphere. That is what leaves no seam and no pinch at the poles.
    Vector3 sample_point = Vector3Normalize(direction);

    // Continents. Noise comes back roughly -1 to 1.
    float continent_value = this->continent_noise.GetNoise(sample_point.x, sample_point.y, sample_point.z);
    float height = continent_value * this->continent_amplitude;

    // Where ranges are allowed. Below the threshold this is zero, which is what
    // leaves plains between them.
    float mask_value = this->mountain_mask_noise.GetNoise(sample_point.x, sample_point.y, sample_point.z);
    float mask_strength = (mask_value - this->mountain_mask_threshold) / (1.0f - this->mountain_mask_threshold);

    if (mask_strength > 0.0f)
    {
        // Ridged noise arrives roughly -1 to 1 as well. Lifting it to 0 to 1
        // keeps ranges above the plains instead of cutting trenches.
        float ridge_value = this->ridge_noise.GetNoise(sample_point.x, sample_point.y, sample_point.z);
        float ridge_strength = (ridge_value + 1.0f) * 0.5f;

        // Squaring the mask sharpens the edge of a range rather than letting it
        // fade in across half a continent.
        height = height + ridge_strength * mask_strength * mask_strength * this->mountain_amplitude;
    }

    // Roughness everywhere.
    float detail_value = this->detail_noise.GetNoise(sample_point.x, sample_point.y, sample_point.z);
    height = height + detail_value * this->detail_amplitude;

    return height;
}

float TerrainNoise::get_height_above_sea(Vector3 direction) const
{
    return this->get_height(direction) - this->sea_level;
}

Color TerrainNoise::get_ground_color(float height) const
{
    float height_above_sea = height - this->sea_level;

    // Underwater, fading from sand at the shore to dark sea floor with depth.
    if (height_above_sea <= 0.0f)
    {
        float depth_fraction = Clamp(-height_above_sea / 22.0f, 0.0f, 1.0f);

        return mix_colors(sand_color, sea_floor_color, depth_fraction);
    }

    // Beach, a narrow band just above the water.
    if (height_above_sea < 3.0f)
    {
        return mix_colors(sand_color, grass_color, height_above_sea / 3.0f);
    }

    // Grass up to where it gives way to bare rock.
    if (height_above_sea < 42.0f)
    {
        return mix_colors(grass_color, rock_color, (height_above_sea - 3.0f) / 39.0f);
    }

    // Rock, then snow on the peaks.
    if (height_above_sea < 78.0f)
    {
        return mix_colors(rock_color, snow_color, (height_above_sea - 42.0f) / 36.0f);
    }

    return snow_color;
}

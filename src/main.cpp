#include <vector>

#include "classes/Asteroid.hpp"
#include "classes/AstralBody.hpp"
#include "classes/CreatorMovement.hpp"
#include "classes/Forest.hpp"
#include "classes/Lighting.hpp"
#include "classes/Planet.hpp"
#include "classes/Sky.hpp"
#include "classes/Star.hpp"

#include "raylib.h"
#include "rlgl.h"

namespace
{
    const int window_width = 1280;
    const int window_height = 720;

    const float camera_field_of_view_degrees = 60.0f;

    // The rule is to push the radius as high as performance allows, and stage 1
    // could carry about 100 km before float jitter shows. It is kept small on
    // purpose for now: at 100 km the horizon is 585 m away, so there is nothing
    // on screen to tell you whether the controller is actually working. Raise
    // this once there is terrain, and again once stage 2 lands the floating
    // origin.
    const float planet_radius = 1000.0f;

    const Vector3 planet_center{ 0.0f, 0.0f, 0.0f };

    // Off to one side rather than straight overhead, so the terminator falls
    // across the planet where you can see it.
    const Vector3 star_center{ 14000.0f, 5000.0f, -11000.0f };
    const float star_radius = 1600.0f;

    // A 1 km planet needs to be visible from well outside itself, which the
    // raylib default far plane of 1000 cannot do. Stage 3 replaces this with a
    // logarithmic depth buffer.
    const double near_clip_distance = 0.05;
    const double far_clip_distance = 50000.0;

    // How long the control hints stay up before getting out of the way.
    const double hint_visible_seconds = 10.0;

    const int star_field_count = 1400;
    const unsigned int star_field_seed = 20261202;

    // Thin enough that climbing out of it is quick, thick enough that the fade
    // reads as a transition rather than a switch.
    const float atmosphere_thickness = 220.0f;

    const unsigned int terrain_seed = 90210;

    // Candidate spots, not trees. The ones that land in the sea or above the
    // treeline are thrown away, so the real count comes out lower.
    const int forest_attempt_count = 26000;
    const unsigned int forest_seed = 5150;
}

int main()
{
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(window_width, window_height, "Aperantosini");
    SetTargetFPS(60);

    rlSetClipPlanes(near_clip_distance, far_clip_distance);

    // Everything holding something on the GPU lives inside this block, so it is
    // all handed back while the window is still open. Destroying a model or a
    // shader after CloseWindow would be too late.
    {
        Lighting lighting;

        Planet first_planet("Aperantos I", planet_center, planet_radius, terrain_seed);

        Forest forest;
        forest.plant_on(first_planet, forest_attempt_count, forest_seed);

        Star first_star("Aperantos", star_center, star_radius, Color{ 255, 248, 222, 255 }, Color{ 255, 240, 205, 255 });
        first_star.set_light_intensity(1.15f);
        first_star.set_light_half_distance(26000.0f);

        Asteroid first_asteroid("Rock 001", Vector3{ 1400.0f, 600.0f, 0.0f }, 45.0f, Color{ 128, 120, 112, 255 }, 1001);
        first_asteroid.set_velocity(Vector3{ -8.0f, 0.0f, 4.0f });
        first_asteroid.set_spin(Vector3{ 0.3f, 1.0f, 0.2f }, 0.4f);

        // The star lights these two. It is never attached to itself, which is
        // what keeps it drawing at full brightness.
        lighting.attach_to(first_planet);
        lighting.attach_to(first_asteroid);
        forest.set_shader(lighting.get_shader());

        // Pointers, not copies, so the right draw and update run for each kind
        // of body. Nothing is owned here: the bodies above outlive the loop.
        std::vector<AstralBody *> bodies;
        bodies.push_back(&first_planet);
        bodies.push_back(&first_star);
        bodies.push_back(&first_asteroid);

        Sky sky(star_field_count, star_field_seed, atmosphere_thickness);

        // Standing on the north pole, on whatever the ground turned out to be
        // there rather than on the nominal radius.
        Vector3 north_pole_direction{ 0.0f, 1.0f, 0.0f };
        float ground_at_pole = first_planet.get_ground_distance_from_center(north_pole_direction);
        Vector3 start_position{ 0.0f, ground_at_pole + 1.7f, 0.0f };

        CreatorMovement creator(start_position);
        creator.set_mouse_look(true);
        creator.set_flying(false);

        // Everything the creator can stand on, fall towards or bump into.
        for (int body_index = 0; body_index < (int)bodies.size(); ++body_index)
        {
            creator.add_body(bodies[body_index]);
        }

        Camera3D camera{};
        camera.fovy = camera_field_of_view_degrees;
        camera.projection = CAMERA_PERSPECTIVE;

        bool debug_overlay_visible = false;

        while (!WindowShouldClose())
        {
            // Seconds elapsed since the previous frame. Every movement is scaled
            // by this so the speed stays the same whatever the frame rate.
            float delta_seconds = GetFrameTime();

            if (IsKeyPressed(KEY_TAB))
            {
                creator.toggle_mouse_look();
            }
            if (IsKeyPressed(KEY_F))
            {
                creator.toggle_flying();
            }
            if (creator.get_flying_enabled())
            {
                creator.change_fly_speed_by_steps(GetMouseWheelMove());
            }
            if (IsKeyPressed(KEY_F3))
            {
                debug_overlay_visible = !debug_overlay_visible;
                first_planet.set_wireframe_visible(debug_overlay_visible);
            }

            for (int body_index = 0; body_index < (int)bodies.size(); ++body_index)
            {
                bodies[body_index]->update(delta_seconds);
            }

            creator.update(delta_seconds);
            creator.apply_to(camera);

            // Pushed every frame because the star will eventually move.
            lighting.apply_star(first_star);

            float height_above_surface = creator.get_height_above_surface();

            BeginDrawing();
                ClearBackground(sky.get_background_color(height_above_surface));

                BeginMode3D(camera);
                    sky.draw_stars(creator.get_position(), height_above_surface);

                    for (int body_index = 0; body_index < (int)bodies.size(); ++body_index)
                    {
                        bodies[body_index]->draw();
                    }

                    forest.draw(creator.get_position());
                EndMode3D();

                if (GetTime() < hint_visible_seconds)
                {
                    DrawText("WASD move    SPACE jump    SHIFT boost    F god mode", 20, window_height - 64, 18, Fade(RAYWHITE, 0.65f));
                    DrawText("mouse look    wheel god mode speed    TAB release mouse    F3 debug    ESC quit", 20, window_height - 40, 18, Fade(RAYWHITE, 0.65f));
                }

                if (debug_overlay_visible)
                {
                    DrawRectangle(0, 0, 360, 284, Fade(BLACK, 0.55f));

                    DrawText(TextFormat("fps                %i", GetFPS()), 16, 14, 18, LIME);
                    DrawText(TextFormat("height above srf   %.2f m", height_above_surface), 16, 38, 18, LIME);
                    DrawText(TextFormat("mode               %s", creator.get_flying_enabled() ? "flying" : "walking"), 16, 62, 18, LIME);

                    Vector3 creator_position = creator.get_position();
                    DrawText(TextFormat("position           %.0f %.0f %.0f", creator_position.x, creator_position.y, creator_position.z), 16, 86, 18, LIME);
                    DrawText(TextFormat("sunlight           %.3f", first_star.get_light_strength_at(creator_position)), 16, 110, 18, LIME);
                    DrawText(TextFormat("shader             %s", lighting.get_shader_ready() ? "lit" : "FAILED, unlit"), 16, 134, 18, lighting.get_shader_ready() ? LIME : RED);
                    DrawText(TextFormat("fly speed          %.1f /s", creator.get_fly_speed()), 16, 158, 18, LIME);

                    AstralBody * dominant_body = creator.get_dominant_body();
                    DrawText(TextFormat("nearest body       %s", dominant_body != nullptr ? dominant_body->get_name().c_str() : "none"), 16, 182, 18, LIME);
                    AstralBody * aiming_at = creator.get_aim_target_body();
                    DrawText(TextFormat("aiming at          %s", aiming_at != nullptr ? aiming_at->get_name().c_str() : "free look"), 16, 254, 18, aiming_at != nullptr ? YELLOW : LIME);

                    AstralBody * standing_on = creator.get_grounded_body();
                    DrawText(TextFormat("standing on        %s", standing_on != nullptr ? standing_on->get_name().c_str() : "airborne"), 16, 206, 18, LIME);
                    DrawText(TextFormat("trees              %i of %i", forest.count_visible_trees(creator.get_position()), forest.get_tree_count()), 16, 230, 18, LIME);
                }
            EndDrawing();
        }
    }

    CloseWindow();
    return 0;
}

#pragma once

#include <vector>

#include "raylib.h"

class AstralBody;

class CreatorMovement
{
private:
    // Where the creator is in the world.
    Vector3 position{ 0.0f, 0.0f, 0.0f };

    // Where the creator is looking, in world directions, and the one piece of
    // state the view is built from. Kept in world space on purpose: when the
    // local up changes, the gaze must not move with it. Deriving the gaze from a
    // tangent-plane forward instead means every change of up drags the view
    // somewhere the creator never asked to look.
    Vector3 look_direction{ 0.0f, 0.0f, -1.0f };

    // Every body that can be stood on, fallen towards or bumped into. Not
    // owned: whoever created the bodies outlives this.
    std::vector<AstralBody *> bodies;

    // Whichever body currently owns the creator. Gravity comes from this one,
    // and so does the height readout. It is sticky on purpose: a challenger has
    // to be clearly nearer before it takes over, or two bodies at nearly the
    // same distance would trade the creator back and forth every frame.
    AstralBody * dominant_body = nullptr;

    // Whatever is being stood on, if anything. Ground contact outranks
    // distance, so walking on a small rock never loses it to a big planet that
    // happens to be close.
    AstralBody * grounded_body = nullptr;

    // The body the view is currently swinging round to face, set when the
    // dominant body changes while airborne. Null once the aim is finished or the
    // creator takes the view back with the mouse.
    AstralBody * aim_target_body = nullptr;

    // Straight away from the dominant body, but eased towards it rather than
    // snapped, so a change of body rolls the horizon over instead of flipping
    // it.
    Vector3 up_direction{ 0.0f, 1.0f, 0.0f };

    // Worked out from look_direction and up_direction every frame, never
    // carried between frames. forward_direction is the gaze flattened onto the
    // ground, which is the direction walking travels along.
    Vector3 forward_direction{ 0.0f, 0.0f, -1.0f };
    Vector3 right_direction{ 1.0f, 0.0f, 0.0f };

    // Metres per second away from the surface. Gravity pulls it down, jumping
    // pushes it up, and it is ignored while flying.
    float vertical_speed = 0.0f;

    bool mouse_look_enabled = true;
    bool flying_enabled = true;

    // Steps of update, not things to call from outside.
    void update_look_from_mouse();
    void update_walking(float delta_seconds);
    void update_flying(float delta_seconds);
    void pick_dominant_body();

    // Eases up_direction towards the dominant body's. Called once a frame, not
    // once per rebuild, or the easing would run several times a frame.
    void advance_up_direction(float delta_seconds);

    // Swings the gaze round to the body being handed over to, so the creator
    // ends up facing whatever they are heading for rather than wherever the old
    // body happened to leave them pointing.
    void advance_aim_at_target(float delta_seconds);

    // Rebuilds forward_direction and right_direction from the gaze and the
    // local up. Cheap, and safe to call as often as needed.
    void rebuild_direction_vectors();

    // Stops the gaze from tipping past straight up or straight down.
    void clamp_look_direction();

    Vector3 read_movement_request(bool steer_with_look, bool include_vertical_keys);
    float read_current_speed(float base_speed_per_second);

    // Pushes the creator back out of any body they have ended up inside, and
    // records the nearest one touched as what is being stood on. Returns true if
    // anything was touched at all.
    bool resolve_body_collisions();

public:
    // Tunables, public on purpose so they can be adjusted while running.
    float walk_speed_per_second = 6.0f; // world units travelled per second on foot
    float fly_speed_per_second = 40.0f; // world units travelled per second in god mode
    float fly_speed_smallest = 1.0f; // slowest god mode speed the wheel can reach
    float fly_speed_largest = 20000.0f; // fastest god mode speed the wheel can reach
    float fly_speed_step_multiplier = 1.3f; // how much one wheel notch changes the speed
    float boost_multiplier = 4.0f; // applied while the boost key is held
    float mouse_sensitivity = 0.0025f; // radians turned per pixel of mouse movement
    float gravity_per_second_squared = 9.81f; // pull towards the dominant body
    float jump_speed = 5.0f; // launch speed away from the surface
    float eye_height = 1.7f; // height of the eyes above a surface when standing

    // How fast the horizon rolls over to a new up. Higher turns faster.
    float up_alignment_rate = 3.0f;

    // How fast the gaze swings round to the body being handed over to. Zero
    // leaves the view wherever the creator last pointed it.
    float handover_aim_rate = 4.0f;

    // Once the gaze is this close to the body, the aim is finished and the view
    // belongs to the creator again.
    float handover_aim_finished_radians = 0.02f;

    // How much nearer a challenger must be before it takes the creator over.
    // The fixed part stops the flutter when two surfaces are a hair apart, and
    // the fraction widens the margin out in open space where it matters.
    float dominant_switch_margin = 3.0f;
    float dominant_switch_fraction = 0.1f;

    void set_position(Vector3 new_position);
    void set_look_direction(Vector3 new_look_direction);
    void set_mouse_look(bool new_mouse_look_enabled);
    void set_flying(bool new_flying_enabled);
    void set_fly_speed(float new_fly_speed_per_second);

    Vector3 get_position() const;
    Vector3 get_forward_direction() const;
    Vector3 get_right_direction() const;
    Vector3 get_up_direction() const;

    // Where the head is actually pointing. This is the direction god mode
    // travels in.
    Vector3 get_look_direction() const;

    float get_fly_speed() const;
    float get_height_above_surface() const;
    AstralBody * get_dominant_body() const;

    // What is being stood on, or nothing while airborne.
    AstralBody * get_grounded_body() const;

    // What the view is swinging round to face, or nothing when the view is the
    // creator's own.
    AstralBody * get_aim_target_body() const;

    bool get_mouse_look_enabled() const;
    bool get_flying_enabled() const;

    void add_body(AstralBody * body);
    void clear_bodies();

    // Snaps the horizon to the dominant body with no easing. For placing the
    // creator somewhere, where easing would mean starting off tilted.
    void align_up_immediately();

    // Points the gaze straight at a body at once, with no swing.
    void look_at_body(const AstralBody & body);

    // Multiplies the fly speed, so one notch does something useful whether you
    // are crawling along or crossing a system. Positive steps speed up.
    void change_fly_speed_by_steps(float steps);

    // Reads keyboard and mouse input, then advances the creator by delta_seconds.
    void update(float delta_seconds);

    // Copies the current position and orientation into a camera.
    void apply_to(Camera3D & camera) const;

    void toggle_mouse_look();
    void toggle_flying();

    CreatorMovement() = default;
    CreatorMovement(Vector3 position);
};

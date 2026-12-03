#include "CreatorMovement.hpp"

#include "AstralBody.hpp"

#include "raymath.h"

#include <cmath>

namespace
{
    // How far the gaze may tip up or down from the ground. Stopping just short
    // of straight up keeps the view from turning over.
    const float maximum_vertical_look_radians = 89.0f * DEG2RAD;

    // Below this a vector is too short to normalise and has to be rebuilt from
    // something else.
    const float smallest_usable_length_squared = 0.000001f;

    // Below this two directions are the same for all practical purposes and
    // there is no axis between them worth turning about.
    const float smallest_usable_turn_radians = 0.00001f;

    // How far the mouse has to move before it counts as the creator taking the
    // view back from an automatic aim.
    const float mouse_takeover_pixels = 1.0f;
}

CreatorMovement::CreatorMovement(Vector3 position)
{
    this->position = position;
}

void CreatorMovement::set_position(Vector3 new_position)
{
    this->position = new_position;

    // Placed somewhere new, so there is no old horizon worth easing away from
    // and nothing left to finish aiming at.
    this->grounded_body = nullptr;
    this->dominant_body = nullptr;
    this->aim_target_body = nullptr;

    this->pick_dominant_body();
    this->align_up_immediately();
}

void CreatorMovement::set_look_direction(Vector3 new_look_direction)
{
    if (Vector3LengthSqr(new_look_direction) <= smallest_usable_length_squared)
    {
        return;
    }

    this->look_direction = Vector3Normalize(new_look_direction);

    this->clamp_look_direction();
    this->rebuild_direction_vectors();
}

void CreatorMovement::set_mouse_look(bool new_mouse_look_enabled)
{
    this->mouse_look_enabled = new_mouse_look_enabled;

    if (this->mouse_look_enabled)
    {
        DisableCursor();
    }
    else
    {
        EnableCursor();
    }
}

void CreatorMovement::set_flying(bool new_flying_enabled)
{
    this->flying_enabled = new_flying_enabled;

    // Leaving god mode should not carry an old fall speed into the walk.
    this->vertical_speed = 0.0f;
}

void CreatorMovement::set_fly_speed(float new_fly_speed_per_second)
{
    this->fly_speed_per_second = Clamp(new_fly_speed_per_second, this->fly_speed_smallest, this->fly_speed_largest);
}

Vector3 CreatorMovement::get_position() const
{
    return this->position;
}

Vector3 CreatorMovement::get_forward_direction() const
{
    return this->forward_direction;
}

Vector3 CreatorMovement::get_right_direction() const
{
    return this->right_direction;
}

Vector3 CreatorMovement::get_up_direction() const
{
    return this->up_direction;
}

Vector3 CreatorMovement::get_look_direction() const
{
    return this->look_direction;
}

float CreatorMovement::get_fly_speed() const
{
    return this->fly_speed_per_second;
}

float CreatorMovement::get_height_above_surface() const
{
    // With nothing to measure against there is no meaningful height, and zero
    // would read as standing on the ground.
    if (this->dominant_body == nullptr)
    {
        return 0.0f;
    }

    return this->dominant_body->get_height_above_surface(this->position);
}

AstralBody * CreatorMovement::get_dominant_body() const
{
    return this->dominant_body;
}

AstralBody * CreatorMovement::get_grounded_body() const
{
    return this->grounded_body;
}

AstralBody * CreatorMovement::get_aim_target_body() const
{
    return this->aim_target_body;
}

bool CreatorMovement::get_mouse_look_enabled() const
{
    return this->mouse_look_enabled;
}

bool CreatorMovement::get_flying_enabled() const
{
    return this->flying_enabled;
}

void CreatorMovement::add_body(AstralBody * body)
{
    if (body == nullptr)
    {
        return;
    }

    this->bodies.push_back(body);

    this->pick_dominant_body();
    this->align_up_immediately();
}

void CreatorMovement::clear_bodies()
{
    this->bodies.clear();

    this->dominant_body = nullptr;
    this->grounded_body = nullptr;
    this->aim_target_body = nullptr;
}

void CreatorMovement::align_up_immediately()
{
    if (this->dominant_body != nullptr)
    {
        this->up_direction = this->dominant_body->get_up_direction_at(this->position);
    }

    this->clamp_look_direction();
    this->rebuild_direction_vectors();
}

void CreatorMovement::look_at_body(const AstralBody & body)
{
    this->set_look_direction(Vector3Subtract(body.get_position(), this->position));

    this->aim_target_body = nullptr;
}

void CreatorMovement::change_fly_speed_by_steps(float steps)
{
    if (steps == 0.0f)
    {
        return;
    }

    // Multiplying rather than adding means one notch is a useful change whether
    // the current speed is 2 or 2000.
    this->set_fly_speed(this->fly_speed_per_second * powf(this->fly_speed_step_multiplier, steps));
}

void CreatorMovement::update(float delta_seconds)
{
    this->pick_dominant_body();

    // The horizon rolls over and the gaze swings round independently. Neither
    // disturbs the other, because the gaze is held in world directions.
    this->advance_up_direction(delta_seconds);
    this->advance_aim_at_target(delta_seconds);

    this->rebuild_direction_vectors();
    this->update_look_from_mouse();

    if (this->flying_enabled)
    {
        this->update_flying(delta_seconds);
    }
    else
    {
        this->update_walking(delta_seconds);
    }

    this->pick_dominant_body();
    this->rebuild_direction_vectors();
}

void CreatorMovement::apply_to(Camera3D & camera) const
{
    camera.position = this->position;
    camera.target = Vector3Add(this->position, this->look_direction);
    camera.up = this->up_direction;
}

void CreatorMovement::toggle_mouse_look()
{
    this->set_mouse_look(!this->mouse_look_enabled);
}

void CreatorMovement::toggle_flying()
{
    this->set_flying(!this->flying_enabled);
}

void CreatorMovement::update_look_from_mouse()
{
    if (!this->mouse_look_enabled)
    {
        return;
    }

    // How many pixels the mouse moved since the previous frame.
    Vector2 mouse_movement = GetMouseDelta();

    // Touching the mouse hands the view back to the creator, so an automatic
    // aim never fights them for it.
    if (fabsf(mouse_movement.x) > mouse_takeover_pixels || fabsf(mouse_movement.y) > mouse_takeover_pixels)
    {
        this->aim_target_body = nullptr;
    }

    // Turning left and right spins the gaze about the local up, which works the
    // same way wherever on a body the creator happens to be. Moving the mouse
    // right should turn the view right, hence the minus.
    float horizontal_turn_radians = -mouse_movement.x * this->mouse_sensitivity;
    float vertical_turn_radians = -mouse_movement.y * this->mouse_sensitivity;

    this->look_direction = Vector3RotateByAxisAngle(this->look_direction, this->up_direction, horizontal_turn_radians);
    this->look_direction = Vector3RotateByAxisAngle(this->look_direction, this->right_direction, vertical_turn_radians);

    this->clamp_look_direction();
    this->rebuild_direction_vectors();
}

void CreatorMovement::update_walking(float delta_seconds)
{
    // On foot the creator only travels along the tangent plane, so looking down
    // does not walk them into the ground. Space jumps rather than climbs.
    Vector3 requested_direction = this->read_movement_request(false, false);

    if (Vector3LengthSqr(requested_direction) > 0.0f)
    {
        float current_speed = this->read_current_speed(this->walk_speed_per_second);

        // Normalising first means holding two keys at once does not travel
        // faster than holding one.
        Vector3 travel_this_frame = Vector3Scale(Vector3Normalize(requested_direction), current_speed * delta_seconds);

        this->position = Vector3Add(this->position, travel_this_frame);

        // Travelling along the tangent plane leaves the creator very slightly
        // further from the centre than the sphere is. Only the basis is rebuilt
        // here: re-picking the body mid-frame is what used to let two bodies
        // trade the creator back and forth.
        this->rebuild_direction_vectors();
    }

    this->vertical_speed = this->vertical_speed - this->gravity_per_second_squared * delta_seconds;
    this->position = Vector3Add(this->position, Vector3Scale(this->up_direction, this->vertical_speed * delta_seconds));

    // The surface stops the fall. This is the tangent plane doing its job: the
    // creator is pinned to a sphere, but everything above reads as flat ground.
    if (this->resolve_body_collisions())
    {
        this->vertical_speed = 0.0f;

        if (IsKeyPressed(KEY_SPACE))
        {
            this->vertical_speed = this->jump_speed;
        }
    }
}

void CreatorMovement::update_flying(float delta_seconds)
{
    // God mode steers with the head, so W goes wherever the creator is looking,
    // and space and ctrl still climb and descend along the local up.
    Vector3 requested_direction = this->read_movement_request(true, true);

    if (Vector3LengthSqr(requested_direction) > 0.0f)
    {
        float current_speed = this->read_current_speed(this->fly_speed_per_second);

        Vector3 travel_this_frame = Vector3Scale(Vector3Normalize(requested_direction), current_speed * delta_seconds);

        this->position = Vector3Add(this->position, travel_this_frame);
    }

    // Bodies are solid in god mode too. Flying straight into a star should stop
    // at its surface rather than pass through it.
    this->resolve_body_collisions();
}

Vector3 CreatorMovement::read_movement_request(bool steer_with_look, bool include_vertical_keys)
{
    // Sum of every direction the held keys are asking for this frame.
    Vector3 requested_direction{ 0.0f, 0.0f, 0.0f };

    Vector3 travel_forward = this->forward_direction;

    if (steer_with_look)
    {
        travel_forward = this->look_direction;
    }

    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))
    {
        requested_direction = Vector3Add(requested_direction, travel_forward);
    }
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
    {
        requested_direction = Vector3Subtract(requested_direction, travel_forward);
    }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
    {
        requested_direction = Vector3Add(requested_direction, this->right_direction);
    }
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
    {
        requested_direction = Vector3Subtract(requested_direction, this->right_direction);
    }

    if (include_vertical_keys)
    {
        if (IsKeyDown(KEY_SPACE))
        {
            requested_direction = Vector3Add(requested_direction, this->up_direction);
        }
        if (IsKeyDown(KEY_LEFT_CONTROL))
        {
            requested_direction = Vector3Subtract(requested_direction, this->up_direction);
        }
    }

    return requested_direction;
}

float CreatorMovement::read_current_speed(float base_speed_per_second)
{
    if (IsKeyDown(KEY_LEFT_SHIFT))
    {
        return base_speed_per_second * this->boost_multiplier;
    }

    return base_speed_per_second;
}

bool CreatorMovement::resolve_body_collisions()
{
    bool touched_something = false;

    // Recomputed from scratch, so letting go of a surface clears it.
    this->grounded_body = nullptr;

    for (int body_index = 0; body_index < (int)this->bodies.size(); ++body_index)
    {
        AstralBody * body = this->bodies[body_index];

        // Asks the body where its ground actually is, so hills and valleys are
        // walked over rather than through. For a plain sphere this is just the
        // radius.
        float clearance_from_center = body->get_surface_distance_from_center(this->position) + this->eye_height;

        Vector3 offset_from_center = Vector3Subtract(this->position, body->get_position());
        float distance_from_center = Vector3Length(offset_from_center);

        if (distance_from_center >= clearance_from_center)
        {
            continue;
        }

        // Dead centre there is no direction to be pushed along, so the body's
        // own fallback picks one.
        Vector3 push_direction = body->get_up_direction_at(this->position);

        if (Vector3LengthSqr(offset_from_center) > smallest_usable_length_squared)
        {
            push_direction = Vector3Normalize(offset_from_center);
        }

        this->position = Vector3Add(body->get_position(), Vector3Scale(push_direction, clearance_from_center));

        // If somehow inside two at once, the smaller one is the thing actually
        // being stood on.
        if (this->grounded_body == nullptr || body->get_radius() < this->grounded_body->get_radius())
        {
            this->grounded_body = body;
        }

        touched_something = true;
    }

    return touched_something;
}

void CreatorMovement::pick_dominant_body()
{
    AstralBody * previous_dominant_body = this->dominant_body;

    // Whatever is underfoot wins outright. Nothing about distance should be
    // able to take the ground out from under the creator.
    if (this->grounded_body != nullptr)
    {
        this->dominant_body = this->grounded_body;

        // Standing on it already, so there is nothing left to swing round to.
        if (this->dominant_body != previous_dominant_body)
        {
            this->aim_target_body = nullptr;
        }

        return;
    }

    // Nearest surface, not nearest centre: a small rock close by should beat a
    // huge planet further away.
    AstralBody * nearest_body = nullptr;
    float nearest_height = 0.0f;

    for (int body_index = 0; body_index < (int)this->bodies.size(); ++body_index)
    {
        AstralBody * body = this->bodies[body_index];
        float height_above_body = body->get_height_above_surface(this->position);

        if (nearest_body == nullptr || height_above_body < nearest_height)
        {
            nearest_body = body;
            nearest_height = height_above_body;
        }
    }

    if (nearest_body == nullptr)
    {
        this->dominant_body = nullptr;
        return;
    }

    // Nothing to hand over from, so no swing either.
    if (this->dominant_body == nullptr)
    {
        this->dominant_body = nearest_body;
        return;
    }

    if (nearest_body == this->dominant_body)
    {
        return;
    }

    // The body that already has the creator keeps them unless the challenger is
    // clearly nearer. Without this margin, sitting anywhere near the midpoint
    // between two bodies flips the choice every frame and the view spins.
    float current_height = this->dominant_body->get_height_above_surface(this->position);
    float required_lead = this->dominant_switch_margin + this->dominant_switch_fraction * fabsf(current_height);

    if (nearest_height < current_height - required_lead)
    {
        this->dominant_body = nearest_body;

        // Handed over in mid air, so swing the gaze round to whatever is now in
        // charge. This is the whole point: the creator should end up facing what
        // they are heading for.
        this->aim_target_body = nearest_body;
    }
}

void CreatorMovement::advance_up_direction(float delta_seconds)
{
    if (this->dominant_body == nullptr)
    {
        return;
    }

    Vector3 target_up_direction = this->dominant_body->get_up_direction_at(this->position);

    // The one rotation that takes the current up onto the target one by the
    // shortest path.
    Vector3 turn_axis = Vector3CrossProduct(this->up_direction, target_up_direction);

    float facing_target = Clamp(Vector3DotProduct(this->up_direction, target_up_direction), -1.0f, 1.0f);
    float remaining_turn_radians = acosf(facing_target);

    // Already there, so there is nothing to turn and no axis to turn about.
    if (remaining_turn_radians < smallest_usable_turn_radians)
    {
        this->up_direction = target_up_direction;
        return;
    }

    // Dead opposite ups leave the cross product at zero, so any axis across the
    // current up will do.
    if (Vector3LengthSqr(turn_axis) <= smallest_usable_length_squared)
    {
        turn_axis = this->right_direction;
    }

    turn_axis = Vector3Normalize(turn_axis);

    // An exponential approach rather than a plain fraction of the gap, so the
    // roll takes the same time whatever the frame rate is.
    float approach_fraction = 1.0f - expf(-this->up_alignment_rate * delta_seconds);

    this->up_direction = Vector3Normalize(Vector3RotateByAxisAngle(this->up_direction, turn_axis, remaining_turn_radians * approach_fraction));
}

void CreatorMovement::advance_aim_at_target(float delta_seconds)
{
    if (this->aim_target_body == nullptr)
    {
        return;
    }

    // Turned off, so the view stays wherever the creator left it.
    if (this->handover_aim_rate <= 0.0f)
    {
        this->aim_target_body = nullptr;
        return;
    }

    Vector3 towards_target = Vector3Subtract(this->aim_target_body->get_position(), this->position);

    // Sitting exactly on the centre of the body leaves no direction to aim in.
    if (Vector3LengthSqr(towards_target) <= smallest_usable_length_squared)
    {
        this->aim_target_body = nullptr;
        return;
    }

    Vector3 target_look_direction = Vector3Normalize(towards_target);

    Vector3 turn_axis = Vector3CrossProduct(this->look_direction, target_look_direction);

    float facing_target = Clamp(Vector3DotProduct(this->look_direction, target_look_direction), -1.0f, 1.0f);
    float remaining_turn_radians = acosf(facing_target);

    // Close enough, so the view belongs to the creator again.
    if (remaining_turn_radians < this->handover_aim_finished_radians)
    {
        this->aim_target_body = nullptr;
        return;
    }

    // Looking exactly away from the body leaves no axis, so turning over the
    // local up is as good a way round as any.
    if (Vector3LengthSqr(turn_axis) <= smallest_usable_length_squared)
    {
        turn_axis = this->up_direction;
    }

    turn_axis = Vector3Normalize(turn_axis);

    float approach_fraction = 1.0f - expf(-this->handover_aim_rate * delta_seconds);

    this->look_direction = Vector3Normalize(Vector3RotateByAxisAngle(this->look_direction, turn_axis, remaining_turn_radians * approach_fraction));
}

void CreatorMovement::clamp_look_direction()
{
    // How far the gaze is tipped off the ground, as a sine.
    float look_along_up = Clamp(Vector3DotProduct(this->look_direction, this->up_direction), -1.0f, 1.0f);
    float look_pitch_radians = asinf(look_along_up);

    if (fabsf(look_pitch_radians) <= maximum_vertical_look_radians)
    {
        return;
    }

    // The part of the gaze that lies along the ground, which is what the
    // clamped gaze is rebuilt from.
    Vector3 flattened_look = Vector3Subtract(this->look_direction, Vector3Scale(this->up_direction, look_along_up));

    if (Vector3LengthSqr(flattened_look) <= smallest_usable_length_squared)
    {
        flattened_look = this->forward_direction;
    }

    flattened_look = Vector3Normalize(flattened_look);

    float clamped_pitch_radians = maximum_vertical_look_radians;

    if (look_pitch_radians < 0.0f)
    {
        clamped_pitch_radians = -maximum_vertical_look_radians;
    }

    Vector3 clamped_look = Vector3Add(Vector3Scale(flattened_look, cosf(clamped_pitch_radians)), Vector3Scale(this->up_direction, sinf(clamped_pitch_radians)));

    this->look_direction = Vector3Normalize(clamped_look);
}

void CreatorMovement::rebuild_direction_vectors()
{
    // up_direction and look_direction are both owned elsewhere. This only works
    // out the pair of ground directions that follow from them, which is why it
    // is safe to call several times a frame.
    float look_along_up = Vector3DotProduct(this->look_direction, this->up_direction);
    Vector3 flattened_look = Vector3Subtract(this->look_direction, Vector3Scale(this->up_direction, look_along_up));

    // Looking straight up or down leaves nothing lying along the ground, so the
    // previous forward is kept rather than invented.
    if (Vector3LengthSqr(flattened_look) > smallest_usable_length_squared)
    {
        this->forward_direction = Vector3Normalize(flattened_look);
    }

    // The same can happen to forward against a new up, in which case the old
    // right vector is what picks the direction.
    float forward_along_up = Vector3DotProduct(this->forward_direction, this->up_direction);
    Vector3 flattened_forward = Vector3Subtract(this->forward_direction, Vector3Scale(this->up_direction, forward_along_up));

    if (Vector3LengthSqr(flattened_forward) <= smallest_usable_length_squared)
    {
        flattened_forward = Vector3CrossProduct(this->up_direction, this->right_direction);
    }

    if (Vector3LengthSqr(flattened_forward) > smallest_usable_length_squared)
    {
        this->forward_direction = Vector3Normalize(flattened_forward);
    }

    this->right_direction = Vector3Normalize(Vector3CrossProduct(this->forward_direction, this->up_direction));
}

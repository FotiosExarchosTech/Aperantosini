#include "Lighting.hpp"

#include "AstralBody.hpp"
#include "Star.hpp"

namespace
{
    // Passes the usual raylib vertex attributes through, and works out where
    // each vertex ended up in the world so the fragment stage can measure the
    // distance and angle to the star.
    const char * surface_vertex_shader_source = R"GLSL(
#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;

uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;

out vec3 fragPosition;
out vec2 fragTexCoord;
out vec4 fragColor;
out vec3 fragNormal;

void main()
{
    fragPosition = vec3(matModel * vec4(vertexPosition, 1.0));
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    fragNormal = normalize(vec3(matNormal * vec4(vertexNormal, 1.0)));

    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";

    // Plain lambert shading from one star, plus an ambient floor. The falloff
    // deliberately matches Star::get_light_strength_at, so the number shown in
    // the debug overlay is the same one the pixels use.
    const char * surface_fragment_shader_source = R"GLSL(
#version 330

in vec3 fragPosition;
in vec2 fragTexCoord;
in vec4 fragColor;
in vec3 fragNormal;

uniform sampler2D texture0;
uniform vec4 colDiffuse;

uniform vec3 star_position;
uniform vec4 star_light_color;
uniform float star_intensity;
uniform float star_radius;
uniform float star_half_distance;
uniform vec4 ambient_color;
uniform float terminator_softness;

out vec4 finalColor;

void main()
{
    vec4 base_color = texture(texture0, fragTexCoord) * colDiffuse * fragColor;

    vec3 to_star = star_position - fragPosition;
    float distance_from_star = length(to_star);
    vec3 star_direction = to_star / max(distance_from_star, 0.0001);

    // How square-on this bit of surface faces the star.
    float facing = dot(normalize(fragNormal), star_direction);

    // Soften the day to night edge instead of cutting it off at zero.
    float daylight = smoothstep(-terminator_softness, terminator_softness, facing);

    float distance_past_surface = max(distance_from_star - star_radius, 0.0);
    float falloff = star_half_distance / (star_half_distance + distance_past_surface);
    float strength = star_intensity * falloff;

    vec3 lit_color = base_color.rgb * (ambient_color.rgb + star_light_color.rgb * daylight * strength);

    finalColor = vec4(lit_color, base_color.a);
}
)GLSL";
}

Lighting::Lighting()
{
    this->surface_shader = LoadShaderFromMemory(surface_vertex_shader_source, surface_fragment_shader_source);

    // A shader that failed to compile still comes back with an id, so the id is
    // what says whether it is usable.
    this->shader_ready = this->surface_shader.id > 0;

    if (this->shader_ready)
    {
        this->look_up_uniform_slots();
    }
    else
    {
        TraceLog(LOG_WARNING, "LIGHTING: surface shader failed to compile, bodies will draw unlit");
    }
}

Lighting::~Lighting()
{
    if (this->shader_ready)
    {
        UnloadShader(this->surface_shader);
    }
}

void Lighting::set_ambient_color(Vector4 new_ambient_color)
{
    this->ambient_color = new_ambient_color;
}

void Lighting::set_terminator_softness(float new_terminator_softness)
{
    this->terminator_softness = new_terminator_softness;
}

Shader Lighting::get_shader() const
{
    return this->surface_shader;
}

bool Lighting::get_shader_ready() const
{
    return this->shader_ready;
}

Vector4 Lighting::get_ambient_color() const
{
    return this->ambient_color;
}

float Lighting::get_terminator_softness() const
{
    return this->terminator_softness;
}

void Lighting::apply_star(const Star & star)
{
    if (!this->shader_ready)
    {
        return;
    }

    Vector3 star_position = star.get_position();
    Color light_color = star.get_light_color();

    // The shader wants colours as 0 to 1 floats, not bytes.
    Vector4 light_color_as_floats{ light_color.r / 255.0f, light_color.g / 255.0f, light_color.b / 255.0f, 1.0f };

    float star_intensity = star.get_light_intensity();
    float star_radius = star.get_radius();
    float star_half_distance = star.get_light_half_distance();

    SetShaderValue(this->surface_shader, this->star_position_slot, &star_position, SHADER_UNIFORM_VEC3);
    SetShaderValue(this->surface_shader, this->star_light_color_slot, &light_color_as_floats, SHADER_UNIFORM_VEC4);
    SetShaderValue(this->surface_shader, this->star_intensity_slot, &star_intensity, SHADER_UNIFORM_FLOAT);
    SetShaderValue(this->surface_shader, this->star_radius_slot, &star_radius, SHADER_UNIFORM_FLOAT);
    SetShaderValue(this->surface_shader, this->star_half_distance_slot, &star_half_distance, SHADER_UNIFORM_FLOAT);
    SetShaderValue(this->surface_shader, this->ambient_color_slot, &this->ambient_color, SHADER_UNIFORM_VEC4);
    SetShaderValue(this->surface_shader, this->terminator_softness_slot, &this->terminator_softness, SHADER_UNIFORM_FLOAT);
}

void Lighting::attach_to(AstralBody & body)
{
    if (!this->shader_ready)
    {
        return;
    }

    body.set_shader(this->surface_shader);
}

void Lighting::look_up_uniform_slots()
{
    this->star_position_slot = GetShaderLocation(this->surface_shader, "star_position");
    this->star_light_color_slot = GetShaderLocation(this->surface_shader, "star_light_color");
    this->star_intensity_slot = GetShaderLocation(this->surface_shader, "star_intensity");
    this->star_radius_slot = GetShaderLocation(this->surface_shader, "star_radius");
    this->star_half_distance_slot = GetShaderLocation(this->surface_shader, "star_half_distance");
    this->ambient_color_slot = GetShaderLocation(this->surface_shader, "ambient_color");
    this->terminator_softness_slot = GetShaderLocation(this->surface_shader, "terminator_softness");
}

/* Copyright (c) 2025 Otto Link. Distributed under the terms of the GNU General Public
   License. The full license is in the file LICENSE, distributed with this software. */
#version 330 core

// Horizon-based ambient occlusion of the heightmap, baked once per heightmap
// (or radius) change instead of evaluated per pixel and per frame: it only
// depends on the heightmap uv, not on the view. The lit pass applies the
// strength when sampling.

in vec2 frag_uv;

out vec4 frag_color;

uniform sampler2D texture_hmap;
uniform float     ambiant_occlusion_radius;

float gain(float x, float factor)
{
  return x < 0.5 ? 0.5f * pow(2.f * x, factor)
                 : 1.f - 0.5f * pow(2.f * (1.f - x), factor);
}

float compute_hbao(vec2 uv, sampler2D hmap, int dir_count, int step_count, float radius)
{
  float h0 = texture(hmap, uv).r;
  float occlusion = 0.0;

  for (int d = 0; d < dir_count; d++)
  {
    float dir_angle = 6.28318530718 * float(d) / float(dir_count);
    vec2  dir = vec2(cos(dir_angle), sin(dir_angle));

    float horizon = -3.14159265 * 0.5; // −π/2
    float scale = 2.f;

    for (int s = 1; s <= step_count; s++)
    {
      // logarithmic search along the ray
      float lf = float(s) / float(step_count);
      float t = (exp2(lf) - 1.0) / (2.0 - 1.0); // log stepping in [0..1]

      vec2 suv = clamp(uv + dir * t * radius, 0.0, 1.0);

      float hs = texture(hmap, suv).r;

      // work in a unit cube
      float slope = scale * (hs - h0) / (t * radius); // rise/run
      float angle = atan(slope);                      // angle in radians

      horizon = max(horizon, angle);
    }

    // positive angles mean occlusion
    occlusion += max(0.0, horizon);
  }

  // normalize AO to 0..1
  // horizon is in [0 .. π/2], so divide by π/2
  float ao = 1.0 - (occlusion / float(dir_count)) / (1.57079632679);
  ao = clamp(ao, 0.0, 1.0);

  return gain(ao, 3.f);
}

void main()
{
  float ao = compute_hbao(frag_uv, texture_hmap, 16, 8, ambiant_occlusion_radius);
  frag_color = vec4(ao, 0.0, 0.0, 1.0);
}

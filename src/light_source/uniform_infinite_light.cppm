export module light_source:uniform_infinite_light;

import :light_sample;

import core;
import std;

import primitive;
import sampling;

// UniformInfiniteLight represents environmental lighting at infinity: a light source that surrounds the entire scene
// and emits the same radiance Le in every direction. Unlike a point light or a DiffuseAreaLight, it has no position,
// no shape, and no surface; it is a directional radiance field.
export struct UniformInfiniteLight
{
  UniformInfiniteLight(Color3f Le = Color3f{0.f}, f32 r = 100.f) :
    Le{Le},
    r{r},
    power{4*PI*PI*r*r*Le} // 4 * pi^2 * r^2 * Lemit
  {}

  Color3f Le;       // constant emitted radiance
  Color3f power;    // total emitted flux
  f32 r;            // the radius of a bounding sphere enclosing the entire scene
};

export Color3f L(const UniformInfiniteLight& light, Point3f pe, Vector3f ne, Vector3f w)
{
  auto sky_color = [](Vector3f d) -> Color3f {
    f32 t = 0.5f * (d.y + 1.f);
    return lerp(Color3f{1.f, 1.f, 1.f}, Color3f{0.5f, 0.7f, 1.f}, t);
  };

  return sky_color(w);
  //return light.Le;
}

export LightSample sample_Li(const UniformInfiniteLight& light, Point3f ps, RandomGenerator& rng, bool /*allow_incomplete_PDF*/)
{
  // Returns a direction sampled uniformly over the full sphere
  // and the radiance emitted along it, for the shading point `ps`.
  // There is no surface point `pe` to choose and no area-to-solid-angle Jacobian to apply:
  // the pdf is already a solid-angle pdf, p(w) = 1/(4 pi)

  Vector3f wi   = sample_uniform_sphere(rng);         // full S^2, uniform
  f32      pdf  = 1.0f / (4.0f * PI);                 // solid-angle pdf
  f32      dist = 2.0f * light.r;                     // certainly outside the scene
  Color3f  Li   = L(light, Point3f{}, Vector3f{}, Vector3f{});  // = light.Le
  LightSample sample{
    .wi   = wi,
    .L    = Li,
    .pdf  = pdf,
    .dist = dist,
    .is_delta = false
  };
  return sample;
}

export f32 pdf_Li(const UniformInfiniteLight&  light, Point3f ps, Vector3f wi, bool /*allow_incomplete_PDF*/)
{
  // The PDF of sampling a direction wi from the environment light is uniform over the sphere.
  // The allow_incomplete_PDF flag is ignored here, because the uniform infinite light is already uniform over the entire sphere.
  return 1.0f / (4.0f * PI);
}

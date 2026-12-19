export module light_source:point_light;

import :light_sample;

import core;
import std;

export struct PointLight
{
  PointLight(Point3f position = Point3f{0.f}, f32 intensity = 1.f) :
    position{position},
    intensity{intensity} {}

  Point3f position; // world position
  f32 intensity;    // in units of radiance
};

export Color3f L(const PointLight&, Point3f, Vector3f, Vector3f)
{
  // A point light has no surface.
  // There is no `pe` at which to evaluate it, and no `Le` with finite units at any such point.
  return Color3f{0.f};
}

export LightSample sample_Li(const PointLight& light, Point3f p, RandomGenerator& rng)
{
  Vector3f d = light.position - p;
  f32 dist = length(d);
  if (dist < 1e-6f)
    return LightSample{}; // pdf = 0, will be skipped

  LightSample sample{
    .wi   = d / dist, // = normalize(d)
    .L    = Color3f{light.intensity / (dist*dist)}, // l.intensity / (dist*dist);
    .pdf  = 1.f,
    .dist = dist,
    .is_delta = true
  };
  return sample;
}

export f32 pdf_Li([[maybe_unused]] const PointLight& light, [[maybe_unused]] Point3f ps, [[maybe_unused]] Vector3f wi)
{
  // A point light is a Dirac delta in position: sample_Li produces exactly
  // one direction per shading point (the direction toward the light), with
  // probability 1. Any other direction has probability 0.
  //
  // No finite direction has positive density, and pdf_Li returns 0 for every `wi`.
  return 0.f;
}

export module light:point_light;
import :interface;
import :sample;

import core;
import std;

export class PointLight : ILight
{
public:
  PointLight(Point3f position = Point3f{0.f},
            f32 intensity = 1.f) :
    ILight{},
    position{position},
    intensity{intensity} {}

  Color3f L(Point3f pe, Vector3f ne, Vector3f w) const override
  {
    // A point light has no surface.
    // There is no `pe` at which to evaluate it, and no `Le` with finite units at any such point.
    return Color3f{0.f};
  }

  LightSample sample_Li(Point3f ps, RandomGenerator &rng, bool /*allow_incomplete_PDF*/) const override
  {
    Vector3f d = position - ps;
    f32 dist = length(d);
    if (dist < 1e-4f)
      return LightSample{}; // pdf = 0, will be skipped

    LightSample sample{
      .wi   = d / dist, // = normalize(d)
      .L    = Color3f{intensity / (dist*dist)}, // l.intensity / (dist*dist);
      .pdf  = 1.f,
      .dist = dist,
      .is_delta = true
    };
    return sample;
  }

  f32 pdf_Li(Point3f ps, Vector3f wi, bool /*allow_incomplete_PDF*/) const override
  {
    // A point light is a Dirac delta in position: sample_Li produces exactly
    // one direction per shading point (the direction toward the light), with
    // probability 1. Any other direction has probability 0.
    //
    // No finite direction has positive density, and pdf_Li returns 0 for every `wi`.
    return 0.f;
  }

  Point3f position;   // world position
  f32     intensity;  // in units of radiance
};

export module light_source:diffuse_area_light;

import :light_sample;

import core;
import camera;
import std;

import primitive;
import sampling;

// Compared with the point light, an AreaLight is defined by two things:
// 1. shape: the geometric surface that emits light, such as a disk, rectangle or sphere
// 2. emitted radiance distribution: which describes how much light the source emits from each point and in each direction
// For DiffuseAreaLight, the directional distribution is uniform: each point emits equally in all directions on its emitting side.
// This is why it is called diffuse: it behaves like a Lambertian emitter.
export struct DiffuseAreaLight
{
  DiffuseAreaLight(Primitive shape)
  {
    this->power = std::visit([&](const auto& s){ return s.surface.power(); }, shape);
    this->shape = shape;
  }

  Primitive shape{}; // shape: the geometric surface that emits light (disk, sphere, quad, ecc.)
  Color3f power{};   // power (per-channel) Phi = pi * area * Le * scale (times 2 if two_sided)
};

export Color3f L(const DiffuseAreaLight& light, Point3f pe, Vector3f ne, Vector3f w)
{
  auto value = std::visit([&](const auto& s) {
    if (!s.surface.two_sided && dot(ne, w) <= 0.f)
      return Color3f{0.f};
    return s.surface.Le;
  }, light.shape);

  return value;
}

export LightSample sample_Li(const DiffuseAreaLight& light, Point3f ps, RandomGenerator& rng)
{
  // TODO: implement spherical-cap sampling for Sphere emitters
  //       (and visible-region sampling for Disk emitters).
  //       The cap sampler should return a solid-angle pdf and skip the
  //       area -> solid-angle Jacobian below. For now, use full-surface
  //       sampling, which is unbiased but higher variance.

  PrimitiveSample sample = std::visit([&](const auto& shape){ // pe, ne, pdf_area
    return sample_surface_area(shape, rng);
  }, light.shape);

  Point3f pe = sample.p; // the emission point
  Vector3f ne = sample.n;

  Vector3f to_light = pe - ps; // direction from the shaded point to the emitted point
  f32 dist = length(to_light); //  distance from light
  if (dist < 1e-6f)
    return LightSample{}; // degenerate

  f32 d2 = dist*dist;

  Vector3f wi = to_light / dist; // normalize
  f32 cos_e = dot(ne, -wi); // angle at the light
  f32 abs_cos = std::abs(cos_e);
  if (abs_cos < 1e-8f)
    return LightSample{};  // grazing

  Color3f Le = L(light, pe, ne, -wi); // the radiance emitted by the light source
  if(Le == Color3f{0.f})
    return LightSample{};

  f32 pdf = sample.pdf_area * d2 / abs_cos; // area -> solid angle

  LightSample ls{
    .wi   = wi,
    .L    = Le,
    .pdf  = pdf,
    .dist = dist,
    .is_delta = false
  };
  return ls;
}

export f32 pdf_Li(const DiffuseAreaLight& light, Point3f ps, Vector3f wi)
{
  // Evaluation twin of sample_Li: draws nothing, casts a single ray against
  // the light's shape to recover the sampled point, and reports the same
  // density sample_Li would have assigned. 
  //
  // The density is uniform over the shape's area (1/area),

  Ray ray{ps, wi, MAX_FLOAT_32};
  auto hit = std::visit([&](const auto& s) { return intersect_primitive(s, ray, 1e-4f, MAX_FLOAT_32); }, light.shape);
  if (!hit)
    return 0.f;

  f32 dist = hit->t;
  if (dist < 1e-6f)
    return 0.f;

  f32 d2 = dist * dist;
  f32 area = std::visit([](const auto& s) { return s.surface.area; }, light.shape);
  if (area <= 0.f)
    return 0.f;

  f32 cos_e = dot(hit->n, -wi);
  f32 abs_cos = std::abs(cos_e);
  if (abs_cos < 1e-8f)
    return 0.f;

  bool two_sided = std::visit([](const auto& s) { return s.surface.two_sided; }, light.shape);
  if (!two_sided && cos_e <= 0.f)
    return 0.f;

  Color3f Le = std::visit([](const auto& s) { return s.surface.Le; }, light.shape);
  if (Le == Color3f{0.f})
    return 0.f;

  f32 pdf = (1.f / area) * d2 / abs_cos; // area -> solid angle
  return pdf;
}

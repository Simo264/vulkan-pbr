export module light:diffuse_area_light;
import :interface;
import :sample;

import core;
import std;

import primitive;
import sampling;

// Compared with the point light, an AreaLight is defined by two things:
// 1. shape: the geometric surface that emits light, such as a disk, rectangle or sphere
// 2. emitted radiance distribution: which describes how much light the source emits from each point and in each direction
// For DiffuseAreaLight, the directional distribution is uniform: each point emits equally in all directions on its emitting side.
// This is why it is called diffuse: it behaves like a Lambertian emitter.
export class DiffuseAreaLight : public ILight
{
public:
  DiffuseAreaLight(Primitive shape = Quad{}) : shape{shape} {}

  Color3f L(Point3f pe, Vector3f ne, Vector3f w) const override
  {
    Color3f value = std::visit([&](const auto &primitive) {
      bool two_sided = primitive.surface.two_sided;
      if (!two_sided && dot(ne, w) <= 0.f)
        return Color3f{};

      return primitive.surface.Le;
    }, shape);

    return value;
  }

  LightSample sample_Li(Point3f ps, RandomGenerator &rng, bool /*allow_incomplete_PDF*/) const override
  {
    // TODO: implement spherical-cap sampling for Sphere emitters
    //       (and visible-region sampling for Disk emitters).
    //       The cap sampler should return a solid-angle pdf and skip the
    //       area -> solid-angle Jacobian below. For now, use full-surface
    //       sampling, which is unbiased but higher variance.

    PrimitiveSample sample = std::visit([&](const auto &shape){ // pe, ne, pdf_area
      return shape.sample_surface_area(rng);
    }, shape);

    Point3f pe = sample.p; // the emission point
    Vector3f ne = sample.n;

    Vector3f to_light = pe - ps; // direction from the shaded point to the emitted point
    f32 dist = length(to_light); //  distance from light
    if (dist < 1e-4f)
      return LightSample{}; // degenerate

    f32 d2 = dist*dist;

    Vector3f wi = to_light / dist; // normalize
    f32 cos_e = dot(ne, -wi); // angle at the light
    f32 abs_cos = std::abs(cos_e);
    if (abs_cos < 1e-4f)
      return LightSample{};  // grazing

    Color3f Le = L(pe, ne, -wi); // the radiance emitted by the light source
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

  f32 pdf_Li(Point3f ps, Vector3f wi, bool /*allow_incomplete_PDF*/) const override
  {
    // Evaluation twin of sample_Li: draws nothing, casts a single ray against
    // the light's shape to recover the sampled point, and reports the same
    // density sample_Li would have assigned.
    //
    // The density is uniform over the shape's area (1/area),

    Ray ray{ps, wi, MAX_FLOAT_32};
    auto hit = std::visit([&](const auto &s) { return s.intersect(ray, 1e-4f, MAX_FLOAT_32); }, shape);
    if (!hit)
      return 0.f;

    f32 dist = hit->t;
    if (dist < 1e-4f)
      return 0.f;

    f32 d2 = dist * dist;
    f32 area = std::visit([](const auto &s) { return s.surface.area; }, shape);
    if (area <= 0.f)
      return 0.f;

    f32 cos_e = dot(hit->n, -wi);
    f32 abs_cos = std::abs(cos_e);
    if (abs_cos < 1e-4f)
      return 0.f;

    bool two_sided = std::visit([](const auto &s) { return s.surface.two_sided; }, shape);
    if (!two_sided && cos_e <= 0.f)
      return 0.f;

    Color3f Le = std::visit([](const auto &s) { return s.surface.Le; }, shape);
    if (Le == Color3f{0.f})
      return 0.f;

    f32 pdf = (1.f / area) * d2 / abs_cos; // area -> solid angle
    return pdf;
  }

  f32 get_area() const { return std::visit([](const auto &primitive) { return primitive.surface.area; }, shape); }

  Primitive shape; // the geometric surface that emits light (disk, sphere, quad, ecc.)
};

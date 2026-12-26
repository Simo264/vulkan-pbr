export module primitive:disk;
import :interface;
import :data;

import core;
import sampling;
import std;

export class Disk : public IPrimitive
{
public:
  Disk(Point3f   center        = Point3f{0.f},
       Surface   surface       = Surface{},
       Transform tex_transform = Transform{},
       Vector3f  n             = Vector3f{0.f, 1.f, 0.f},
       f32       r             = 1.f) :
    IPrimitive{center, surface, tex_transform},
    normal{n},
    r{r}
  {
    this->surface.area = PI * r * r;
    if(this->surface.two_sided)
      this->surface.area *= 2;
  }

  std::optional<HitRecord> intersect(const Ray &ray, f32 t_min, f32 t_max) const override
  {
    // denom < 0  -> ray hits the front face
    f32 denom = dot(normal, ray.d);
    if (std::abs(denom) < 1e-4f)
      return std::nullopt; // parallel to the plane

    f32 t = dot(center - ray.o, normal) / denom;
    if (t < t_min || t > t_max)
      return std::nullopt;

    Point3f p = ray(t);
    Vector3f d = p - center;
    if (dot(d, d) > r * r)
      return std::nullopt;

    Color3f Le = surface.Le;
    if(denom > 0.f && !surface.two_sided) // ray hits the back face
      Le = Color3f{}; // no emission from the back face

    Vector3f n = (denom < 0.f) ? normal : -normal;
    HitRecord hit{
      .t = t,
      .p = p,
      .n = n,
      .tex_coord = Point2f{}, // Point2f{ s, t_coord },
      .mat = surface.mat,
      .Le = Le
    };
    return hit;
  }

  PrimitiveSample sample_surface_area(RandomGenerator &rng) const override
  {
    Point2f sample = sample_uniform_disk_concentric(r, rng);

    TangentFrame frame{normal}; // tangent, bitangent, normal
    // map from local 2D to world 3D
    Point3f p_e  = center + frame.to_world({sample.x, sample.y, 0.f});
    f32 pdf_area = 1.f / surface.area;

    PrimitiveSample ps{
      .p = p_e,
      .n = normal,
      .pdf_area = pdf_area
    };
    return ps;
  }

  Vector3f normal;
  f32      r;
};

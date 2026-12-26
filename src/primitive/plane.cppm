export module primitive:plane;
import :interface;
import :data;
import core;
import std;

// A plane is characterized by a center point `p`, indicating its distance from the world's origin,
// and a normal `n`, which defines the plane's orientation.
export class Plane : public IPrimitive
{
public:
  Plane(Point3f   center        = Point3f{0.f},
        Surface   surface       = Surface{},
        Transform tex_transform = Transform{},
        Vector3f n              = Vector3f{0.f, 1.f, 0.f}) :
    IPrimitive{center, surface, tex_transform},
    normal{n}
  {
    this->surface.area = MAX_FLOAT_32;
  }

  std::optional<HitRecord> intersect(const Ray &ray, f32 t_min, f32 t_max) const override
  {
    f32 denom = dot(ray.d, normal);
    if (std::abs(denom) < 1e-4f)
      return std::nullopt;  // ray parallel to the plane

    f32 t = dot(center - ray.o, normal) / denom;
    if (t < t_min || t > t_max)
      return std::nullopt;

    Point3f p = ray(t);
    Vector3f n = (denom < 0.f) ? normal : -normal;

    Color3f Le = surface.Le;
    if (denom > 0.f && !surface.two_sided)
        Le = Color3f{0.f};

    HitRecord hit{
      .t = t,
      .p = p,
      .n = n,
      .tex_coord = Point2f{},
      .mat = surface.mat,
      .Le = Le
    };
    return hit;
  }

  PrimitiveSample sample_surface_area(RandomGenerator &rng) const override
  {
    return PrimitiveSample{}; // I cannot sample an infinite plane
  }

  Vector3f normal;
};

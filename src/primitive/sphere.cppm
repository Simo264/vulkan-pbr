export module primitive:sphere;
import :interface;
import :data;

import core;
import sampling;
import std;

export class Sphere : public IPrimitive
{
public:
  Sphere(Point3f   center        = Point3f{},
         Surface   surface       = Surface{},
         Transform tex_transform = Transform{},
         f32 r                   = 1.f) :
    IPrimitive{center, surface, tex_transform},
    r{r}
  {
    this->surface.area = 4*PI*r*r;
  }

  std::optional<HitRecord> intersect(const Ray &ray, f32 t_min, f32 t_max) const override
  {
    Vector3f oc = ray.o - center;
    f32 b = dot(oc, ray.d);
    f32 c = dot(oc, oc) - r * r;
    f32 disc = b * b - c;

    if (disc < 0.f)
      return std::nullopt;

    f32 sqrt_d = std::sqrt(disc);

    // Find the nearest root that lies in the acceptable range.
    f32 t = -b - sqrt_d;
    if (t < t_min || t > t_max)
    {
      t = -b + sqrt_d;
      if (t < t_min || t > t_max)
        return std::nullopt;
    }

    // the hit point on the surface
    Point3f p = ray(t);
    // the surface normal vector
    Vector3f n = (p - center) / r;
    // spherical coordinates (theta, phi)
    Vector3f d = normalize(p - center);
    Vector3f dt = tex_transform(d);
    f32 theta = std::acos(std::clamp(dt.z, -1.f, 1.f));
    f32 phi =  std::atan2(dt.y, dt.x);
    // convert them in texture coordinate (s,t) in [0,1]
    f32 tex_s = (phi + PI) / (2 * PI);
    f32 tex_t = theta / PI;

    Color3f Le = surface.Le;
    HitRecord hit{
      .t = t,
      .p = p,
      .n = n,
      .tex_coord = Point2f{ tex_s, tex_t },
      .mat = surface.mat,
      .Le = Le
    };
    return hit;
  }

  PrimitiveSample sample_surface_area(RandomGenerator &rng) const override
  {
    Vector3f n = sample_uniform_sphere(rng);
    Point3f p = center + r * n;
    f32 pdf_area = 1.f / surface.area;

    PrimitiveSample sample{
      .p = p,
      .n = n,
      .pdf_area = pdf_area
    };
    return sample;
  }

  f32 r;
};

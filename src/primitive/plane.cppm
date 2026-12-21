export module primitive:plane;

import :data;
import core;
import std;

// A plane is characterized by a center point `p`, indicating its distance from the world's origin,
// and a normal `n`, which defines the plane's orientation.
export struct Plane
{
  Plane(Point3f p = Point3f{0.f}, Vector3f n = Vector3f{0.f, 1.f, 0.f}, Surface surface = Surface{}) :
    p{p},
    n{n},
    surface{surface}
  {
    this->surface.area = MAX_FLOAT_32;
  }

  Point3f  p;       // world center position
  Vector3f n;       // surface normal
  Surface  surface; // material, area, Le

  //Transform tex_transform;  // useful for texture mapping
};

export std::optional<HitRecord> intersect_primitive(const Plane&  plane,  Ray ray, f32 t_min, f32 t_max)
{
  f32 denom = dot(ray.d, plane.n);
  if (std::abs(denom) < 1e-4f)
    return std::nullopt;  // ray parallel to the plane

  f32 t = dot(plane.p - ray.o, plane.n) / denom;
  if (t < t_min || t > t_max)
    return std::nullopt;

  Point3f p = ray(t);
  Vector3f n = (denom < 0.f) ? plane.n : -plane.n;

  Color3f Le = plane.surface.Le;
  if (denom > 0.f && !plane.surface.two_sided)
      Le = Color3f{0.f};

  //std::println("TODO: texture mapping for the Plane.");
  HitRecord hit{
    .t = t,
    .p = p,
    .n = n,
    .tex_coord = Point2f{0.f, 0.f},
    .mat = plane.surface.mat,
    .Le = Le
  };
  return hit;
}

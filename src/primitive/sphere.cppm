export module primitive:sphere;

import :data;

import core;
import sampling;
import std;

export struct Sphere
{
  Sphere(Point3f center = Point3f{0.f},
         f32 r = 1.f,
         Surface surface = Surface{},
         Transform tex_transform = Transform{}) :
    center{center},
    r{r},
    surface{surface},
    tex_transform{tex_transform}
  {
    this->surface.area = 4*PI*r*r;
  }

  Point3f   center;         // the world position
  f32       r;              // radius
  Surface   surface;        // material, area, Le
  Transform tex_transform;  // useful for texture mapping
};

export std::optional<HitRecord> intersect_primitive(const Sphere& sphere, Ray ray, f32 t_min, f32 t_max)
{
  Vector3f oc = ray.o - sphere.center;
  f32 b = dot(oc, ray.d);
  f32 c = dot(oc, oc) - sphere.r * sphere.r;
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
  Vector3f n = (p - sphere.center) / sphere.r;

  // spherical coordinates (theta, phi)
  Vector3f d = normalize(p - sphere.center);
  Vector3f dt = sphere.tex_transform(d);
  f32 theta = std::acos(std::clamp(dt.z, -1.f, 1.f));
  f32 phi =  std::atan2(dt.y, dt.x);
  // convert them in texture coordinate (s,t) in [0,1]
  f32 tex_s = (phi + PI) / (2 * PI);
  f32 tex_t = theta / PI;

  Color3f Le = sphere.surface.Le;
  HitRecord hit{
    .t = t,
    .p = p,
    .n = n,
    .tex_coord = Point2f{ tex_s, tex_t },
    .mat = sphere.surface.mat,
    .Le = Le
  };
  return hit;
}

export PrimitiveSample sample_surface_area(const Sphere& sphere, RandomGenerator& rng)
{
  Vector3f n = sample_uniform_sphere(rng);
  Point3f p = sphere.center + sphere.r * n;
  f32 pdf_area = 1.f / sphere.surface.area;

  PrimitiveSample sample{
    .p = p,
    .n = n,
    .pdf_area = pdf_area
  };
  return sample;
}

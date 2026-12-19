export module primitive:disk;

import :data;

import core;
import sampling;
import std;

export struct Disk
{
  Disk(Point3f center = Point3f{0.f},
       Vector3f n = Vector3f{0.f, 1.f, 0.f},
       f32 r = 1.f,
       Surface surface = Surface{},
       Transform tex_transform = Transform{}) :
    center{center},
    n{n},
    r{r},
    surface{surface},
    tex_transform{tex_transform} { std::println("TODO: texture mapping for the Disk."); }

  Point3f  center;          // the world position
  Vector3f n;               // the surface normal
  f32      r;               // disk radius
  Surface  surface;         // material, area, Le
  Transform tex_transform;  // useful for texture mapping
};

export std::optional<HitRecord> intersect_primitive(const Disk& disk, Ray ray, f32 t_min, f32 t_max)
{
  // denom < 0  -> ray hits the front face
  f32 denom = dot(disk.n, ray.d);
  if (std::abs(denom) < 1e-4f)
    return std::nullopt; // parallel to the plane

  f32 t = dot(disk.center - ray.o, disk.n) / denom;
  if (t < t_min || t > t_max)
    return std::nullopt;

  Point3f p = ray(t);
  Vector3f d = p - disk.center;
  if (dot(d, d) > disk.r * disk.r)
    return std::nullopt;

  Color3f Le = disk.surface.Le;
  if(denom > 0.f && !disk.surface.two_sided) // ray hits the back face
    Le = Color3f{0.f}; // no emission from the back face

  Vector3f n = (denom < 0.f) ? disk.n : -disk.n;
  HitRecord hit{
    .t=t,
    .p=p,
    .n=n,
    .tex_coord=Point2f{0.f, 0.f},
    .mat=disk.surface.mat,
    .Le=Le
  };
  return hit;
}

export PrimitiveSample sample_surface_area(const Disk& disk, RandomGenerator& rng)
{
  Point2f sample = sample_uniform_disk_concentric(disk.r, rng);

  TangentFrame frame{disk.n}; // tangent, bitangent, normal
  // map from local 2D to world 3D
  Point3f p_e  = disk.center + frame.to_world({sample.x, sample.y, 0.f});
  Vector3f n_e = disk.n;
  f32 pdf_area = 1.f / disk.surface.area;

  PrimitiveSample ps{
    .p = p_e,
    .n = n_e,
    .pdf_area = pdf_area
  };
  return ps;
}

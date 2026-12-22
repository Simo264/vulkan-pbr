export module primitive:quad;

import :data;
import core;
import std;

export struct Quad
{
  Quad(Point3f p = Point3f{0.f},
       Vector3f n = Vector3f{0.f, 1.f, 0.f},
       f32 width = 1.f,
       f32 height = 1.f,
       Surface surface = Surface{},
       Transform tex_transform = Transform{}) :
    p{p},
    n{n},
    width{width},
    height{height},
    surface{surface},
    tex_transform{tex_transform}
  {
    this->surface.area = width*height;
  }

  Point3f  p;       // world center position
  Vector3f n;       // surface normal
  f32 width, height;
  Surface surface; // material, area, Le

  Transform tex_transform;  // useful for texture mapping
};

export std::optional<HitRecord> intersect_primitive(const Quad& quad, Ray ray, f32 t_min, f32 t_max)
{
  f32 denom = dot(ray.d, quad.n);
  if (std::abs(denom) < 1e-4f)
    return std::nullopt;

  f32 t = dot(quad.p - ray.o, quad.n) / denom;
  if (t < t_min || t > t_max)
    return std::nullopt;

  Vector3f n = (denom < 0.f) ? quad.n : -quad.n;
  Color3f Le = quad.surface.Le;
  if (denom > 0.f && !quad.surface.two_sided)
      Le = Color3f{0.f};

  // the vector from the center of the quad to the hit point
  Point3f hit_p = ray(t);
  Vector3f d = hit_p - quad.p;

  TangentFrame frame{ quad.n };
  Vector3f local_geom = frame.to_local(d);
  f32 du_geom = local_geom.x;
  f32 dv_geom = local_geom.y;

  // check if point lies inside rectangle [-w/2, w/2] × [-h/2, h/2]
  if (std::abs(du_geom) > quad.width  / 2.f ||std::abs(dv_geom) > quad.height / 2.f)
    return std::nullopt;

  Vector3f d_tex = quad.tex_transform(d);
  Vector3f local_tex = frame.to_local(d_tex);
  f32 du_tex = local_tex.x;
  f32 dv_tex = local_tex.y;

  f32 s = (du_tex + quad.width  / 2.f) / quad.width;
  f32 t_coord = (dv_tex + quad.height / 2.f) / quad.height;

  HitRecord hit{
    .t = t,
    .p = hit_p,
    .n = n,
    .tex_coord = Point2f{ s, t_coord },
    .mat = quad.surface.mat,
    .Le = Le
  };
  return hit;
}

export PrimitiveSample sample_surface_area(const Quad& quad, RandomGenerator& rng)
{
  // uniform samplin
  f32 u = (rng.uniform() - 0.5f) * quad.width;
  f32 v = (rng.uniform() - 0.5f) * quad.height;

  TangentFrame frame{ quad.n };
  Point3f p_e = quad.p + frame.to_world({u, v, 0.f});
  Vector3f n_e = quad.n;

  f32 pdf_area = 1.f / quad.surface.area;

  PrimitiveSample ps{
    .p = p_e,
    .n = n_e,
    .pdf_area = pdf_area
  };
  return ps;
}

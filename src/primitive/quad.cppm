export module primitive:quad;
import :interface;
import :data;

import core;
import std;

export class Quad : public IPrimitive
{
public:
  Quad(Point3f   center        = Point3f{0.f},
       Surface   surface       = Surface{},
       Transform tex_transform = Transform{},
       Vector3f n              = Vector3f{0.f, 1.f, 0.f},
       f32 width               = 1.f,
       f32 height              = 1.f) :
    IPrimitive{center, surface, tex_transform},
    normal{n},
    width{width},
    height{height}
  {
    this->surface.area = width*height;
  }

  std::optional<HitRecord> intersect(const Ray &ray, f32 t_min, f32 t_max) const override
  {
    f32 denom = dot(ray.d, normal);
    if (std::abs(denom) < 1e-4f)
      return std::nullopt;

    f32 t = dot(center - ray.o, normal) / denom;
    if (t < t_min || t > t_max)
      return std::nullopt;

    Vector3f n = (denom < 0.f) ? normal : -normal;
    Color3f Le = surface.Le;
    if (denom > 0.f && !surface.two_sided)
        Le = Color3f{0.f};

    // the vector from the center of the quad to the hit point
    Point3f hit_p = ray(t);
    Vector3f d = hit_p - center;

    TangentFrame frame{normal};
    Vector3f local_geom = frame.to_local(d);
    f32 du_geom = local_geom.x;
    f32 dv_geom = local_geom.y;

    // check if point lies inside rectangle [-w/2, w/2] × [-h/2, h/2]
    if (std::abs(du_geom) > width  / 2.f ||std::abs(dv_geom) > height / 2.f)
      return std::nullopt;

    Vector3f d_tex = tex_transform(d);
    Vector3f local_tex = frame.to_local(d_tex);
    f32 du_tex = local_tex.x;
    f32 dv_tex = local_tex.y;
    f32 s = (du_tex + width  / 2.f) / width;
    f32 t_coord = (dv_tex + height / 2.f) / height;

    HitRecord hit{
      .t = t,
      .p = hit_p,
      .n = n,
      .tex_coord = Point2f{ s, t_coord },
      .mat = surface.mat,
      .Le = Le
    };
    return hit;
  }

  PrimitiveSample sample_surface_area(RandomGenerator &rng) const override
  {
    // uniform sampling
    f32 u = (rng.uniform() - 0.5f) * width;
    f32 v = (rng.uniform() - 0.5f) * height;

    TangentFrame frame{normal};
    Point3f p_e = center + frame.to_world({u, v, 0.f});
    Vector3f n_e = normal;

    f32 pdf_area = 1.f / surface.area;

    PrimitiveSample ps{
      .p = p_e,
      .n = n_e,
      .pdf_area = pdf_area
    };
    return ps;
  }

  Vector3f normal;
  f32 width, height;
};

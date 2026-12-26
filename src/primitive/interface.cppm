export module primitive:interface;
import :data;

import core;
import std;

export class IPrimitive
{
public:
  IPrimitive(Point3f center          = Point3f{},
             Surface surface         = Surface{},
             Transform tex_transform = Transform{}) :
    center{center}, surface{surface}, tex_transform{tex_transform} {}

  ~IPrimitive() = default;

  virtual std::optional<HitRecord> intersect(const Ray &ray, f32 t_min, f32 t_max) const = 0;

  // Sample a point on the entire surface with respect to area
  virtual PrimitiveSample sample_surface_area(RandomGenerator &rng) const = 0;

  Point3f center;           // the world position
  Surface surface;          // material, area, Le
  Transform tex_transform;  // useful for texture mapping
};

export module primitive;

export import :data;
export import :sphere;
export import :disk;
export import :plane;
export import :quad;

import core;
import std;

export using Primitive = std::variant<Sphere, Disk, Plane, Quad>;

export std::optional<HitRecord> intersect_primitive(const Disk&   disk,   Ray ray, f32 t_min, f32 t_max);
export std::optional<HitRecord> intersect_primitive(const Sphere& sphere, Ray ray, f32 t_min, f32 t_max);
export std::optional<HitRecord> intersect_primitive(const Plane&  plane,  Ray ray, f32 t_min, f32 t_max);
export std::optional<HitRecord> intersect_primitive(const Quad&   quad,   Ray ray, f32 t_min, f32 t_max);

// Sample a point on the entire surface uniformly with respect to area
export PrimitiveSample sample_surface_area(const Disk&   disk,   RandomGenerator& rng);
export PrimitiveSample sample_surface_area(const Sphere& sphere, RandomGenerator& rng);
export PrimitiveSample sample_surface_area(const Plane&  plane,  RandomGenerator& rng) { return PrimitiveSample{}; /*I cannot sample an infinite plane*/}
export PrimitiveSample sample_surface_area(const Quad&   quad,   RandomGenerator& rng);

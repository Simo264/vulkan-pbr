export module primitive;

export import :data;
export import :sphere;
export import :disk;
export import :quad;

import core;
import std;

export using Primitive = std::variant<Sphere, Disk>;

export std::optional<HitRecord> intersect_primitive(const Disk&    disk,   Ray ray, f32 t_min, f32 t_max);
export std::optional<HitRecord> intersect_primitive(const Sphere&  sphere, Ray ray, f32 t_min, f32 t_max);

// calculate primitive surface area
export f32 sphere_surface_area(f32 r) { return PI*r*r; }
export f32 disk_surface_area(f32 r) { return PI*r*r; }

// Sample a point on the entire surface uniformly with respect to area
export PrimitiveSample sample_surface_area(const Disk&   disk,   RandomGenerator& rng);
export PrimitiveSample sample_surface_area(const Sphere& sphere, RandomGenerator& rng);

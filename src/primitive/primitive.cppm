export module primitive;

export import :data;
export import :sphere;
export import :disk;
export import :plane;
export import :quad;

import core;
import std;

export using Primitive = std::variant<Sphere, Disk, Plane, Quad>;

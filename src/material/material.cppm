export module material;

export import :diffuse;
export import :conductor;
export import :dielectric;

import core;
import std;

export using Material = std::variant<Diffuse, Conductor, Dielectric>;

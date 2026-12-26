export module light;

export import :sample;
export import :point_light;
export import :diffuse_area_light;
export import :uniform_infinite_light;
export import :image_infinite_light;

import core;
import std;

export using LightSource = std::variant<PointLight, DiffuseAreaLight>;
export using EnvironmentLightSource = std::variant<UniformInfiniteLight, ImageInfiniteLight>;
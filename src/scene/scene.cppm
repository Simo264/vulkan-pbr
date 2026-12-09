export module scene;

import core;
import primitive;
import light_source;
import std;

export class Scene
{
public:
  explicit Scene() : m_objects{} {}

  auto& get_objects()      const { return m_objects; }
  auto& get_light_source() const { return m_light_source; }
  auto& get_env_light()    const { return m_env_light; }

  void add_object(Primitive obj) { m_objects.push_back(obj); }
  void set_light_source(LightSource light)
  {
    // register both the light source and its geometry in the scene
    m_light_source = light;

    std::visit([&](const auto& l) {
      using T = std::decay_t<decltype(l)>;
      if constexpr (std::is_same_v<T, DiffuseAreaLight>)
      {
        f32 area = l.get_area();
        if (area <= 0.f)
          throw std::runtime_error("Area light has zero area. This is not allowed.");

        m_objects.push_back(l.shape);
      }
    }, light);
  }

  void set_environment(EnvironmentLightSource env) { m_env_light = std::move(env); }

  // returns true on the first intersection in [t_min, t_max].
  bool any_hit(Ray ray, f32 t_min = 1e-3f) const
  {
    for (const auto& obj : m_objects)
    {
      bool hit = std::visit([&](const auto& shape) { return intersect_primitive(shape, ray, t_min, ray.t_max).has_value();}, obj);
      if (hit)
        return true;
    }
    return false;
  }

  // builds the shadow ray from a surface point toward a light and test visibility.
  bool is_occluded(Point3f p, Vector3f n, Vector3f wi_world, f32 distance) const
  {
    f32 side = std::copysign(1.f, dot(wi_world, n));
    Point3f origin = p + n * (side * 1e-3f);
    f32 t_max = distance * (1.f - 1e-3f);

    Ray shadow_ray{origin, wi_world, t_max};
    return any_hit(shadow_ray);
  }

  // returns the closest intersection in [t_min, t_max], or std::nullopt if no intersection.
  std::optional<HitRecord> intersect(Ray ray, f32 t_min = 1e-3f, f32 t_max = MAX_FLOAT_32) const
  {
    std::optional<HitRecord> best = std::nullopt;
    f32 closest = std::min(t_max, ray.t_max);

    for (const auto& obj : m_objects)
    {
      std::visit([&](const auto& obj) {
        if (auto hit = intersect_primitive(obj, ray, t_min, closest))
        {
          closest = hit->t;
          best = hit;
        }
      }, obj);
    }
    return best;
  }

private:
  std::vector<Primitive> m_objects;
  std::optional<LightSource> m_light_source;          // single light source (point light - area light)
  std::optional<EnvironmentLightSource> m_env_light;  // single uniform infinite light for the entire scene
};

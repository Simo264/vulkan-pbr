export module light_source:light_sample;

import core;

export struct LightSample
{
  Vector3f wi{0.f};         // the incident direction (world space)
  Color3f  L{0.f};          // the radiance leaving the light toward the receiving point
  f32      pdf{0.f};        // the PDF value for the light sample
  f32      dist{0.f};       // distance from light
  bool     is_delta{false}; // true if the light is a delta light (point or directional)
};

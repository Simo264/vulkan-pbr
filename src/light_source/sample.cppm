export module light:sample;

import core;

export struct LightSample
{
  Vector3f wi{};            // the incident direction (world space)
  Color3f  L{};             // the radiance leaving the light toward the receiving point
  f32      pdf{};           // the PDF value for the light sample
  f32      dist{};          // distance from light
  bool     is_delta{false}; // true if the light is a delta light (point or directional)
};

export module light:interface;
import :sample;

import core;
import std;

export class ILight
{
public:
  ILight() = default;
  ~ILight() = default;

  // Returns the radiance emitted by the light at point `pe` (p_emitted) in direction `w`.
  // The `ne` (n_emitted) is the light’s geometric normal at `pe`
  virtual Color3f L(Point3f pe, Vector3f ne, Vector3f w) const = 0;

  // Picks one representative point `pe` on the light’s surface
  // and returns the light contribution toward `ps` (p_surface).
  virtual LightSample sample_Li(Point3f ps, RandomGenerator &rng, bool allow_incomplete_PDF = false) const = 0;

  // pdf_Li() method is the light-sampling equivalent of IMaterial::pdf()
  virtual f32 pdf_Li(Point3f ps, Vector3f wi, bool allow_incomplete_PDF = false) const = 0;
};

export module material:interface;

import core;
import bsdf;

export class IMaterial
{
public:
  IMaterial() = default;
  ~IMaterial() = default;

  // Sample incoming direction `wi` (with importance sampling)
  virtual BSDFSample sample(Point2f st, Vector3f wo, RandomGenerator &rng) const = 0;

  // Evaluates the BSDF `f` for a given pair of directions, both expressed
  // in the local shading frame (normal = +z).
  // It returns only the value of f.
  virtual Color3f evaluate(Point2f st, Vector3f wo, Vector3f wi) const = 0;

  // Evaluates the probability density that sample() method
  // would have produced the direction `wi`.
  // Unlike the sample() method, this function does not draw a random direction;
  // it only evaluates the density of the sampling strategy at a given `wi`.
  virtual f32 pdf(Vector3f wo, Vector3f wi) const = 0;
};

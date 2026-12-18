export module material;

export import :diffuse;
export import :conductor;
export import :dielectric;

import core;
import std;

export using Material = std::variant<Diffuse, Conductor, Dielectric>;

// Here, the material CHOOSES wi (importance sampling) and returns
// a BSDFSample (wi, f, pdf, cos_i). It is used when the direction is ours to pick,
// i.e. to continue a path (indirect lighting).
export BSDFSample sample_material(const Diffuse&    mat, Point2f st, Vector3f wo, RandomGenerator& rng);
export BSDFSample sample_material(const Conductor&  mat, Point2f st, Vector3f wo, RandomGenerator& rng);
export BSDFSample sample_material(const Dielectric& mat, Point2f st, Vector3f wo, RandomGenerator& rng);

// Evaluates the BSDF f(wo, wi) for a given pair of directions, both expressed
// in the local shading frame (normal = +z). It returns only the value of f.
// Here, wi is GIVEN from outside (e.g. the direction toward a light) and
// the material only answers "how much light is scattered from wi to wo?".
// No random numbers and no pdf are involved.
export Color3f eval_material(const Diffuse&    mat, Point2f st, Vector3f wo, Vector3f wi);
export Color3f eval_material(const Conductor&  mat, Point2f st, Vector3f wo, Vector3f wi);
export Color3f eval_material(const Dielectric& mat, Point2f st, Vector3f wo, Vector3f wi);


// This function evaluates the probability density that sample_material()
// would have produced the direction `wi`.
//
// Unlike sample_material, this function does not draw a random direction;
// it only evaluates the density of the sampling strategy at a given `wi`.
export f32 pdf_material(const Diffuse&    mat, Vector3f wo, Vector3f wi);
export f32 pdf_material(const Conductor&  mat, Vector3f wo, Vector3f wi);
export f32 pdf_material(const Dielectric& mat, Vector3f wo, Vector3f wi);

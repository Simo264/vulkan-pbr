export module material:diffuse;

import core;
import bsdf;
import sampling;
import image;
import std;

// The Lambertian model describes a perfect diffuse surface that scatters incident illumination equally in all directions.
// It is a reasonable approximation to many real-world surfaces such as paper or matte paint.
export struct Diffuse
{
  Color3f albedo{0.9f}; // reflactance
  Texture2D tex_albedo;
};

export BSDFSample sample_material(const Diffuse& mat, Vector3f wo, RandomGenerator& rng)
{
  Vector3f wi = sample_cosine_hemisphere(rng);
  if (!same_hemisphere(wo, wi))
    return BSDFSample{};

  f32 cos_i = wi.z;
  if (cos_i <= 0.f)
    return BSDFSample{};

  BSDFSample s{
    .wi      = wi,
    .f       = Color3f{mat.albedo / PI},
    .pdf     = cos_i / PI,
    .cos_i   = cos_i,
    .valid   = true,
    .is_specular = false
  };
  return s;
}

export Color3f eval_material(const Diffuse& mat, Vector3f wo, Vector3f wi)
{
  if (!same_hemisphere(wo, wi))
    return Color3f{0.f};

  //   Lambertian reflection scatters light equally in all directions of the
  //   hemisphere, so the BRDF is the constant f = albedo / PI. The division by PI
  //   ensures energy conservation: the integral of f * cos over the hemisphere
  //   equals albedo.
  //   Reflection only: if wo and wi lie in opposite hemispheres, return 0.
  return mat.albedo / PI; // This is the BRDF function for Diffuse material
}

export f32 pdf_material(const Diffuse& mat, Vector3f wo, Vector3f wi)
{
  // For Diffuse, sample_material(Diffuse) draws `wi` from a cosine-weighted hemisphere, so the density is:
  //    cos(theta_i) / pi
  // on the same hemisphere as `wo`, and zero on the opposite one.

  if (!same_hemisphere(wo, wi))
      return 0.f;

  f32 cos_i = wi.z;
  if (cos_i <= 0.f)
      return 0.f;

  return cos_i / PI;
}

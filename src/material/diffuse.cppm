export module material:diffuse;
import :interface;

import core;
import sampling;
import image;
import std;

// The Lambertian model describes a perfect diffuse surface that scatters incident illumination equally in all directions.
export class Diffuse : public IMaterial
{
public:
  Diffuse(Color3f albedo = Color3f{1.0f}, Texture2D tex_albedo = Texture2D{}) :
    albedo{albedo},
    tex_albedo{tex_albedo} {}

  BSDFSample sample(Point2f st, Vector3f wo, RandomGenerator &rng) const override
  {
    Vector3f wi = sample_cosine_hemisphere(rng);
    if (!same_hemisphere(wo, wi))
      return BSDFSample{};

    f32 cos_i = wi.z;
    Color3f albedo = get_albedo(st);
    BSDFSample s{
      .wi      = wi,
      .f       = Color3f{albedo / PI},
      .pdf     = cos_i / PI,
      .cos_i   = cos_i,
      .valid   = true,
      .is_specular = false
    };
    return s;
  }

  Color3f evaluate(Point2f st, Vector3f wo, Vector3f wi) const override
  {
    // The BRDF is the constant f = albedo / PI
    Color3f albedo = get_albedo(st);
    return albedo / PI;
  }

  f32 pdf(Vector3f wo, Vector3f wi) const override
  {
    f32 cos_i = wi.z;
    if (!same_hemisphere(wo, wi) || cos_i <= 0.f)
        return 0.f;

    return cos_i / PI;
  }

  Color3f get_albedo(Point2f st) const
  {
    if (!tex_albedo.is_valid())
      return albedo;
    return tex_albedo.evaluate(st.x, st.y);
  }

  Color3f albedo; // reflactance
  Texture2D tex_albedo;
};

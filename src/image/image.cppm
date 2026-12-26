export module image;
export import image_data;
export import image_io;
export import texture;

import core;
import std;

// https://modelviewer.dev/examples/tone-mapping
// The Khronos PBR Neutral tone mapper
export Color3f PBR_neutral_tone_mapper(Color3f color)
{
  static f32 start_compression = 0.8f - 0.04f;
  static f32 desaturation = 0.15f;

  f32 x = std::min(color.r, std::min(color.g, color.b));
  f32 offset = x < 0.08f ? x - 6.25f * x * x : 0.04f;
  color -= Color3f{offset};

  f32 peak = std::max(color.r, std::max(color.g, color.b));
  if (peak < start_compression)
    return color;

  f32 d = 1. - start_compression;
  f32 new_peak = 1. - d * d / (peak + d - start_compression);
  color *= new_peak / peak;

  f32 g = 1. - 1. / (desaturation * (peak - new_peak) + 1.);
  return lerp(color, new_peak * Color3f{1, 1, 1}, g);
}

// Decodes an sRGB-encoded value [0,1] into linear radiance.
export f32 srgb_to_linear(f32 srgb)
{
  // https://physicallybased.info/tools/
  if (srgb <= 0.04045f)
    return srgb / 12.92f;
  return std::pow((srgb + 0.055f) / 1.055f, 2.4f);
}
export Color3f srgb_to_linear(Color3f srgb) { return Color3f{ srgb_to_linear(srgb.r), srgb_to_linear(srgb.g), srgb_to_linear(srgb.b) }; }

// Encodes a linear radiance value [0,1] into sRGB.
export f32 linear_to_srgb(f32 linear)
{
  // https://physicallybased.info/tools/
  if (linear <= 0.0031308f)
    return linear * 12.92f;
  return 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
}

export Color3f linear_to_srgb(Color3f linear){ return Color3f{ linear_to_srgb(linear.r), linear_to_srgb(linear.g), linear_to_srgb(linear.b) }; }

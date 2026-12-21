export module image;
export import image_data;
export import image_io;
export import texture;

import core;
import std;

// Decodes an sRGB-encoded value [0,1] into linear radiance.
export f32 srgb_to_linear(f32 srgb)
{
  // https://physicallybased.info/tools/
  // sRGB =
  //  if (Linear < 0.0031308) Linear * 12.92
  //  else (1.055 * pow(Linear, 0.41666) - 0.055)

  if (srgb <= 0.04045f)
    return srgb / 12.92f;
  return std::pow((srgb + 0.055f) / 1.055f, 2.4f);
}

// Encodes a linear radiance value [0,1] into sRGB.
export f32 linear_to_srgb(f32 linear)
{
  // https://physicallybased.info/tools/
  // Linear =
  //  if (sRGB < 0.04045) sRGB * 0.0773993808
  //  else (pow(sRGB * 0.9478672986 + 0.0521327014, 2.4))

  if (linear <= 0.0031308f)
    return linear * 12.92f;
  return 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
}

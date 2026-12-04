export module core.color;

import core.types;
import std;

export{

  struct Color3f
  {
    constexpr Color3f() = default;
    constexpr Color3f(f32 r, f32 g, f32 b) : r{r}, g{g}, b{b} {}
    explicit constexpr Color3f(f32 v) : r{v}, g{v}, b{v} {}

    constexpr bool operator==(Color3f o) { return this->r == o.r && this->g == o.g && this->b == o.b; }
    constexpr Color3f& operator+=(Color3f o) { r += o.r; g += o.g; b += o.b; return *this; }
    constexpr Color3f& operator-=(Color3f o) { r -= o.r; g -= o.g; b -= o.b; return *this; }
    constexpr Color3f& operator*=(Color3f o) { r *= o.r; g *= o.g; b *= o.b; return *this; }
    constexpr Color3f& operator/=(Color3f o) { r /= o.r; g /= o.g; b /= o.b; return *this; }
    constexpr Color3f& operator*=(f32 s) { r *= s; g *= s; b *= s; return *this; }
    constexpr Color3f& operator/=(f32 s) { f32 inv = 1.f / s; r *= inv; g *= inv; b *= inv; return *this; }

    f32 r{}, g{}, b{};
  };

  //constexpr bool operator==(Color3f a, Color3f b) { return a == b; }
  constexpr Color3f operator+(Color3f a, Color3f b) { return a += b; }
  constexpr Color3f operator-(Color3f a, Color3f b) { return a -= b; }
  constexpr Color3f operator*(Color3f a, Color3f b) { return a *= b; }
  constexpr Color3f operator/(Color3f a, Color3f b) { return a /= b; }
  constexpr Color3f operator-(Color3f& c) { return {-c.r, -c.g, -c.b}; }
  constexpr Color3f operator*(Color3f c, f32 s) { return c *= s; }
  constexpr Color3f operator*(f32 s, Color3f c) { return c *= s; }
  constexpr Color3f operator/(Color3f c, f32 s) { return c /= s; }
  constexpr Color3f clamp(const Color3f& c, f32 lo = 0.f, f32 hi = 1.f)
  {
    return {
      std::min(std::max(c.r, lo), hi),
      std::min(std::max(c.g, lo), hi),
      std::min(std::max(c.b, lo), hi)
    };
  }
  constexpr Color3f lerp(Color3f a, Color3f b, f32 t) { return a + t * (b - a); }

  // Decodes an sRGB-encoded value [0,1] into linear radiance.
  f32 srgb_to_linear(f32 srgb)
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
  f32 linear_to_srgb(f32 linear)
  {
    // https://physicallybased.info/tools/
    // Linear =
    //  if (sRGB < 0.04045) sRGB * 0.0773993808
    //  else (pow(sRGB * 0.9478672986 + 0.0521327014, 2.4))

    if (linear <= 0.0031308f)
      return linear * 12.92f;
    return 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
  }

};

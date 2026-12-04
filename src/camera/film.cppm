export module camera:film;

import core;
import std;

export struct Film
{
  Film() = default;
  Film(i32 res_x, i32 res_y, f32 hw, f32 hh) :
    res_x{res_x},
    res_y{res_y},
    half_w{hw},
    half_h{hh},
    pixels(static_cast<usize>(res_x) * static_cast<usize>(res_y), Color3f{0.f, 0.f, 0.f})
  {}

  void add_sample(i32 x, i32 y, Color3f c) { pixels.at(static_cast<usize>(y) * res_x + x) += c; }
  void set_at(i32 x, i32 y, Color3f c) { pixels.at(static_cast<usize>(y) * res_x + x) = c; }
  Color3f value_at(i32 x, i32 y) const { return pixels.at(static_cast<usize>(y) * res_x + x); }

  // resolution
  i32 res_x{}, res_y{};

  // dimension of the film
  f32 half_w{}, half_h{};

  // color buffer
  std::vector<Color3f> pixels;
};

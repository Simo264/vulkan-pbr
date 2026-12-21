export module texture;

import image_data;
import core;
import std;

export enum class TextureWrapMode { Clamp, Repeat };

export class Texture2D
{
public:
  Texture2D(const ImageLDR *image = nullptr, TextureWrapMode wrap_u = TextureWrapMode::Clamp, TextureWrapMode wrap_v = TextureWrapMode::Clamp) :
    image{image},
    wrap_u{wrap_u},
    wrap_v{wrap_v} {}

  Color3f evaluate(f32 s, f32 t) const
  {
    if(!is_valid())
    {
      std::println("Warning: Color3f evaluate(f32 s, f32 t) const -> ImageLDR* image is nullptr");
      return Color3f{0.f};
    }

    i32 width = image->width;
    i32 height = image->height;
    i32 channels = image->channels;
    const auto& pixels = image->pixels;

    // clamp s,t to [0,1]
    s = apply_wrap(s, wrap_u);
    t = apply_wrap(t, wrap_v);

    i32 x = std::clamp(static_cast<i32>(s * width),  0, width-1);
    i32 y = std::clamp(static_cast<i32>(t * height),  0, height-1);
    i32 idx = (y * width + x) * channels;
    return Color3f{ pixels[idx], pixels[idx+1], pixels[idx+2] };
  }

  bool is_valid() const { return image != nullptr; }

  const ImageLDR *image;
  TextureWrapMode wrap_u;
  TextureWrapMode wrap_v;

private:
  f32 apply_wrap(f32 x, TextureWrapMode mode) const
  {
    if (mode == TextureWrapMode::Repeat)
      return x - std::floor(x);
    return std::clamp(x, 0.f, 1.f);
  }
};

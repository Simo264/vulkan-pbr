module;
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

export module image;
import core;
import std;

// 8-bit images (i.e. 24 bits per pixel for a color image) are considered Low Dynamic Range.
export struct ImageLDR
{
  std::vector<f32> pixels{}; // linear space, [0,1]
  i32 width{0};
  i32 height{0};
  i32 channels{0};

  bool is_valid() const { return !pixels.empty() && width > 0 && height > 0 && channels > 0; }
};

// An High Dynamic Range image stores pixel values that span the whole tonal range of real-world scenes.
// Therefore, is encoded in a format that allows the largest range of values, e.g. floating-point values
// stored with 32 bits per color channel.
// Another characteristic of an HDR image is that it stores linear values.
// This means that the value of a pixel from an HDR image is proportional to the amount of light measured by the camera.
struct ImageHDR{};

export struct Texture2D
{
  const ImageLDR *image;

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
    s = std::clamp(s, 0.f, 1.f);
    t = std::clamp(t, 0.f, 1.f);

    i32 x = std::clamp(static_cast<i32>(s * width),  0, width-1);
    i32 y = std::clamp(static_cast<i32>(t * height),  0, height-1);
    i32 idx = (y * width + x) * channels;
    return Color3f{ pixels[idx], pixels[idx+1], pixels[idx+2] };
  }

  bool is_valid() const { return image != nullptr; }
};

export namespace stb
{
  bool save_image_rgb8(std::string_view filename, const ImageLDR& image)
  {
    if (filename.empty())
      throw std::runtime_error("Empty filename");

    std::vector<u8> pixels(image.pixels.size());
    for (usize i = 0; i < image.pixels.size(); ++i)
      pixels[i] = static_cast<u8>(image.pixels[i] * 255);

    std::string path{filename};
    bool write = stbi_write_png(
        path.c_str(),
        image.width,
        image.height,
        image.channels,
        pixels.data(),
        image.width * image.channels
    );
    return write != 0;
  }

  ImageLDR load_image_rgb8(std::string_view filename)
  {
    if (filename.empty())
      throw std::runtime_error("Empty filename");

    std::string path{filename};
    i32 width{0}, height{0}, channels{0};

    u8* data = static_cast<u8*>(stbi_load(path.c_str(), &width, &height, &channels, 3));
    if (!data)
      throw std::runtime_error("Data is null");

    usize size = static_cast<usize>(width) * static_cast<usize>(height) * 3;

    ImageLDR image;
    image.width = width;
    image.height = height;
    image.channels = 3;
    image.pixels.resize(size);
    for (usize i = 0; i < size; ++i)
      image.pixels[i] = std::clamp(static_cast<f32>(data[i]) * INV_255, 0.f, 1.f); // from [0-255] to [0-1] sRGB

    stbi_image_free(data);
    return image;
  }
}

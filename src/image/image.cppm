module;
#include <stdexcept>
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
#if 0
export struct ImageHDR
{
  std::vector<f32> pixels{}; // HDR image uses float type; values can exceed 255
  i32 width{0};
  i32 height{0};
  i32 channels{0};

  bool is_valid() const { return !pixels.empty() && width > 0 && height > 0 && channels > 0; }
};
#endif

export struct Texture2D
{
  const ImageLDR* image;

  Color3f evaluate(f32 s, f32 t) const
  {
    return Color3f{0.f};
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

#if 0
  bool save_image_rgb32(std::string_view filename, const ImageHDR& image)
  {
    if (filename.empty())
      return false;

    std::string path{filename};
    bool write = stbi_write_hdr(
        path.c_str(),
        image.width,
        image.height,
        image.channels,
        image.pixels.data()
    );
    return write != 0;
  }

  std::optional<ImageHDR> load_image_rgb32(std::string_view filename)
  {
    if (filename.empty())
      return std::nullopt;

    // Load image as float array (values will be linear)
    std::string path{filename};
    i32 width{0}, height{0}, channels{0};
    f32* data = stbi_loadf(path.c_str(), &width, &height, &channels, 3); // 3 -> force for RGB

    if (!data)
      return std::nullopt;

    usize pixel_count = static_cast<usize>(width) * static_cast<usize>(height) * 3;
    std::vector<f32> pixels(data, data + pixel_count);
    stbi_image_free(data);

    ImageHDR image{
      .pixels = std::move(pixels),
      .width = width,
      .height = height,
      .channels = 3,
    };
    return image;
  }
#endif
}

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
  std::vector<u8> pixels{}; // RGB8 format
  i32 width{0};
  i32 height{0};
  i32 channels{0};

  bool is_valid() const
  {
    return width > 0 && height > 0 && channels > 0 && pixels.size() == static_cast<usize>(width) * height * channels;
  }
};

// An High Dynamic Range image stores pixel values that span the whole tonal range of real-world scenes.
// Therefore, is encoded in a format that allows the largest range of values, e.g. floating-point values
// stored with 32 bits per color channel.
// Another characteristic of an HDR image is that it stores linear values.
// This means that the value of a pixel from an HDR image is proportional to the amount of light measured by the camera.
export struct ImageHDR
{
  std::vector<f32> pixels{};
  i32 width{0};
  i32 height{0};
  i32 channels{0};

  void print()
  {
    std::println("[ImageHDR] {}x{}, {} channels, {} pixels", width, height, channels, pixels.size());
  }

  bool is_valid() const
  {
    return width > 0 && height > 0 && channels > 0 && pixels.size() == static_cast<usize>(width) * height * channels;
  }
};


export namespace stb
{
  bool save_image_rgb8(std::string_view filename, const ImageLDR& image)
  {
    if (!image.is_valid() || filename.empty())
      return false;

    std::string path{filename};
    bool write = stbi_write_png(
        path.c_str(),
        image.width,
        image.height,
        image.channels,
        image.pixels.data(),
        image.width * image.channels
    );
    return write != 0;
  }
  bool save_image_rgb32(std::string_view filename, const ImageHDR& image)
  {
    if (!image.is_valid() || filename.empty())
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

  std::optional<ImageLDR> load_image_rgb8(std::string_view filename)
  {
    if (filename.empty())
      return std::nullopt;

    std::string path{filename};
    i32 width{0}, height{0}, channels{0};

    u8* data = static_cast<u8*>(stbi_load(path.c_str(), &width, &height, &channels, 3));
    if (!data)
      return std::nullopt;

    usize pixel_count = static_cast<usize>(width) * static_cast<usize>(height) * 3;
    std::vector<u8> pixels(data, data + pixel_count);
    stbi_image_free(data);

    ImageLDR image{
      .pixels = std::move(pixels),
      .width = width,
      .height = height,
      .channels = 3
    };
    return image;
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
      .channels = 3
    };
    return image;
  }
}

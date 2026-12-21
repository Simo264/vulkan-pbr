module;
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

export module image_io;

import image_data;
import core;
import std;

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

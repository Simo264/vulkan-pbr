import std;

import core;
import image;
import camera;
import scene;
import light_source;
import primitive;
import material;
import render;
import std;

std::shared_ptr<ImageHDR> init_hdr()
{
  auto res = stb::load_image_rgb8("hdr/env-midday-sunflowers.png");
  if(!res)
    throw std::runtime_error("Failed to load HDR environment map");

  const ImageLDR& ldr = *res;
  std::println("Loaded HDR environment map: {}x{} pixels, {} channels", ldr.width, ldr.height, ldr.channels);

  ImageHDR hdr;
  hdr.width    = ldr.width;
  hdr.height   = ldr.height;
  hdr.channels = ldr.channels;
  hdr.pixels.resize(ldr.pixels.size());
  constexpr f32 inv_255 = 1.f / 255.f;

  for (usize i = 0; i < ldr.pixels.size(); ++i)
  {
    f32 srgb = ldr.pixels[i] * inv_255; // normalize between [0,1]
    hdr.pixels[i] = srgb_to_linear(srgb);
  }
  return std::make_shared<ImageHDR>(std::move(hdr));
}

i32 main()
{


  std::shared_ptr<ImageHDR> hdr_image = init_hdr();

  // ==============================
  // Set up scene
  // ==============================

  Disk disk_emitter{
    Point3f{0.f, 4.5f, 0.f},      // center position
    Vector3f{0.f, -1.f, 0.f},      // normal vector
    1.5f,                          // radius
    Diffuse{Color3f{0.f}},         // material: zero albedo -> no reflection
    Color3f{1.f} * 8.f,           // Le (white)
    true                           // two_sided
  };

  Sphere sphere_emitter{
    Point3f{ 0.f, 4.f, 0.f },          // center
    1.f,                              // radius
    Diffuse{Color3f{0.f}},             // material: zero albedo -> pure emitter
    Color3f{1.0f} * 12,                  // Le
    true                               // two_sided
  };

  PointLight point_light{
    Point3f{0.0f, 4.f, 0.f}, // position
    30.f                     // intensity
  };

  // UniformInfiniteLight uniform_env_map{
  //   Color3f{0.5},    // Le ambient light
  //   50.f             // Radius of the sphere that surrounds the scene
  // };

  // ImageInfiniteLight image_env_map{hdr_image, 100.f, rotate_x(-90.f)};

  Scene scene;

  //scene.add_light(point_light);
  //scene.add_light(DiffuseAreaLight{disk_emitter});
  scene.add_light(DiffuseAreaLight{sphere_emitter});
  //scene.set_environment(uniform_env_map);
  //scene.set_environment(image_env_map);

  scene.add_object(Disk{
    Point3f{0.f, -1.f, 0.f},
    Vector3f{0.f, 1.f, 0.f},
    15.f,
    Diffuse{.albedo = Color3f{0.8f, 0.9f, 1.f}}
  });
  scene.add_object(Sphere{
    Point3f{3.f, 0.f, 3.f},
    1.f,
    Diffuse{.albedo = Color3f{0.75f, 0.15f, 0.15}} // red diffuse
  });
  scene.add_object(Sphere{
    Point3f{-3.5f, 0.f, 1.f},
    1.f,
    Conductor{
      .eta = Color3f{0.155, 0.116, 0.138},  // silver metal
      .k   = Color3f{4.83, 3.99, 2.48},
      .alpha_x = 1e-4, .alpha_y = 1e-4      // roughness
    }
  });
  scene.add_object(Sphere{
    Point3f{0.f, 0.f, 0.f},
    1.f,
    Dielectric{
      .eta = 1.5f,                      // glass
      .alpha_x = 1e-4, .alpha_y = 1e-4  // roughness
    }
  });

  // ==============================
  // Prepare for rendering
  // ==============================

  RenderSettings settings{
    .image_width       = 900,
    .image_height      = 720,
    .samples_per_pixel = 32,
    .max_depth         = 8,
    .tile_size         = 32,
    .num_threads       = 10, // std::thread::hardware_concurrency()
    .exposure          = 1.0f
  };

  Camera camera{
    Point3f{0.f, 3.f, -7.f}, // position
    Point3f{0.f, 2.f, 0.f},   // look at
    90.f,                     // FOV in degrees,
    settings.image_width,
    settings.image_height
  };

  start_rendering(camera, scene, settings);
  render_to_image(camera, "output.png", settings);
  return 0;
}

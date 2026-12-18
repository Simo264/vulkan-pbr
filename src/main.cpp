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

i32 main()
{
  ImageLDR radiance_map = stb::load_image_rgb8("hdr/env-midday-sunflowers.png");
  std::ranges::for_each(radiance_map.pixels, [](f32& value) { value = srgb_to_linear(value); /* from sRGB to linear space */ });
  ImageLDR texture_tile = stb::load_image_rgb8("textures/uv-checker.png");
  std::ranges::for_each(texture_tile.pixels, [](f32& value) { value = srgb_to_linear(value); /* from sRGB to linear space */ });


  // ==============================
  // Set up scene
  // ==============================

  Disk disk_emitter{
    Point3f{0.f, 2.0f, 6.f},      // center position
    Vector3f{0.f, 0.f, -1.f},     // normal vector
    1.5f,                         // radius
    Diffuse{Color3f{0.f}},        // material: zero albedo -> no reflection
    Color3f{1.f} * 8,             // Le (white)
    true                          // two-sided emission
  };
  Sphere sphere_emitter{
    Point3f{0.f, 2.0f, 6.f},       // center
    1.0f,                         // radius
    Diffuse{Color3f{0.f}},        // material: zero albedo -> pure emitter
    Transform{},                  // texture transfomation
    Color3f{1.0f} * 8,            // Le
    true                          // two-sided emission
  };
  PointLight point_light{
    Point3f{0.0f, 4.f, 0.f}, // position
    30.f                     // intensity
  };

  UniformInfiniteLight uniform_env_map{Color3f{0.f}, 50.f};
  ImageInfiniteLight image_env_map{radiance_map, 100.f, 0.85f, rotate_x(-90.f)};

  Scene scene;

  //scene.add_light(point_light);
  //scene.set_light_source(DiffuseAreaLight{disk_emitter});
  //scene.set_light_source(DiffuseAreaLight{sphere_emitter});
  //scene.set_environment(std::move(uniform_env_map));
  //scene.set_environment(std::move(image_env_map));

  scene.add_object(Disk{
    Point3f{0.f, -1.f, 0.f},
    Vector3f{0.f, 1.f, 0.f},
    15.f,
    Diffuse{.albedo = Color3f{0.8f, 0.9f, 1.f}}
  });
  scene.add_object(Sphere{
    Point3f{0.f, 0.f, 0.f}, // center
    1.f,  // radius
    Diffuse{.albedo = Color3f{}, .tex_albedo = Texture2D{&texture_tile}}, // material
    rotate_x(90.f) // texture transformation
  });
  scene.add_object(Sphere{
    Point3f{-3.f, 0.f, 1.f}, // center
    1.f,  // radius
    Diffuse{.albedo = Color3f{}, .tex_albedo = Texture2D{&texture_tile}}, // material
    rotate_y(90.f) // texture transformation
  });
  scene.add_object(Sphere{
    Point3f{3.f, 0.f, 1.f}, // center
    1.f,  // radius
    Diffuse{.albedo = Color3f{}, .tex_albedo = Texture2D{&texture_tile}}, // material
    rotate_z(90.f) // texture transformation
  });
  scene.add_object(Sphere{
    Point3f{-2.f, 0.f, 5.f},
    1.f,
    Conductor{
      .eta = Color3f{0.155, 0.116, 0.138},  // silver metal
      .k   = Color3f{4.83, 3.99, 2.48},
      .alpha_x = 1e-4, .alpha_y = 1e-4      // roughness
    }
  });
  scene.add_object(Sphere{
    Point3f{2.f, 0.f, 5.f},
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
    .samples_per_pixel = 128,
    .max_depth         = 8,
    .tile_size         = 32,
    .num_threads       = 10, // std::thread::hardware_concurrency()
    .exposure          = 1.0f
  };

  Camera camera{
    Point3f{0.f, 5.f, -9.f}, // position
    Point3f{0.f, 2.f, 0.f},   // look at
    35.f,                     // FOV in degrees,
    settings.image_width,
    settings.image_height
  };

  start_rendering(camera, scene, settings);
  ImageLDR output = render_to_image(camera, settings);
  std::ranges::for_each(output.pixels, [](f32& value) { value = std::clamp(linear_to_srgb(value), 0.f, 1.f); });

  if (!stb::save_image_rgb8("output.png", output))
    throw std::runtime_error("Failed to save output image");

  return 0;
}

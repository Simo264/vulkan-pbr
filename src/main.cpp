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

  Scene scene;

  // ==============================
  // Set up lighting
  // ==============================

  Disk disk_emitter{
    Point3f{0.f, 2.0f, 6.f}, // center
    Vector3f{0.f, 0.f, -1.f}, // n
    1.5f, // r
    Surface{
      .mat = Diffuse{Color3f{0.f}}, // material: zero albedo -> no reflection
      .Le = Color3f{1.f} * 8,
      .area = disk_surface_area(1.5f),
      .two_sided = true
    },
  };
  Sphere sphere_emitter{
    Point3f{0.f, 2.0f, 6.f}, // center
    1.0f, // radius
    Surface{
      .mat = Diffuse{Color3f{0.f}}, // Diffuse material: zero albedo -> pure emitter
      .Le = Color3f{1.0f} * 8,
      .area = sphere_surface_area(1.f),
      .two_sided = true
    },
    Transform{}, // texture transformation
  };
  PointLight point_light{Point3f{0.0f, 4.f, 0.f}, 30.f };
  UniformInfiniteLight uniform_env_map{Color3f{0.f}, 50.f};
  ImageInfiniteLight image_env_map{radiance_map, 100.f, 0.85f, rotate_x(-90.f)};

  //scene.add_light(point_light);
  //scene.set_light_source(DiffuseAreaLight{disk_emitter});
  //scene.set_light_source(DiffuseAreaLight{sphere_emitter});
  //scene.set_environment(std::move(uniform_env_map));
  //scene.set_environment(std::move(image_env_map));

  // ==============================
  // Set up objects
  // ==============================

  scene.add_object(Disk{
    Point3f{0.f, -1.f, 0.f}, // position
    Vector3f{0.f, 1.f, 0.f}, // n
    15.f, // r
    Surface{
      .mat = Diffuse{Color3f{0.8f, 0.9f, 1.f}},
      .Le = Color3f{0.f},
      .area = disk_surface_area(15.f),
      .two_sided = false
    }
  });
  scene.add_object(Sphere{
    Point3f{0.f, 0.f, 0.f}, // center
    1.f,  // radius
    Surface{
      .mat = Diffuse{Color3f{0.f}, Texture2D{&texture_tile}},
      .Le = Color3f{0.f}, // no emitter
      .area = sphere_surface_area(1.f),
      .two_sided = false,
    },
    rotate_x(90.f) // texture transformation
  });
  scene.add_object(Sphere{
    Point3f{-3.f, 0.f, 1.f}, // center
    1.f,  // radius
    Surface{
      .mat = Diffuse{Color3f{0.f}, Texture2D{&texture_tile}},
      .Le = Color3f{0.f}, // no emitter
      .area = sphere_surface_area(1.f),
      .two_sided = false,
    },
    rotate_y(90.f) // texture transformation
  });
  scene.add_object(Sphere{
    Point3f{3.f, 0.f, 1.f}, // center
    1.f,  // radius
    Surface{
      .mat = Diffuse{Color3f{0.f}, Texture2D{&texture_tile}},
      .Le = Color3f{0.f}, // no emitter
      .area = sphere_surface_area(1.f),
      .two_sided = false,
    },
    rotate_z(90.f) // texture transformation
  });

  scene.add_object(Sphere{
    Point3f{-3.f, 0.f, 7.f}, // center
    1.f, // radius
    Surface{
      .mat = Conductor{Color3f{0.155, 0.116, 0.138}, Color3f{4.83, 3.99, 2.48}, 1e-4, 1e-4 /* polished metal */},
      .Le = Color3f{0.f}, // no emitter
      .area = sphere_surface_area(1.f),
      .two_sided = false,
    },
  });
  scene.add_object(Sphere{
    Point3f{0.f, 0.f, 7.f}, // center
    1.f, // radius
    Surface{
      .mat = Dielectric{1.5f, 1e-4f, 1e-4f, /* polished glass*/},
      .Le = Color3f{0.f}, // no emitter
      .area = sphere_surface_area(1.f),
      .two_sided = false,
    },
  });
  scene.add_object(Sphere{
    Point3f{3.f, 0.f, 7.f}, // center
    1.f, // radius
    Surface{
      .mat = Diffuse{Color3f{0.6f, 0.f, 0.f} /* red diffuse*/},
      .Le = Color3f{0.f}, // no emitter
      .area = sphere_surface_area(1.f),
      .two_sided = false,
    },
  });

  // ==============================
  // Prepare for rendering
  // ==============================

  RenderSettings settings{
    .image_width       = 900,
    .image_height      = 720,
    .samples_per_pixel = 16,
    .max_depth         = 8,
    .tile_size         = 32,
    .num_threads       = 10,
    //.exposure          = 1.0f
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

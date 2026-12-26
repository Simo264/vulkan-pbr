import std;

import core;
import image;
import camera;
import scene;
import light;
import primitive;
import material;
import render;
import std;

i32 main()
{
#if 0
  ImageLDR radiance_map = stb::load_image_rgb8("hdr/env-midday-sunflowers.png");
  std::ranges::for_each(radiance_map.pixels, [](f32& value) { value = srgb_to_linear(value); /* from sRGB to linear space */ });
  ImageLDR texture_uvchecker = stb::load_image_rgb8("textures/uv-checker.png");
  std::ranges::for_each(texture_uvchecker.pixels, [](f32& value) { value = srgb_to_linear(value); /* from sRGB to linear space */ });
  ImageLDR texture_uvchecker2 = stb::load_image_rgb8("textures/CustomUVChecker_byValle.png");
  std::ranges::for_each(texture_uvchecker2.pixels, [](f32& value) { value = srgb_to_linear(value); /* from sRGB to linear space */ });
#endif

  Scene scene;

  // ==============================
  // Set up lighting
  // ==============================
#if 0
  Disk disk_emitter{
    Point3f{0.f, 4.0f, 0.f}, // center
    Vector3f{0.f, -1.f, 0.f}, // n
    1.0f, // r
    Surface{
      .mat = Diffuse{Color3f{0.f}}, // material: zero albedo -> no reflection
      .Le = Color3f{1.f} * 8,
    },
  };
  Sphere sphere_emitter{
    Point3f{0.f, 4.0f, 0.f}, // center
    1.0f, // radius
    Surface{
      .mat = Diffuse{Color3f{0.f}}, // Diffuse material: zero albedo -> pure emitter
      .Le = Color3f{1.0f} * 16,
    },
  };
  Quad quad_emitter{
    Point3f{0.f, 4.5f, 0.f}, // center
    Vector3f{0.f, -1.f, 0.f},  // n
    3.f, 3.f,
    Surface{
      .mat = Diffuse{Color3f{0.f}}, // material: zero albedo -> no reflection
      .Le = Color3f{1.f}*8,
    },
  };
  PointLight point_light{Point3f{0.0f, 4.f, 0.f}, 30.f };
  UniformInfiniteLight uniform_env_map{Color3f{0.f}, 50.f};
  ImageInfiniteLight image_env_map{radiance_map, 100.f, 0.5f, rotate_x(-90.f)};

  //scene.add_light(point_light);
  //scene.set_light_source(DiffuseAreaLight{disk_emitter});
  //scene.set_light_source(DiffuseAreaLight{sphere_emitter});
  //scene.set_light_source(DiffuseAreaLight{quad_emitter});
  //scene.set_environment(std::move(uniform_env_map));
  //scene.set_environment(std::move(image_env_map));
#endif


  // ==============================
  // Set up objects
  // ==============================

  scene.add_object(Quad{
    Point3f{0.f, -1.f, 0.f}, // center
    Surface{
      .mat = Diffuse{srgb_to_linear(Color3f{0.8f, 0.9f, 1.f,}), /*Texture2D{&texture_uvchecker, TextureWrapMode::Repeat, TextureWrapMode::Repeat}*/}
    },
    Transform{},
    Vector3f{0.f, 1.f, 0.f}, // normal
    30.f, 30.f, // w ,h
  });
  scene.add_object(Sphere{
    Point3f{0.f, 0.f, 0.f}, // center
    Surface{
      .mat = Diffuse{srgb_to_linear(Color3f{0.77f, 0.15f, 0.15f})}
    },
    Transform{},
    1.f,  // radius
  });

#if 0
  // glass spheres
  scene.add_object(Sphere{
    Point3f{-3.f, 0.f, 0.f}, // center
    1.f, // radius
    Surface{
      .mat = Dielectric{1.5f, 1e-4, 1e-4 /* polished glass */}
    },
  });
  scene.add_object(Sphere{
    Point3f{0.f, 0.f, 0.f}, // center
    1.f, // radius
    Surface{
      .mat = Dielectric{1.5f, 0.05f, 0.05f /* rough glass */}
    },
  });
  scene.add_object(Sphere{
    Point3f{3.f, 0.f, 0.f}, // center
    1.f, // radius
    Surface{
      .mat = Dielectric{1.5f, 0.15f, 0.15f /* rough glass */}
    },
  });
  // metal spheres
  scene.add_object(Sphere{
    Point3f{-3.f, 0.f, 4.f}, // center
    1.f, // radius
    Surface{
      .mat = Conductor{Color3f{0.155, 0.116, 0.138}, Color3f{4.83, 3.99, 2.48}, 1e-4, 1e-4 /* polished metal */}
    },
  });
  scene.add_object(Sphere{
    Point3f{0.f, 0.f, 4.f}, // center
    1.f, // radius
    Surface{
      .mat = Conductor{Color3f{0.155, 0.116, 0.138}, Color3f{4.83, 3.99, 2.48}, 1e-2, 1e-2 /* polished metal */}
    },
  });
  scene.add_object(Sphere{
    Point3f{3.f, 0.f, 4.f}, // center
    1.f, // radius
    Surface{
      .mat = Conductor{Color3f{0.155, 0.116, 0.138}, Color3f{4.83, 3.99, 2.48}, 1e-1, 1e-1 /* polished metal */}
    },
  });
  // diffuse spheres
  scene.add_object(Sphere{
    Point3f{-3.f, 0.f, 8.f}, // center
    1.f,  // radius
    Surface{.mat = Diffuse{Color3f{0.77f, 0.15f, 0.15f}}},
  });
  scene.add_object(Sphere{
    Point3f{0.f, 0.f, 8.f}, // center
    1.f,  // radius
    Surface{
      .mat = Diffuse{Color3f{0.08f, 0.39f, 0.75f}}
    },
  });
  scene.add_object(Sphere{
    Point3f{3.f, 0.f, 8.f}, // center
    1.f,  // radius
    Surface{
      .mat = Diffuse{Color3f{0.18f, 0.49f, 0.19f}}
    },
  });
#endif

  // ==============================
  // Prepare for rendering
  // ==============================

  RenderSettings settings{
    .image_width       = 900,
    .image_height      = 720,
    .samples_per_pixel = 32,
    .max_depth         = 6,
    .tile_size         = 32,
    .num_threads       = 10,
    //.exposure          = 1.0f
  };

  Camera camera{
    Point3f{0.f, 5.f, -10.f}, // position
    Point3f{0.f, 2.f, 0.f},   // look at
    35.f,                     // FOV in degrees,
    settings.image_width,
    settings.image_height
  };

  ImageLDR output = render(camera, scene, settings);
  if (!stb::save_image_rgb8("output.png", output))
    throw std::runtime_error("Failed to save output image");
  return 0;
}

import std;

import core;
import scene;
import camera;
import primitive;
import bsdf;
import material;
import hit_record;
import light_source;
import image;
import stb;

constexpr auto image_output       = "output.png";
constexpr auto image_width        = 900;
constexpr auto image_height       = 720;
constexpr auto samples_per_pixel  = 1024;
constexpr auto max_depth          = 5;
constexpr auto num_threads        = 10;
constexpr auto tile_size          = 32; // 32x32
constexpr auto tiles_x            = (image_width + tile_size - 1) / tile_size;
constexpr auto tiles_y            = (image_height + tile_size - 1) / tile_size;
constexpr auto n_tiles            = tiles_x * tiles_y;

// When you generate a BSDF sample, you need to preserve information about the previous vertex.
struct PreviousVertex
{
  Point3f position{0.f};
  f32 bsdf_pdf{0.f};
  bool is_specular{false};
  bool valid{false};
};

// The balance heuristic is a common and robust choice of MIS weights:
//    w_i (x) = (n_i p_i (x))/(sum_j n_j p_j (x))
//
// For example, with two strategies, this become:
//    w_a (x) = (n_a p_a(x))/(n_a p_a(x) + n_b p_b(x))
//    w_b (x) = (n_b p_b(x))/(n_a p_a(x) + n_b p_b(x))
f32 balance_heuristic(i32 n_a, f32 pdf_a, i32 n_b, f32 pdf_b)
{
  f32 a = n_a * pdf_a;
  f32 b = n_b * pdf_b;
  f32 sum = a + b;
  if(sum == 0.f)
    return 0.f;

  return a / sum;
}

// An even more effective solution is the Power Heuristic approach (PBRT uses beta=2)
//    w_i (x) = ((n_i p_i (x))^2)/(sum_j (n_j p_j (x))^2)
f32 power_heuristic(i32 n_a, f32 pdf_a, i32 n_b, f32 pdf_b)
{
  f32 a = n_a * pdf_a;
  f32 b = n_b * pdf_b;
  f32 sum = a*a + b*b;
  if(sum == 0.f)
    return 0.f;

  return (a*a) / sum;
}

bool is_occluded(const Scene& scene, Point3f p, Vector3f n, Vector3f wi_world, f32 distance)
{
  f32 side = std::copysign(1.f, dot(wi_world, n));
  Point3f origin = p + n * (side * 1e-3f);
  f32 t_max_shadow = distance * (1.f - 1e-3f);   // 0.1 % short of `distance`

  Ray shadow_ray{origin, wi_world, t_max_shadow};

  auto hit = scene.intersect(shadow_ray);
  if (hit) return true; // in shadow
  return false;
}

Color3f direct_illumination(const Scene& scene, const LightSample& ls, const HitRecord& hit, const TangentFrame& frame, const Vector3f& wo)
{
  if (ls.pdf == 0.f || ls.L == Color3f{0.f})
    return Color3f{0.f};

  Vector3f wi = frame.to_local(ls.wi); // world -> local
  Color3f bsdf = std::visit([&](const auto& m) { return eval_material(m, wo, wi); }, hit.mat);
  if(bsdf == Color3f{0.f})
    return Color3f{0.f};

  if(is_occluded(scene, hit.p, hit.n, ls.wi, ls.dist))
    return Color3f{0.f};

  f32 w_L = 1.0f;
  f32 cos_i = std::abs(wi.z);
  Color3f Li = ls.L;
  f32 p_L = ls.pdf;

  if(!ls.is_delta)
  {
    f32 p_B = std::visit([&](const auto& m){ return pdf_material(m, wo, wi); }, hit.mat);
    w_L = balance_heuristic(1, p_L, 1, p_B); // w_l = p_L /(p_L + p_B)
  }
  return (w_L * bsdf * cos_i * Li) / p_L;
}

Color3f compute_shading(Ray r, const Scene& scene, RandomGenerator& rng, i32 depth, PreviousVertex prev_vertex = PreviousVertex{})
{
  if (depth <= 0) return Color3f{0.f};

  auto hit = scene.intersect(r);
  if (!hit)
  {
    // if (const auto& env = scene.environment_light())
    // {
    //   auto emission = std::visit([&](const auto& l) { return L(l, r.o, Vector3f{0,0,1}, r.d); }, *env);
    //   return emission;
    // }

    // static auto sky_color = [](Vector3f d){ f32 t = 0.5f * (d.y + 1.f); return lerp(Color3f{1.f, 1.f, 1.f}, Color3f{0.5f, 0.7f, 1.f}, t); };
    // return sky_color(r.d);

    return Color3f{0.f};
  }

  // Build the shading frame: an orthonormal basis (s, t, n) centered at the hit point with n = surface normal.
  // All BSDF math happens in this local space, where the normal is the +z axis.
  TangentFrame frame{hit->n};
  Vector3f wo = frame.to_local(-r.d); // in local shading frame

  // ===== Monte Carlo Integration =====
  // ===================================
  // Rendering is full of integration problems, and integral equations generally do not have analytic solutions.
  // The Monte Carlo estimator is a way to estimate an integral using random samples instead of evaluating the function everywhere.
  // If you average enough correctly weighted random samples, the average approaches the true integral. Suppose you want to compute:
  //
  //    integral_a^b f(x) dx
  //
  // Instead of solving it analytically, you pick a random point `xi`, evaluate the function f(xi) at the point `xi`,
  // average those values and scale by the interval [a-b]. That gives the Monte Carlo Estimator:
  //
  //    F_n = (b-a)/n * sum_(i=1)^n f(xi)
  //
  // If `xi` is uniformly chosen from [a,b], its PDF is 1/(b-a). The expected value E[F_n] is equal to the integral:
  //
  //    E[F_n] = integral_a^b f(x) dx
  //
  // Uniform sampling is simple, but often inefficient. You can instead sample from any PDF p(x):
  //
  //    F_n = 1/n sum_i^n f(xi)/p(xi)
  //
  // The expected value of this estimator is the integral:
  //
  //    E[F_n] = integral_a^b f(x) dx
  //
  //
  // ===== Multiple Importance Sampling =====
  // ========================================
  // We want to estimate the rendering equation:
  //
  //    Lo = Le + integral( f(p, wo, wi)*Li(p, wi)*cos_theta_i dwi)
  //
  // For example, a glossy material may reflect light strongly in a narrow range of directions,
  // while an area light may illuminate only a small portion of the hemisphere.
  // Using only one sampling strategy can therefore produce high variance. We use two strategies:
  //    1. Light sampling (p_L): directions towards light sources
  //    2. BSDF sampling (p_B): directions according to the material
  //
  // IMPORTANT: both strategies estimate the same integral.
  //
  // Problem: if we simply add their contributions, we can count the same illumination twice.
  //          MIS solves this by assigning a weight to each contribution.
  //
  // Let's start from the estimator:
  //
  //    F = w_a(X)*(f(X))/(p_a(X)) + w_b(Y)*(f(Y))/(p_b(Y))
  //        |_____________________|   |_____________________|
  //          light sampling              bsdf sampling
  //
  // With the Balance Heuristic:
  //
  //    w_L(x) = p_L(x)/(p_L(x)+p_B(x))
  //    w_B(x) = p_B(x)/(p_L(x)+p_B(x))
  //
  // For any direction where both PDFs are defined:
  //    w_L(x) + w_B(x) = 1
  //
  // This is the fundamental property that prevents double counting while preserving an unbiased estimator.
  //
  // Note: both weights are evaluated at the same direction when comparing the strategies.

  bool hit_emitter = (hit->Le != Color3f{0.f});
  Color3f L_emission = hit_emitter ? hit->Le : Color3f{0.f};

  // Check whether the current ray has reached an emitter through a non-specular (non Delta Dirac) BSDF sample.
  // In that case, we need to apply the complementary MIS weight to its emitted radiance.
  if (prev_vertex.valid && hit_emitter && !prev_vertex.is_specular)
  {
    f32 p_B = prev_vertex.bsdf_pdf;
    f32 p_L = 0.f;
    for (const auto& light : scene.lights())
      p_L += std::visit([&](const auto& l) { return pdf_Li(l, prev_vertex.position, r.d); }, light);

    f32 w_B = balance_heuristic(1, p_B, 1, p_L);
    L_emission = w_B * hit->Le;
  }

  Color3f L_direct{0.f};
  Color3f L_indirect{0.f};

  // Light sampling: sampling the light and evaluate the BSDF for the resulting direction.
  for(const auto& light : scene.lights())
  {
    // sample_Li() generates an incoming direction: wi, Li, PDF, distance to the light source.
    LightSample ls = std::visit([&](const auto& l) { return sample_Li(l, hit->p, rng); }, light);
    // Evaluate the BSDF by calling eval_material, and the Monte Carlo Estimator
    L_direct += direct_illumination(scene, ls, *hit, frame, wo);
  }

  // Environment map sampling
  // TODO...

  // BSDF sampling: generate an incoming direction according to the material's BSDF sampling distribution.
  BSDFSample bs = std::visit([&](const auto& m) { return sample_material(m, wo, rng); }, hit->mat); // wi, f, pdf, cos_i
  if(bs.valid && bs.pdf > 0.f && bs.f != Color3f{0.f})
  {
    f32 p_B = bs.pdf;
    f32 cos_i = bs.cos_i;
    Color3f bsdf = bs.f;
    Vector3f wi_local = bs.wi;

    // prev, telling you how the ray was generated.
    PreviousVertex prev{
      .position = hit->p,
      .bsdf_pdf = p_B,
      .is_specular = bs.is_specular,
      .valid = true
    };

    Vector3f wi_world = frame.to_world(wi_local);
    f32 side = std::copysign(1.f, dot(wi_world, hit->n));
    Point3f origin = hit->p + hit->n * (side * 1e-3f);
    Ray new_ray{origin, wi_world, MAX_FLOAT_32};
    Color3f Li = compute_shading(new_ray, scene, rng, depth - 1, prev); // Evaluate the incoming radiance recursively
    L_indirect += (bsdf * Li * cos_i) / p_B;                            // Monte Carlo Estimator: f(X_i)/p(X_i)
  }

  Color3f L_total = L_emission + L_direct + L_indirect;
  return L_total;
}

void render_tile(i32 tile_idx, const Scene& scene, Camera& cam, RandomGenerator& rng)
{
  auto tx = tile_idx % tiles_x;
  auto ty = tile_idx / tiles_x;
  auto x0 = tx * tile_size;
  auto y0 = ty * tile_size;
  auto x1 = std::min(x0 + tile_size, image_width); // clamp for last tile
  auto y1 = std::min(y0 + tile_size, image_height);
  for (auto j = y0; j < y1; ++j)
  {
    for (auto i = x0; i < x1; ++i)
    {
      Color3f c{0.f};
      for (auto s = 0; s < samples_per_pixel; ++s)
      {
        Ray r = cam.generate_ray(static_cast<f32>(i), static_cast<f32>(j), rng.uniform(), rng.uniform());
        c += compute_shading(r, scene, rng, max_depth);
      }
      c = c / static_cast<f32>(samples_per_pixel);
      cam.film.at(i, j) = c;
    }
  }
}

void render_to_image(Camera& cam)
{
  auto filename = ::image_output; // global constant
  auto width    = ::image_width;  // global constant
  auto height   = ::image_height; // global constant
  constexpr auto channels = 3;

  std::vector<u8> pixels(width * height * channels);

  auto to_byte = [](f32 value) -> u8 {
    value = std::clamp(value, 0.f, 1.f);
    return static_cast<u8>(255.f * value);
  };

  for (i32 j = 0; j < height; ++j)
  {
    for (i32 i = 0; i < width; ++i)
    {
      Color3f color = clamp(cam.film.at(i, j), 0.f, 1.f);
      i32 index = (j * width + i) * channels;
      pixels[index + 0] = to_byte(color.r);
      pixels[index + 1] = to_byte(color.g);
      pixels[index + 2] = to_byte(color.b);
    }
  }

  ImageLDR image{
    .pixels   = std::move(pixels),
    .width    = width,
    .height   = height,
    .channels = channels
  };

  if (!stb::save_image_rgb8(filename, image))
    throw std::runtime_error("Failed to save PNG image");
}

i32 main()
{
  Camera camera{
    Point3f{0.f, 3.f, -7.f}, // position
    Point3f{0.f, 2.f, 0.f},   // look at
    90.f,                     // FOV in degrees,
    image_width, image_height
  };

  //   std::shared_ptr<ImageHDR> hdr_image;
  //   if(auto res = stb::load_image_rgb8("hdr/env-midday-sunflowers.png"))
  //   {
  //     ImageLDR ldr = res.value();
  //     std::println("Loaded HDR environment map: {}x{} pixels, {} channels", ldr.width, ldr.height, ldr.channels);
  //
  //     ImageHDR hdr;
  //     hdr.width    = ldr.width;
  //     hdr.height   = ldr.height;
  //     hdr.channels = ldr.channels;
  //     hdr.pixels.resize(ldr.pixels.size());
  //     constexpr f32 inv_255 = 1.f / 255.f;
  //
  //     auto srgb_to_linear = [](f32 x){
  //       if (x <= 0.04045f)
  //         return x / 12.92f;
  //       return std::pow((x + 0.055f) / 1.055f, 2.4f);
  //     };
  //
  //     for (usize i = 0; i < ldr.pixels.size(); ++i)
  //     {
  //       f32 v = ldr.pixels[i] * inv_255;
  //       hdr.pixels[i] = srgb_to_linear(v);
  //     }
  //
  //     hdr_image = std::make_shared<ImageHDR>(std::move(hdr));
  //   }
  //   else
  //     throw std::runtime_error("Failed to load HDR environment map");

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

  auto t_start = std::chrono::steady_clock::now();
  std::atomic<i32> tiles_done{0};
  std::atomic<i32> next_tile{0};
  std::atomic<i32> last_pct{-1};
  std::mutex print_mutex;
  auto report_progress = [&]() {
    auto done = tiles_done.load(std::memory_order_relaxed);
    auto pct  = 100 * done / n_tiles;

    if (pct == last_pct.load(std::memory_order_relaxed) && done != n_tiles)
      return;

    std::lock_guard lock(print_mutex);
    if (pct == last_pct.load(std::memory_order_relaxed) && done != n_tiles)
      return;
    last_pct.store(pct, std::memory_order_relaxed);

    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration<f64>(now - t_start).count();
    auto eta = (done > 0) ? elapsed * (n_tiles - done) / done : 0.0;
    std::println("[{:>3}%] {}/{} tiles  {:.1f}s elapsed, {:.1f}s ETA", pct, done, n_tiles, elapsed, eta);
  };

  std::vector<std::jthread> workers;
  workers.reserve(num_threads);
  for (auto t = 0; t < num_threads; ++t)
  {
    workers.emplace_back([&, t](std::stop_token st) {
      RandomGenerator rng{ 12345u + static_cast<u32>(t) * 1000u };
      while (!st.stop_requested())
      {
        auto tile_idx = next_tile.fetch_add(1, std::memory_order_relaxed);
        if (tile_idx >= n_tiles)
          break;

        render_tile(tile_idx, scene, camera, rng);
        tiles_done.fetch_add(1, std::memory_order_relaxed);
        report_progress();
      }
    });
  }

  for (auto& w : workers)
    w.join();

  auto t_end = std::chrono::steady_clock::now();
  auto elapsed = std::chrono::duration<f64>(t_end - t_start).count();
  std::println("Rendered in {:.2f} s", elapsed);
  render_to_image(camera);
  return 0;
}

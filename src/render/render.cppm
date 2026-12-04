export module render;

import core;
import camera;
import scene;
import integrator;
import image;
import std;

export struct RenderSettings
{
  i32 image_width       {1920};
  i32 image_height      {1080};
  i32 samples_per_pixel {32};
  i32 max_depth         {8};
  i32 tile_size         {32};
  i32 num_threads       {1};
  f32 exposure          {1.0f};  // linear multiplier before tone mapping
};

// private declarations
void render_tile(i32 tile_idx, Camera& cam, const Scene& scene, const RenderSettings& settings, RandomGenerator& rng, i32 tiles_x);


// =================================
// Public function implementations
// =================================

export void start_rendering(Camera& cam, const Scene& scene, const RenderSettings& settings)
{
  auto tiles_x = (settings.image_width  + settings.tile_size - 1) / settings.tile_size;
  auto tiles_y = (settings.image_height + settings.tile_size - 1) / settings.tile_size;
  auto n_tiles = tiles_x * tiles_y;
  auto n_threads = settings.num_threads;

  std::atomic<i32> next_tile{0};
  std::atomic<i32> tiles_done{0};
  std::atomic<i32> last_pct{-1};
  std::mutex print_mutex;
  auto t_start = std::chrono::steady_clock::now();

  auto report = [&](i32 done) {
    auto pct = 100 * done / n_tiles;

    if (pct == last_pct.load(std::memory_order_relaxed))
      return;

    last_pct.store(pct, std::memory_order_relaxed);
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration<f64>(now - t_start).count();
    auto eta = done > 0 ? elapsed * (n_tiles - done) / done : 0.0;
    std::lock_guard lock(print_mutex);
    std::println("[{:>3}%] {}/{} tiles {:.1f}s elapsed, {:.1f}s ETA", pct, done, n_tiles, elapsed, eta);
  };

  std::vector<std::jthread> workers;
  workers.reserve(n_threads);
  for (i32 t = 0; t < n_threads; ++t)
  {
    workers.emplace_back([&, t](std::stop_token st) {
      RandomGenerator rng{12345u + static_cast<u32>(t) * 1000u};
      while (!st.stop_requested())
      {
        auto idx = next_tile.fetch_add(1, std::memory_order_relaxed);

        if (idx >= n_tiles)
          break;

        render_tile(idx, cam, scene, settings, rng, tiles_x);

        auto done = tiles_done.fetch_add(1, std::memory_order_relaxed) + 1;
        report(done);
      }
    });
  }

  for (auto& w : workers)
    w.join();

  auto t_end = std::chrono::steady_clock::now();
  auto total = std::chrono::duration<f64>(t_end - t_start).count();
  std::println("Rendered in {:.2f} s", total);
}

export void render_to_image(const Camera& cam, std::string_view filename, const RenderSettings& settings)
{
  constexpr auto channels = 3;
  std::vector<u8> pixels(settings.image_width * settings.image_height * channels);

  auto encode_channel = [&](f32 linear) -> u8 {
    //f32 exposed = linear * settings.exposure;
    // f32 mapped  = aces_tonemap(exposed);
    f32 encoded = linear_to_srgb(linear);
    f32 norm = std::clamp(linear, 0.f, 1.f);
    norm = std::round(255.f * norm);
    return static_cast<u8>(norm);
  };

  for (i32 j = 0; j < settings.image_height; ++j)
  {
    for (i32 i = 0; i < settings.image_width; ++i)
    {
      Color3f c = cam.film.value_at(i, j);
      i32 idx = (j * settings.image_width + i) * channels;
      pixels[idx + 0] = encode_channel(c.r);
      pixels[idx + 1] = encode_channel(c.g);
      pixels[idx + 2] = encode_channel(c.b);
    }
  }

  ImageLDR image{
    .pixels   = std::move(pixels),
    .width    = settings.image_width,
    .height   = settings.image_height,
    .channels = channels
  };

  if (!stb::save_image_rgb8(filename, image))
    throw std::runtime_error("Failed to save PNG image");
}

// =================================
// Private function implementations
// =================================

void render_tile(i32 tile_idx, Camera& cam, const Scene& scene, const RenderSettings& settings, RandomGenerator& rng, i32 tiles_x)
{
  auto tx = tile_idx % tiles_x;
  auto ty = tile_idx / tiles_x;
  auto x0 = tx * settings.tile_size;
  auto y0 = ty * settings.tile_size;
  auto x1 = std::min(x0 + settings.tile_size, settings.image_width);
  auto y1 = std::min(y0 + settings.tile_size, settings.image_height);
  for (auto j = y0; j < y1; ++j)
  {
    for (auto i = x0; i < x1; ++i)
    {
      Color3f c{0.f};
      for (auto k = 0; k < settings.samples_per_pixel; ++k)
      {
        Ray r = cam.generate_ray(static_cast<f32>(i), static_cast<f32>(j), rng.uniform(), rng.uniform());
        c += compute_shading(r, scene, rng, settings.max_depth);
      }
      c = c / static_cast<f32>(settings.samples_per_pixel);

      cam.film.set_at(i, j, c);
    }
  }
}

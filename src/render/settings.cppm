export module render:settings;

import core;

export struct RenderSettings
{
  i32 image_width       {1920};
  i32 image_height      {1080};
  i32 samples_per_pixel {32};
  i32 max_depth         {8};
  i32 tile_size         {32};
  i32 num_threads       {1};
  // f32 exposure          {1.0f};  // linear multiplier before tone mapping
};

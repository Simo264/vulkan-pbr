export module render:data;

import core;

// When you generate a BSDF sample, you need to preserve information about the previous vertex.
export struct PreviousVertex
{
  Point3f position{0.f};
  f32 bsdf_pdf{0.f};
  bool is_specular{false};
  bool valid{false};
};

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

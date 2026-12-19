export module primitive:data;

import core;
import material;

export struct HitRecord
{
  f32      t{0.f};            // ray intersection: r = o + td
  Point3f  p{0.f};            // the surface point
  Vector3f n{0.f, 0.f, 1.f};  // the surface normal; flipped to face the ray (shading normal)
  Point2f  tex_coord{0.f};
  Material mat{};
  Color3f  Le{0.f};            // emitted radiance (independent of material)
};

export struct PrimitiveSample
{
  Point3f  p{};   // world-space point on the surface
  Vector3f n{};   // geometric normal at p
  f32      pdf_area{};
};

export struct Surface
{
  Material mat{};           // the surface material
  Color3f  Le{0.f};         // emitted radiance (independent of material)
  f32      area{0.f};
  bool     two_sided{true}; // false -> emits only on the +normal side; true -> emits on both sides

  bool is_emitter() const { return Le != Color3f{0.f}; }

  // Returns the total emitted power of the surface
  //   Color3f power() const
  //   {
  //     if(Le == Color3f{0.f})
  //       return Color3f{0.f};
  //
  //     if(two_sided)
  //       return 2.f * PI * area * Le;
  //     return PI * area * Le;
  //   }
};

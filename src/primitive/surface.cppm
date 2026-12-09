export module primitive:surface;

import core;
import std;

import material;

export struct Surface
{
  Material mat{};   // the surface material
  Color3f Le{0.f};  // emitted radiance (independent of material)
  f32 area{0.f};
  bool two_sided;  // false -> emits only on the +normal side; true -> emits on both sides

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

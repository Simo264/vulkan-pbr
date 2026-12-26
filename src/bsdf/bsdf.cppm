export module bsdf;

export import :fresnel;
export import :trowbridge_reitz;

export struct BSDFSample
{
  Vector3f wi{};                // local-space direction
  Color3f  f{};                 // The BSDF function: f = f_r + f_t
  f32      pdf{};               // useful in Monte Carlo integration
  f32      cos_i{};             // cosine between surface normal and the incident beam
  bool     valid{false};        // set false at any early-out
  bool     is_specular{false};  // set true if the sample is a specular reflection or transmission
};

export bool same_hemisphere(Vector3f w, Vector3f wp)
{
  return w.z * wp.z > 0;
}

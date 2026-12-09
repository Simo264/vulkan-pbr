module;
#include <stdexcept>
export module light_source:image_infinite_light;
import :light_sample;

import core;
import std;

import image;
import sampling;

Vector3f equalarea_square_to_sphere(Point2f p);
Point2f equalarea_sphere_to_square(Vector3f d);

// `ImageInfiniteLight` is a useful infinite light variation that uses an Image to define the directional distribution of emitted radiance.
// Given an image that represents the distribution of incident radiance in a real-world environment (*environment map*),
// this light can be used to render objects under the same illumination.
export class ImageInfiniteLight
{
public:
  ImageInfiniteLight(ImageHDR radiance_map, f32 radius = 100.f, f32 exposure = 1.f, Transform render_from_light = Transform{})
  {
    // PBRT samples image locations with probability proportional to their brightness. This is called importance sampling.
    // Bright regions are chosen more often because they are more likely to make a large contribution to the lighting integral.
    // PBRT builds two sampling distributions from the same environment image:
    // 1. Full image distribution: samples the complete environment, including broad sky illumination
    // 2. Compensated distribution: concentrates samples on unusually bright regions

    // Build sampling weights from pixel luminance
    std::vector<f32> weights = this->get_sampling_weights(radiance_map);

    // Full distribution: proportional to brightness
    i32 w = radiance_map.width;
    i32 h = radiance_map.height;
    full_distr = PiecewiseConstant2D{weights, w, h};

    // Compensated distribution: only the unusually bright pixels
    // Focuses on unusually bright regions (sun, lamps) and gives 0 weight to everything at or below the average brightness.
    f32 sum = std::ranges::fold_left(weights, 0.f, std::plus{});
    f32 average = sum / static_cast<f32>(weights.size());

    std::vector<f32> compensated_weights(weights.size());    // Pre-allocate size
    std::ranges::copy(weights, compensated_weights.begin()); // Copy weights
    for(usize i = 0; i < compensated_weights.size(); i++)
      compensated_weights[i] = std::max(compensated_weights[i] - average, 0.f);

    f32 compensated_sum = std::ranges::fold_left(compensated_weights, 0.f, std::plus{});
    bool compensated_valid = compensated_sum > 0.f;
    // If every compensated weight is 0 -> uniform image
    if(compensated_valid)
      compensated_distr = PiecewiseConstant2D{compensated_weights, w, h};

    this->r = radius;
    this->exposure = exposure;
    this->render_from_light = render_from_light;
    this->radiance_map = std::move(radiance_map);
  }

  ImageInfiniteLight(const ImageInfiniteLight&) = delete;
  ImageInfiniteLight& operator=(const ImageInfiniteLight&) = delete;
  ImageInfiniteLight(ImageInfiniteLight&&) = default;
  ImageInfiniteLight& operator=(ImageInfiniteLight&&) = default;

  // Look up the radiance of the environment at image coordinates (u, v).
  Color3f image_Le(Point2f uv) const
  {
    i32 width = radiance_map.width;
    i32 height = radiance_map.height;
    i32 channels = radiance_map.channels;
    const auto& pixels = radiance_map.pixels;

    i32 x = std::clamp(static_cast<i32>(uv.x * width),  0, width  - 1);
    i32 y = std::clamp(static_cast<i32>(uv.y * height), 0, height - 1);
    i32 idx = (y * width + x) * channels;
    Color3f Le = Color3f{ pixels[idx+0], pixels[idx+1], pixels[idx+2]};
    return Le * exposure;
  }

  ImageHDR radiance_map;           // HDR image that represents the distribution of incident radiance in a real-world environment
  Transform render_from_light{};   // The transform is a rotation that orients the environment map.
  f32 r{0.f};                      // radius of the sphere that surrounds the scene, used to compute the distance to the light source
  f32 exposure{1.f};               // exposure / intensity

  PiecewiseConstant2D full_distr;         // the full image distribution
  PiecewiseConstant2D compensated_distr;  // the compensated distribution

private:
  std::vector<f32> get_sampling_weights(const ImageHDR& radiance_map)
  {
    // Row-major array: weights[j * W + i] for pixel (i, j)
    i32 W = radiance_map.width;
    i32 H = radiance_map.height;
    i32 C = radiance_map.channels;
    std::vector<f32> weights(W*H);

    for(i32 j = 0; j < H; j++)
    {
      for(i32 i = 0; i < W; i++)
      {
        i32 idx = (j * W + i) * C;

        // Values must already be in linear space radiance
        f32 r = radiance_map.pixels[idx + 0];
        f32 g = radiance_map.pixels[idx + 1];
        f32 b = radiance_map.pixels[idx + 2];
        //Rec. 709 luminance coefficients
        weights[j * W + i] = (0.2126f * r) + (0.7152f * g) + (0.0722f * b);
      }
    }
    return weights;
  }
};

// Returns the radiance emitted by the environment in the direction w.
// The w direction is the direction of the ray that has left the scene
// (e.g. a ray reflected by a mirror or refracted by glass).
// The environment is defined by a radiance map (ImageHDR) in octahedral equal-area parameterisation.
export Color3f L(const ImageInfiniteLight& light, Point3f /*pe*/, Vector3f /*ne*/, Vector3f w)
{
  // We transform w from the rendering space to the light space using the inverse of render_from_light
  Vector3f w_light = normalize(inverse(light.render_from_light)(w));
  // Let’s convert the direction into (u, v) coordinates within the square [0,1]^2 using the equal-area projection.
  Point2f uv = equalarea_sphere_to_square(w_light);
  // Look up the nearest pixel.
  Color3f Le = light.image_Le(uv);
  return Le;
}

export LightSample sample_Li(const ImageInfiniteLight&  light, Point3f ps, RandomGenerator& rng, bool allow_incomplete_PDF)
{
  // Choose the distribution.
  //  - allow_incomplete_PDF = true : integrator is already sampling the BSDF,
  //    so the light only needs to cover the bright regions. Use the compensated distribution.
  //  - allow_incomplete_PDF = false: NEE needs a complete coverage of the sphere,
  //    so use the full distribution.
  //
  // If the compensated distribution is degenerate, refuse to sample: return pdf = 0
  // and let the integrator fall back to BSDF sampling.

  const PiecewiseConstant2D* dist = allow_incomplete_PDF ? &light.compensated_distr : &light.full_distr;

  // Degenerate distribution (all weights zero) → cannot sample.
  if (dist->integral() == 0.f)
    return LightSample{}; // pdf = 0

  // Sample image coordinates with probability proportional to the image brightness.
  // `map_pdf` is the density in [0,1]^2.

  f32 map_pdf = 0.f;
  Point2f uv = dist->sample(rng, &map_pdf, nullptr);
  if (map_pdf == 0.f)
    return LightSample{}; // degenerate

  // uv -> unit direction (equal-area mapping).
  Vector3f w_light = equalarea_square_to_sphere(uv);
  // light-space -> render-space.
  Vector3f wi = normalize(light.render_from_light(w_light));

  f32 pdf = map_pdf / (4.f * PI); // This is exact for the octahedral mapping
  Color3f Le = light.image_Le(uv);
  f32 dist_to_env = 2.f * light.r; // Shadow-ray length
  LightSample ls{
    .wi = wi,
    .L  = Le,
    .pdf = pdf,
    .dist = dist_to_env,
    .is_delta = false
  };
  return ls;
}

// Return the density (in solid angle) of sampling direction wi from the
// environment light, given the sampling strategy controlled by
// allow_incomplete_PDF. Must return the exact value that sample_Li would
// have returned for the same wi and the same flag - this is what makes
// MIS consistent.
export f32 pdf_Li(const ImageInfiniteLight& light, Point3f ps, Vector3f wi, bool allow_incomplete_PDF)
{
  // Choose the same distribution as sample_Li. The allow_incomplete_PDF = true means BSDF sampling is already covering the diffuse
  // contribution, so the light only needs to cover the bright regions (compensated distribution).
  const PiecewiseConstant2D& dist = allow_incomplete_PDF ? light.compensated_distr : light.full_distr;

  if (dist.integral() == 0.f)
    return 0.f;

  Vector3f w_light = normalize(inverse(light.render_from_light)(wi));
  Point2f uv = equalarea_sphere_to_square(w_light);
  f32 map_pdf = dist.pdf(uv);
  return map_pdf / (4.f * PI);
}


// Maps a point (u, v) in [0,1]^2 to a unit direction on the sphere.
// The mapping is ‘equal-area’: equal areas in the square correspond to equal solid angles on the sphere.
// This forms the basis for sampling the environment uniformly with respect to the solid angle.
Vector3f equalarea_square_to_sphere(Point2f p)
{
  // Remap [0,1]^2 to [-1,1]^2, the domain used by the octahedral layout.
  f32 u = 2.f * p.x - 1.f;
  f32 v = 2.f * p.y - 1.f;

  f32 up = std::abs(u);
  f32 vp = std::abs(v);

  // "signed distance" tells us whether the point is in the inner diamond
  //    |u|+|v| < 1     -> upper hemisphere
  //    |u|+|v| > 1     -> lower hemisphere
  f32 signed_distance = 1 - (up + vp);
  f32 d = std::abs(signed_distance);  // is the distance from the edge of diamond
  f32 r = 1 - d;                      // r=0 -> center;   r=1 -> on the edge
  f32 sqr_r = r*r;

  // phi = ((vp - up)/r + 1) * pi/4
  f32 phi = (r == 0.f ? 1.f : (vp - up) / r + 1.f) * PI / 4.f;

  // z = 1 - r^2.
  f32 z = std::copysign(1.f - sqr_r, signed_distance);

  // (x,y) coordinate are given from projection of the disk of radius r onto the hemisphere
  f32 cos_phi = std::copysign(std::cos(phi), u);
  f32 sin_phi = std::copysign(std::sin(phi), v);

  return Vector3f{
    cos_phi * r * std::sqrt(std::max(0.f, 2.f - sqr_r)),
    sin_phi * r * std::sqrt(std::max(0.f, 2.f - sqr_r)),
  z};
}

// This is the inverse of equalarea_square_to_sphere().
// This function maps a unit direction `d` (d.x, d.y, d.z) on the sphere to a point (u,v) in [0,1]^2.
// This mapping is "equal-area": an infinitesimal area dA on the square corresponds to a solid angle onto the sphere.
// dw = 4PI dA
//
// This is fundamental for sampling the environment uniformly with respect to the solid angle.
Point2f equalarea_sphere_to_square(Vector3f d)
{
  f32 x_abs = std::abs(d.x);
  f32 y_abs = std::abs(d.y);
  f32 z_abs = std::abs(d.z);

  // recover r from |z| = 1 − r^2
  f32 r = std::sqrt(std::max(0.f, 1.f - z_abs));

  // phi = atan2(|y|, |x|).
  f32 phi = 0.f;
  if(r != 0.f)
    phi = std::atan2(y_abs, x_abs);

  f32 signed_distance = 1.f - r;
  if(d.z < 0.f)
    signed_distance = r - 1.f;

  // phi      = ((vp - up)/r + 1) * PI/4
  // up + vp  = 1 - signed_distance
  f32 up = ((1.f - signed_distance) - r * (4.f * phi / PI - 1.f)) / 2.f;
  f32 vp = ((1.f - signed_distance) + r * (4.f * phi / PI - 1.f)) / 2.f;

  f32 u = std::copysign(up, d.x);
  f32 v = std::copysign(vp, d.y);

  // map from [-1,1]^2 to [0,1]^2.
  return Point2f{ (u + 1.f) / 2.f, (v + 1.f) / 2.f };
}

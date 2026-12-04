export module integrator;
export import :mis;

import core;
import scene;
import primitive;
import light_source;
import bsdf;
import std;

// When you generate a BSDF sample, you need to preserve information about the previous vertex.
export struct PreviousVertex
{
  Point3f position{0.f};
  f32 bsdf_pdf{0.f};
  bool is_specular{false};
  bool valid{false};
};

export Color3f direct_illumination(const Scene& scene,
                                   const LightSample& ls,
                                   const HitRecord& hit,
                                   const TangentFrame& frame,
                                   const Vector3f& wo)
{
  if (ls.pdf == 0.f || ls.L == Color3f{0.f})
    return Color3f{0.f};

  Vector3f wi = frame.to_local(ls.wi); // world -> local
  Color3f bsdf = std::visit([&](const auto& m) { return eval_material(m, wo, wi); }, hit.mat);
  if(bsdf == Color3f{0.f})
    return Color3f{0.f};

  if(scene.is_occluded(hit.p, hit.n, ls.wi, ls.dist))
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


export Color3f compute_shading(const Ray& r,
                               const Scene& scene,
                               RandomGenerator& rng,
                               i32 depth,
                               PreviousVertex prev_vertex = PreviousVertex{})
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

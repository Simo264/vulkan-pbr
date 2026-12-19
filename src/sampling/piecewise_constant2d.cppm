export module sampling:piecewise_constant2d;

import :piecewise_constant1d;

import core;
import std;

// The Piecewise-constant 2D functions: for an environment image, the function is 2D
//    f(u,v)
// The image is divided into an (n_u x n_v) grid of cells. Each cell has a constant value:
//    f(u,v) = f[i, j]
//
// PBRT wants to sample a 2D coordinate (u,v) with probability proportional to the cell value.
// The standard technique is to decompose the 2D distribution into two 1D distributions:
//    p(u,v) = p(v)p(u|v)
//
// Here:
// - p(v)     is the marginal distribution: how likely each row is overall
// - p(u|v)   is the conditional distribution: given that row v was chosen, how likely each column within that row is.
export struct PiecewiseConstant2D
{
  PiecewiseConstant2D() : min{},
                          max{},
                          nu{},
                          nv{},
                          p_conditional{},
                          p_marginal{} {}

  PiecewiseConstant2D(std::span<const f32> f, int nu, int nv, Point2f min = Point2f{0.f, 0.f}, Point2f max = Point2f{1.f, 1.f})
  {
    if (nu <= 0 || nv <= 0)
      throw std::runtime_error("PiecewiseConstant2D: nu and nv must be > 0");

    if (f.size() != static_cast<usize>(nu * nv))
      throw std::runtime_error("PiecewiseConstant2D: span size does not match nu * nv");

    if(min.x >= max.x || min.y >= max.y)
      throw std::runtime_error("PiecewiseConstant2D: max must be greater than min");

    this->min = min;
    this->max = max;
    this->nu = nu;
    this->nv = nv;

    // Compute conditional sampling distributions p(u|v) for each row
    p_conditional.reserve(nv);
    for (auto v = 0; v < nv; ++v)
      p_conditional.emplace_back(f.subspan(v * nu, nu), min.x, max.x); // subspan extracts the 'nu' elements for the current row 'v'

    // Compute marginal sampling distribution p(v)
    std::vector<f32> marginal_func;
    marginal_func.reserve(nv);
    // The integral of the conditional distribution is the total weight of that row
    for (auto v = 0; v < nv; ++v)
      marginal_func.push_back(p_conditional[v].func_int);

    p_marginal = PiecewiseConstant1D{marginal_func, min.y, max.y};
  }

  // In order to sample from the 2D distribution, first a sample is drawn from the p(v) marginal distribution
  // in order to find the v coordinate of the sample.
  // The offset of the sampled function value gives the integer value that determines which of the precomputed
  // conditional distributions should be used for sampling the u value
  Point2f sample(RandomGenerator& rng, f32* pdf_out = nullptr, Point2i* offset_out = nullptr) const
  {
    f32 pdf_v = 0.f;
    i32 offset_v = 0.f;

    // Sample v from the marginal distribution
    f32 v = p_marginal.sample(rng, &pdf_v, &offset_v);
    i32 iv = static_cast<i32>(offset_v);

    // Sample u from the conditional distribution, given the chosen row 'iv'
    f32 pdf_u = 0.f;
    i32 offset_u = 0.f;
    f32 u = p_conditional[iv].sample(rng, &pdf_u, &offset_u);
    i32 iu = offset_u;

    if (pdf_out)
      *pdf_out = pdf_u * pdf_v; // Joint PDF: p(u, v) = p(u|v) * p(v)
    if (offset_out)
      *offset_out = Point2i{iu, iv};

    return Point2f{u, v};
  }

  // The value of the PDF for a given sample value is computed as the product of the
  // conditional and marginal PDFs for sampling it.
  f32 pdf(Point2f pr) const
  {
    // Out-of-bounds check: return 0.f if pr is outside
    if (pr.x < min.x || pr.x > max.x || pr.y < min.y || pr.y > max.y)
      return 0.f;

    f32 area = (max.x - min.x) * (max.y - min.y);
    if (p_marginal.func_int == 0.f)
      return 1.f / area; // Degenerate case: uniform zero distribution
    //  Normalize point to [0, 1]^2 relative to the domain
    f32 pu = (pr.x - min.x) / (max.x - min.x);
    f32 pv = (pr.y - min.y) / (max.y - min.y);
    // Find the discrete cell indices
    i32 iu = std::clamp(static_cast<i32>(pu * static_cast<f32>(nu)), 0, nu - 1);
    i32 iv = std::clamp(static_cast<i32>(pv * static_cast<f32>(nv)), 0, nv - 1);
    // p(u|v) * p(v) = func[iu] / total_integral
    return p_conditional[iv].func[iu] / p_marginal.func_int;
  }

  f32 integral() const { return p_marginal.integral(); }

  Point2f min, max; // domain
  i32 nu, nv;
  std::vector<PiecewiseConstant1D> p_conditional; // p(u|v) conditional distribution
  PiecewiseConstant1D p_marginal;                 // p(v) the marginal distribution
};

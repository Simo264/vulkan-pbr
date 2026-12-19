export module sampling:piecewise_constant1d;

import core;
import std;

// PiecewiseConstant1D solves a very practical problem: how to randomly choose a value with probability proportional to a table of numbers.
// A Piecewise-Constant 1D Function divides [0,1] into n equal intervals of size 1/n. Each interval has a constant value
//    f(x) = v_i
//
// To turn these values into a probability distribution, PBRT first computes the total integral:
//    c = integral_0^1 |f(x)| d x = sum_(i=0)^(n-1) (|v_i|)/n
//
// Because every interval has width 1/n this is simply the average of the absolute values multiplied by 1. The PDF is then:
//    p(x) = (|f(x)|)/c
//
// To sample from this PDF, PBRT builds its cumulative distribution function, or CDF:
//    P(x) = integral_0^x p(t) d t
export struct PiecewiseConstant1D
{
  PiecewiseConstant1D() : func{},
                          cdf{},
                          min{},
                          max{},
                          func_int{} {}
  PiecewiseConstant1D(std::span<const f32> f, f32 min=0.f, f32 max=1.f)
  {
    if(f.empty())
      throw std::runtime_error("PiecewiseConstant1D: f cannot be empty");

    if(min >= max)
      throw std::runtime_error("PiecewiseConstant1D: max must be greater than min");

    this->min = min;
    this->max = max;

    i32 n = static_cast<i32>(f.size());

    func.assign(f.begin(), f.end()); // copy values of f into this->func

    cdf.resize(n + 1);
    std::ranges::fill(cdf, 0.f); // init with zeros

    // Take absolute values
    std::ranges::transform(func, func.begin(), [](f32 v) { return std::abs(v); });

    // Compute integral of step function at x_i
    f32 delta = (max - min) / static_cast<f32>(n);
    for (auto i = 1; i < n + 1; ++i)
      cdf[i] = cdf[i - 1] + func[i - 1] * delta;

    // Transform step function integral into CDF.
    func_int = cdf[n];

    // If every value is zero, the total integral is zero and the PDF cannot be normalized.
    // PBRT handles this special case by using a linear CDF, which produces uniform sampling.
    if(func_int == 0.f)
    {
      for (auto i = 1; i < n + 1; ++i)
        cdf[i] = static_cast<f32>(i) / static_cast<f32>(n);
    }
    else
    {
      for (auto i = 1; i < n + 1; ++i)
        cdf[i] /= func_int;
    }
  }

  // The PiecewiseConstant1D::Sample() method uses the given random sample u to
  // sample from its distribution. It returns the corresponding value x and the value of the
  // PDF p(x). If the optional offset parameter is not nullptr, it returns the offset into the
  // array of function values of the largest index where the CDF was less than or equal to u.
  // (In other words, cdf[offset] <= u < cdf[offset+1].)
  f32 sample(RandomGenerator& rng, f32* pdf_out = nullptr, i32* offset_out = nullptr) const
  {
    f32 u = rng.uniform();
    i32 n = func.size();

    // find i such that cdf[i] <= u < cdf[i+1]
    auto it = std::ranges::upper_bound(cdf, u); // The std::upper_bound is a binary search algorithm
    i32 offset = static_cast<i32>(std::distance(cdf.begin(), it)) - 1;
    offset = std::clamp(offset, 0, n - 1); // Clamp offset to prevent out-of-bounds access on cdf[offset + 1]

    if(pdf_out)
    {
      *pdf_out = 0.f;
      if(func_int > 0.f) // Prevent division by zero if func_int is 0
        *pdf_out = func[offset] / func_int;
    }
    if(offset_out)
      *offset_out = offset;

    f32 cdf_lower = cdf[offset];
    f32 cdf_upper = cdf[offset + 1];

    f32 du = 0.f;
    if (cdf_upper > cdf_lower)
      du = (u - cdf_lower) / (cdf_upper - cdf_lower);

    f32 delta_x = (max - min) / static_cast<f32>(n);
    f32 x_lower = min + static_cast<f32>(offset) * delta_x;
    f32 x_upper = min + static_cast<f32>(offset + 1) * delta_x;
    return std::lerp(x_lower, x_upper, du);
  }

  // PiecewiseConstant1D provides an inversion method that takes a point x in the range [min,max] and returns the [0,1) sample
  // value that maps to it. As before, this is a matter of evaluating the CDF P(x) at the given position.
  std::optional<f32> invert(f32 x) const
  {
    // Reject values outside the defined domain
    if (x < min || x > max) return std::nullopt;

    i32 n = static_cast<i32>(func.size());

    // Compute the continuous index 'c' in the range [0, n]
    f32 c = (x - min) / (max - min) * static_cast<f32>(n);

    // Clamp the discrete offset to valid array bounds [0, n - 1]
    i32 offset = std::clamp(static_cast<i32>(c), 0, n - 1);
    f32 delta = c - static_cast<f32>(offset);

    // Linearly interpolate the CDF value
    return std::lerp(cdf[offset], cdf[offset + 1], delta);
  }

  f32 pdf(f32 x) const
  {
    if(x < min || x > max)
      return 0.f;

    if(func_int == 0.f)
      return 1.f / (max - min); // uniform fallback

    i32 n = func.size();

    // map x to the interval index in the output domain
    i32 offset = std::clamp(static_cast<i32>((x - min) / (max - min) * n), 0, n - 1);
    return func[offset] / func_int;
  }

  f32 integral() const { return func_int; }

  std::vector<f32> func;  // n values, the constant per interval
  std::vector<f32> cdf;   // n+1 values, the cumulative distribution function
  f32 min, max;           // domain; for ImageInfiniteLight: (0, 1)
  f32 func_int;           // integral of f on [min, max] = sum(func) * (max - min) / n
};

export module render:mis;

import core;
import std;

export f32 balance_heuristic(i32 n_a, f32 pdf_a, i32 n_b, f32 pdf_b)
{
  // The balance heuristic is a common and robust choice of MIS weights:
  //    w_i (x) = (n_i p_i (x))/(sum_j n_j p_j (x))
  //
  // For example, with two strategies, this become:
  //    w_a (x) = (n_a p_a(x))/(n_a p_a(x) + n_b p_b(x))
  //    w_b (x) = (n_b p_b(x))/(n_a p_a(x) + n_b p_b(x))
  f32 a = n_a * pdf_a;
  f32 b = n_b * pdf_b;
  f32 sum = a + b;
  if(sum == 0.f)
    return 0.f;

  return a / sum;
}

export f32 power_heuristic(i32 n_a, f32 pdf_a, i32 n_b, f32 pdf_b)
{
  // An even more effective solution is the Power Heuristic approach (PBRT uses beta=2)
  //    w_i (x) = ((n_i p_i (x))^2)/(sum_j (n_j p_j (x))^2)
  f32 a = n_a * pdf_a;
  f32 b = n_b * pdf_b;
  f32 sum = a*a + b*b;
  if(sum == 0.f)
    return 0.f;

  return (a*a) / sum;
}

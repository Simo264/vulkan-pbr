# vulkan-pbr

A physically based renderer written in C++23 (with modules), following
[*Physically Based Rendering: From Theory to Implementation*](https://pbr-book.org/) (4th edition).
It is currently a CPU path tracer; a Vulkan/GPU backend is planned.

## Features

### Geometry

- Sphere, Disk

### Materials

- Diffuse.
- Conductor and Dielectric, each with smooth and rough variants.
- Rough variants use a microfacet model (Trowbridge-Reitz / GGX with visible-normal sampling).

### Light Sources

- `PointLight`: delta light.
- `DiffuseAreaLight`: emissive geometric light (one-sided, diffuse emission).

### Environment Lighting

- `UniformInfiniteLight`: constant radiance in every direction.
- `ImageInfiniteLight`: HDR environment map with importance sampling.
  The map must be **square and use the equal-area octahedral layout**, as in pbrt.
  Equirectangular images need to be converted first.

### Multiple importance sampling

- Each emitter (area light, environment) forms its own MIS pair with BSDF sampling.
- Light-sampled directions are weighted with the BSDF PDF at that direction.
- BSDF rays that hit the area light or escape to the environment are weighted with the corresponding light PDF.
- Delta lights and specular bounces use weight 1.
- Balance and power heuristics.

## Current limitations

- One area light plus one environment light (no light sampler yet).
- RGB rendering, not spectral.
- Linear scene traversal, no acceleration structure yet.
- CPU only.

### Multiple Importance Sampling (MIS)

- Light sampling and BSDF sampling are combined using the balance heuristic.
- Area-light direct illumination uses the area-light PDF and the BSDF PDF.
- Environment direct illumination uses the environment PDF and the BSDF PDF.
- BSDF rays that hit an area light or escape to the environment receive the corresponding complementary MIS weight.

## Requirements

- A C++23 compiler with module support (e.g. GCC 14+)
- CMake 3.28+ and Ninja
- Vulkan SDK

## Building with GCC

```bash
cmake --preset gcc-debug
cmake --build --preset gcc-debug
./build/gcc-debug/vulkan-pbr
```

## Building with Clang

```bash
cmake --preset clang-debug
cmake --build --preset clang-debug
./build/clang-debug/vulkan-pbr
```

## Roadmap

**Geometry and performance**
- [ ] Triangle meshes
- [ ] BVH
- [ ] Rendering on GPU with Vulkan (book chapter 15)

**Materials and texturing**
- [ ] Texturing
- [ ] Normal maps
- [ ] Bump maps
- [ ] Mix material

**Lights and sampling**
- [ ] Light sampling, multiple lights (section 12.6)

**Light transport**
- [ ] Surface reflection integrators (chapter 13)
- [ ] Volume scattering (chapter 11)
- [ ] Volume rendering (chapter 14)


## Gallery

<details>
<summary>Show screenshots</summary>

**Materials preview**
![materials_preview](figures/materials_preview.png)

**Single diffuse area light (disk)**
![disk_area_light](figures/disk_area_light.png)

**Single diffuse area light (sphere)**
![sphere_area_light](figures/sphere_area_light.png)

**Environment map and diffuse area light (disk)**
![environment_map](figures/environment_map.png)
</details>

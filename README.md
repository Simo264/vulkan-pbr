# vulkan-pbr

A physically based renderer written in C++23 (with modules), following
[*Physically Based Rendering: From Theory to Implementation*](https://pbr-book.org/) (4th edition).
It is currently a CPU path tracer; a Vulkan/GPU backend is planned.

## Features

### Geometry

- Sphere, Disk, Quad, Plane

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

### Multiple Importance Sampling (MIS)

- Light sampling and BSDF sampling are combined using the balance heuristic.
- Area-light direct illumination uses the area-light PDF and the BSDF PDF.
- Environment direct illumination uses the environment PDF and the BSDF PDF.
- BSDF rays that hit an area light or escape to the environment receive the corresponding complementary MIS weight.

### Textures

- Texture mapping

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

- [ ] Texture Filtering and Antialiasing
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

**Disk (Diffuse) Area Light**
![disk_light](figures/disk_light.png)

**Spherical (Diffuse) Area Light**
![spherical_light](figures/spherical_light.png)

**Quad (Diffuse) Area Light**
![quad_light](figures/quad_light.png)

**Environment Map**
![environment_map](figures/environment_map.png)

**Environment Map + Area Light**
![environment_area_light](figures/environment_area_light.png)
</details>

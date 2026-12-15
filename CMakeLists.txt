cmake_minimum_required(VERSION 4.0)

project(vulkan-pbr VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# -------------------------------
#       Core module
# -------------------------------
add_library(core_module)
target_sources(core_module PUBLIC FILE_SET CXX_MODULES FILES
  src/core/types.cppm
  src/core/color.cppm
  src/core/ray.cppm

  src/core/math/math.cppm
  src/core/math/utils.cppm
  src/core/math/random.cppm
  src/core/math/vector.cppm
  src/core/math/point.cppm
  src/core/math/matrix.cppm
  src/core/math/transform.cppm
  src/core/math/frame.cppm

  src/core/core.cppm
)

# -------------------------------
#       Image module (LDR/HDR + stb I/O)
# -------------------------------
add_library(image_module)
target_sources(image_module PUBLIC FILE_SET CXX_MODULES FILES src/image/image.cppm)
target_link_libraries(image_module PUBLIC core_module)
target_include_directories(image_module PRIVATE external/stb)

# -------------------------------
#       Camera module
# -------------------------------
add_library(camera_module)
target_sources(camera_module PUBLIC FILE_SET CXX_MODULES FILES
  src/camera/camera.cppm
  src/camera/film.cppm
)
target_link_libraries(camera_module PUBLIC core_module)

# -------------------------------
#       Sampling module
# -------------------------------
add_library(sampling_module)
target_sources(sampling_module PUBLIC FILE_SET CXX_MODULES FILES
  src/sampling/sampling.cppm
  src/sampling/piecewise_constant1d.cppm
  src/sampling/piecewise_constant2d.cppm
)
target_link_libraries(sampling_module PUBLIC core_module)

# -------------------------------
#       BSDF module
# -------------------------------
add_library(bsdf_module)
target_sources(bsdf_module PUBLIC FILE_SET CXX_MODULES FILES
  src/bsdf/bsdf.cppm
  src/bsdf/fresnel.cppm
  src/bsdf/trowbridge_reitz.cppm
)
target_link_libraries(bsdf_module PUBLIC core_module sampling_module)

# -------------------------------
#       Materials module
# -------------------------------
add_library(material_module)
target_sources(material_module PUBLIC FILE_SET CXX_MODULES FILES
  src/material/material.cppm
  src/material/diffuse.cppm
  src/material/conductor.cppm
  src/material/dielectric.cppm
)
target_link_libraries(material_module PUBLIC core_module bsdf_module image_module)

# -------------------------------
#       Primitives module
# -------------------------------
add_library(primitive_module)
target_sources(primitive_module PUBLIC FILE_SET CXX_MODULES FILES
  src/primitive/primitive.cppm
  src/primitive/primitive_sample.cppm
  src/primitive/hit_record.cppm
  src/primitive/surface.cppm
  src/primitive/disk.cppm
  src/primitive/sphere.cppm
  #src/primitive/plane.cppm
  #src/primitive/cube.cppm
)
target_link_libraries(primitive_module PUBLIC
  core_module
  material_module
  sampling_module
)

# -------------------------------
#       Light_Source module
# -------------------------------
add_library(lightsource_module)
target_sources(lightsource_module PUBLIC FILE_SET CXX_MODULES FILES
  src/light_source/light_source.cppm
  src/light_source/light_sample.cppm
  src/light_source/point_light.cppm
  src/light_source/diffuse_area_light.cppm
  src/light_source/uniform_infinite_light.cppm
  src/light_source/image_infinite_light.cppm
)
target_link_libraries(lightsource_module PUBLIC
  core_module
  primitive_module
  image_module
)

# -------------------------------
#       Scene module
# -------------------------------
add_library(scene_module)
target_sources(scene_module PUBLIC FILE_SET CXX_MODULES FILES src/scene/scene.cppm)
target_link_libraries(scene_module PUBLIC
  core_module
  primitive_module
  lightsource_module
)

# -------------------------------
#       Integrator module
# -------------------------------
add_library(integrator_module)
target_sources(integrator_module PUBLIC FILE_SET CXX_MODULES FILES
  src/integrator/integrator.cppm
  src/integrator/mis.cppm
)
target_link_libraries(integrator_module PUBLIC
  core_module
  scene_module
  primitive_module
  lightsource_module
  bsdf_module
)


# -------------------------------
#       Render module
# -------------------------------
add_library(render_module)
target_sources(render_module PUBLIC FILE_SET CXX_MODULES FILES src/render/render.cppm)
target_link_libraries(render_module PUBLIC
  core_module
  camera_module
  scene_module
  integrator_module
  image_module
)

# -------------------------------
#       executable file
# -------------------------------
add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE
  core_module
  camera_module
  primitive_module
  lightsource_module
  scene_module
  render_module
  image_module
  material_module
  render_module
)

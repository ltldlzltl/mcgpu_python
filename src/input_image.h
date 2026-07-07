/*
 * @Author: Tianling Lyu
 * @Date: 2026-07-02 09:11:57
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-07-02 09:13:03
 * @FilePath: /mcgpu_python/src/input_image.h
 */
#ifndef MCGPU2_INPUT_IMAGE_H_
#define MCGPU2_INPUT_IMAGE_H_

#include <cstdio>

/**
 * @brief Structure to hold input image data, including material and density
 * matrices, dimensions, and voxel sizes.
 *
 */
struct InputImage {
  float *material; // pointer to python material matrix
  float *density;  // pointer to python density matrix
  int nx, ny, nz;
  float dx, dy, dz;

  InputImage()
      : material(nullptr), density(nullptr), nx(0), ny(0), nz(0), dx(0.0f),
        dy(0.0f), dz(0.0f) {}
  ~InputImage() { clear(); }

  void allocate(int r_nx, int r_ny, int r_nz, float r_dx, float r_dy,
                float r_dz) {
    nx = r_nx;
    ny = r_ny;
    nz = r_nz;
    dx = r_dx;
    dy = r_dy;
    dz = r_dz;
  }

  void clear() {
    nx = 0;
    ny = 0;
    nz = 0;
    dx = 0.0f;
    dy = 0.0f;
    dz = 0.0f;
  }

  void print() const {
    printf("InputImage:\n");
    printf("  Dimensions: %d x %d x %d\n", nx, ny, nz);
    printf("  Voxel sizes: dx = %.3f, dy = %.3f, dz = %.3f\n", dx, dy, dz);
    for (int i = 0; i < nx * ny * nz; ++i) {
      printf("  Voxel %d: Material = %.3f, Density = %.3f\n", i, material[i],
             density[i]);
    }
  }
};

#endif // MCGPU2_INPUT_IMAGE_H_
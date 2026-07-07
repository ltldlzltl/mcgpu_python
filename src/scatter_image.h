/*
 * @Author: Tianling Lyu
 * @Date: 2026-06-29 15:55:08
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-07-02 10:19:50
 * @FilePath: /mcgpu_python/src/scatter_image.h
 */
/*
 * @Author: Tianling Lyu
 * @Date: 2026-06-29 15:55:08
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-06-29 15:58:11
 * @FilePath: /mcgpu_python/src/scatter_image.h
 */
#ifndef MCGPU2_SCATTER_IMAGE_H_
#define MCGPU2_SCATTER_IMAGE_H_

#include "common_defines.h"

struct ScatterImage {
  float *noScatter;
  float *compton;
  float *rayleigh;
  float *multiscatter;
  int nx, ny, nz;

  ScatterImage()
      : nx(0), ny(0), nz(0), noScatter(nullptr), compton(nullptr),
        rayleigh(nullptr), multiscatter(nullptr) {}
  ~ScatterImage() { clear(); }

  void allocate(int r_nx, int r_ny, int r_nz = 1) {
    clear();
    nx = r_nx;
    ny = r_ny;
    nz = r_nz;
    CHECK_AND_DELETE(noScatter);
    CHECK_AND_DELETE(compton);
    CHECK_AND_DELETE(rayleigh);
    CHECK_AND_DELETE(multiscatter);
    noScatter = new float[nx * ny * r_nz];
    compton = new float[nx * ny * r_nz];
    rayleigh = new float[nx * ny * r_nz];
    multiscatter = new float[nx * ny * r_nz];
    return;
  }

  void clear() {
    nx = 0;
    ny = 0;
    nz = 0;
    CHECK_AND_DELETE(noScatter);
    CHECK_AND_DELETE(compton);
    CHECK_AND_DELETE(rayleigh);
    CHECK_AND_DELETE(multiscatter);
  }
};

#endif // MCGPU2_SCATTER_IMAGE_H_
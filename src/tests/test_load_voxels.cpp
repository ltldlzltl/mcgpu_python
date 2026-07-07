/*
 * @Author: Tianling Lyu
 * @Date: 2026-06-29 20:26:00
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-06-29 20:36:46
 * @FilePath: /mcgpu_python/src/test_load_voxels.cpp
 */
#include "file_io.h"

int main() {
  // old load voxels
  const char *fname = "../../data_test/column_15cm.vox";
  float density_max[MAX_MATERIALS] = {0};
  struct voxel_struct voxel_data;
  float2 *voxel_mat_dens = nullptr;
  unsigned int voxel_mat_dens_bytes = 0;
  short int dose_ROI_x_max = -1;
  short int dose_ROI_y_max = -1;
  short int dose_ROI_z_max = -1;
  try {
    load_voxels(const_cast<char *>(fname), density_max, &voxel_data,
                &voxel_mat_dens, &voxel_mat_dens_bytes, &dose_ROI_x_max,
                &dose_ROI_y_max, &dose_ROI_z_max);
  } catch (const std::exception &e) {
    CHECK_AND_DELETE(voxel_mat_dens);
    std::cerr << "Error loading voxels: " << e.what() << std::endl;
    return 1;
  }

  // new load voxel data
  const char *material_file = "../../data_test/column_15cm_material.raw";
  const char *density_file = "../../data_test/column_15cm_density.raw";
  int Nvox = voxel_data.num_voxels.x * voxel_data.num_voxels.y *
             voxel_data.num_voxels.z;
  std::ifstream material_ifs(material_file, std::ios::in | std::ios::binary);
  if (!material_ifs) {
    std::cerr << "Failed to open material file: " << material_file << std::endl;
    CHECK_AND_DELETE(voxel_mat_dens);
    return 1;
  }
  float *material = new float[Nvox];
  material_ifs.read(reinterpret_cast<char *>(material), Nvox * sizeof(float));
  material_ifs.close();
  std::ifstream density_ifs(density_file, std::ios::in | std::ios::binary);
  if (!density_ifs) {
    std::cerr << "Failed to open density file: " << density_file << std::endl;
    CHECK_AND_DELETE(voxel_mat_dens);
    delete[] material;
    return 1;
  }
  float *density = new float[Nvox];
  density_ifs.read(reinterpret_cast<char *>(density), Nvox * sizeof(float));
  density_ifs.close();

  int nx = voxel_data.num_voxels.x;
  int ny = voxel_data.num_voxels.y;
  int nz = voxel_data.num_voxels.z;
  float dx = 0.1f;
  float dy = 0.1f;
  float dz = 0.1f;
  float density_max_new[MAX_MATERIALS] = {0};
  struct voxel_struct voxel_data_new;
  float2 *voxel_mat_dens_new = nullptr;
  unsigned int voxel_mat_dens_bytes_new = 0;
  short int dose_ROI_x_max_new = -1;
  short int dose_ROI_y_max_new = -1;
  short int dose_ROI_z_max_new = -1;
  try {
    load_voxel_data(material, density, nx, ny, nz, dx, dy, dz, density_max_new,
                    &voxel_data_new, &voxel_mat_dens_new,
                    &voxel_mat_dens_bytes_new, &dose_ROI_x_max_new,
                    &dose_ROI_y_max_new, &dose_ROI_z_max_new);
  } catch (const std::exception &e) {
    CHECK_AND_DELETE(voxel_mat_dens);
    CHECK_AND_DELETE(voxel_mat_dens_new);
    delete[] material;
    delete[] density;
    std::cerr << "Error loading voxel data: " << e.what() << std::endl;
    return 1;
  }

  // Compare the results
  bool success = true;
  if (voxel_data.num_voxels.x != voxel_data_new.num_voxels.x ||
      voxel_data.num_voxels.y != voxel_data_new.num_voxels.y ||
      voxel_data.num_voxels.z != voxel_data_new.num_voxels.z) {
    std::cerr << "Voxel dimensions do not match!" << std::endl;
    success = false;
  }
  for (int i = 0; i < MAX_MATERIALS; ++i) {
    if (density_max[i] != density_max_new[i]) {
      std::cerr << "Density max for material " << i << " does not match!"
                << std::endl;
      success = false;
    }
  }
  if (voxel_mat_dens_bytes != voxel_mat_dens_bytes_new) {
    std::cerr << "Voxel material density bytes do not match!" << std::endl;
    success = false;
  }
  if (dose_ROI_x_max != dose_ROI_x_max_new ||
      dose_ROI_y_max != dose_ROI_y_max_new ||
      dose_ROI_z_max != dose_ROI_z_max_new) {
    std::cerr << "Dose ROI max values do not match!" << std::endl;
    success = false;
  }
  for (unsigned int i = 0; i < voxel_mat_dens_bytes / sizeof(float2); ++i) {
    if (voxel_mat_dens[i].x != voxel_mat_dens_new[i].x ||
        voxel_mat_dens[i].y != voxel_mat_dens_new[i].y) {
      std::cerr << "Voxel material density data at index " << i
                << " does not match!" << std::endl;
      success = false;
      break;
    }
  }
  if (success) {
    std::cout << "All tests passed!" << std::endl;
  }

  CHECK_AND_DELETE(voxel_mat_dens);
  CHECK_AND_DELETE(voxel_mat_dens_new);
  delete[] material;
  delete[] density;
}
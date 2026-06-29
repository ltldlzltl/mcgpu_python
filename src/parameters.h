/*
 * @Author: Tianling Lyu
 * @Date: 2026-06-29 14:01:31
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-06-29 14:06:41
 * @FilePath: /mcgpu_python/src/parameters.h
 */
#ifndef MCGPU2_PARAMETERS_H_
#define MCGPU2_PARAMETERS_H_

#include "common_defines.h"

struct ParamStruct {
  unsigned long long int total_histories;
  int seed_input;
  int gpu_id;
  int num_threads_per_block;
  int histories_per_thread;
  detector_struct detector_data[MAX_NUM_PROJECTIONS];
  unsigned long long int *image;
  int image_bytes;
  source_struct source_data[MAX_NUM_PROJECTIONS];
  source_energy_struct source_energy_data;
  char file_name_voxels[250];
  char file_name_materials[MAX_MATERIALS][250];
  char file_name_output[250];
  int output_proj_type;
  char file_name_espc[250];
  int num_projections;
  double D_angle;
  double angularROI_0;
  double angularROI_1;
  double initial_angle;
  ulonglong2 *voxels_Edep;
  int voxels_Edep_bytes;
  char file_dose_output[250];
  short dose_ROI_x_min;
  short dose_ROI_x_max;
  short dose_ROI_y_min;
  short dose_ROI_y_max;
  short dose_ROI_z_min;
  short dose_ROI_z_max;
  double SRotAxisD;
  double vertical_translation_per_projection;
  int flag_material_dose;

  ParamStruct()
      : total_histories(0), seed_input(0), gpu_id(0), num_threads_per_block(0),
        histories_per_thread(0), image(nullptr), image_bytes(0),
        num_projections(0), D_angle(-1.0), angularROI_0(0.0), angularROI_1(0.0),
        initial_angle(0.0), voxels_Edep(nullptr), voxels_Edep_bytes(0),
        dose_ROI_x_min(-1), dose_ROI_x_max(-1), dose_ROI_y_min(-1),
        dose_ROI_y_max(-1), dose_ROI_z_min(-1), dose_ROI_z_max(-1),
        SRotAxisD(-1.0), vertical_translation_per_projection(0.0),
        flag_material_dose(0) {
    memset(file_name_voxels, 0, sizeof(file_name_voxels));
    memset(file_name_output, 0, sizeof(file_name_output));
    memset(file_name_espc, 0, sizeof(file_name_espc));
    memset(file_dose_output, 0, sizeof(file_dose_output));
    for (size_t i = 0; i < MAX_MATERIALS; ++i) {
      memset(file_name_materials[i], 0, sizeof(file_name_materials[i]));
    }
  }

  void clear() {
    CHECK_AND_DELETE(image);
    CHECK_AND_DELETE(voxels_Edep);
  }

  ParamStruct(const ParamStruct &) = delete;
  ParamStruct &operator=(const ParamStruct &) = delete;
  ~ParamStruct() { clear(); }
};

#endif
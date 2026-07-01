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
  int image_bytes;
  source_struct source_data[MAX_NUM_PROJECTIONS];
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
        histories_per_thread(0), image_bytes(0), num_projections(0),
        D_angle(-1.0), angularROI_0(0.0), angularROI_1(0.0), initial_angle(0.0),
        voxels_Edep_bytes(0), dose_ROI_x_min(-1), dose_ROI_x_max(-1),
        dose_ROI_y_min(-1), dose_ROI_y_max(-1), dose_ROI_z_min(-1),
        dose_ROI_z_max(-1), SRotAxisD(-1.0),
        vertical_translation_per_projection(0.0), flag_material_dose(0) {
    memset(file_name_voxels, 0, sizeof(file_name_voxels));
    memset(file_name_output, 0, sizeof(file_name_output));
    memset(file_name_espc, 0, sizeof(file_name_espc));
    memset(file_dose_output, 0, sizeof(file_dose_output));
    for (size_t i = 0; i < MAX_MATERIALS; ++i) {
      memset(file_name_materials[i], 0, sizeof(file_name_materials[i]));
    }
  }

  void clear() {}

  ParamStruct(const ParamStruct &) = delete;
  ParamStruct &operator=(const ParamStruct &param) {
    if (this != &param) {
      total_histories = param.total_histories;
      seed_input = param.seed_input;
      gpu_id = param.gpu_id;
      num_threads_per_block = param.num_threads_per_block;
      histories_per_thread = param.histories_per_thread;
      image_bytes = param.image_bytes;
      num_projections = param.num_projections;
      D_angle = param.D_angle;
      angularROI_0 = param.angularROI_0;
      angularROI_1 = param.angularROI_1;
      initial_angle = param.initial_angle;
      voxels_Edep_bytes = param.voxels_Edep_bytes;
      dose_ROI_x_min = param.dose_ROI_x_min;
      dose_ROI_x_max = param.dose_ROI_x_max;
      dose_ROI_y_min = param.dose_ROI_y_min;
      dose_ROI_y_max = param.dose_ROI_y_max;
      dose_ROI_z_min = param.dose_ROI_z_min;
      dose_ROI_z_max = param.dose_ROI_z_max;
      SRotAxisD = param.SRotAxisD;
      vertical_translation_per_projection =
          param.vertical_translation_per_projection;
      flag_material_dose = param.flag_material_dose;

      memcpy(detector_data, param.detector_data, sizeof(detector_data));
      memcpy(source_data, param.source_data, sizeof(source_data));
      memcpy(file_name_voxels, param.file_name_voxels,
             sizeof(file_name_voxels));
      memcpy(file_name_output, param.file_name_output,
             sizeof(file_name_output));
      memcpy(file_name_espc, param.file_name_espc, sizeof(file_name_espc));
      memcpy(file_dose_output, param.file_dose_output,
             sizeof(file_dose_output));
      for (size_t i = 0; i < MAX_MATERIALS; ++i) {
        memcpy(file_name_materials[i], param.file_name_materials[i],
               sizeof(file_name_materials[i]));
      }
    }
    return *this;
  }
  ~ParamStruct() { clear(); }

  void print() const {
    printf("total_histories: %llu\n", total_histories);
    printf("seed_input: %d\n", seed_input);
    printf("gpu_id: %d\n", gpu_id);
    printf("num_threads_per_block: %d\n", num_threads_per_block);
    printf("histories_per_thread: %d\n", histories_per_thread);
    printf("image_bytes: %d\n", image_bytes);
    printf("num_projections: %d\n", num_projections);
    printf("D_angle: %f\n", D_angle);
    printf("angularROI_0: %f\n", angularROI_0);
    printf("angularROI_1: %f\n", angularROI_1);
    printf("initial_angle: %f\n", initial_angle);
    printf("voxels_Edep_bytes: %d\n", voxels_Edep_bytes);
    printf("dose_ROI_x_min: %d\n", dose_ROI_x_min);
    printf("dose_ROI_x_max: %d\n", dose_ROI_x_max);
    printf("dose_ROI_y_min: %d\n", dose_ROI_y_min);
    printf("dose_ROI_y_max: %d\n", dose_ROI_y_max);
    printf("dose_ROI_z_min: %d\n", dose_ROI_z_min);
    printf("dose_ROI_z_max: %d\n", dose_ROI_z_max);
    printf("SRotAxisD: %f\n", SRotAxisD);
    printf("vertical_translation_per_projection: %f\n",
           vertical_translation_per_projection);
    printf("flag_material_dose: %d\n", flag_material_dose);

    for (size_t i = 0; i < MAX_MATERIALS; ++i) {
      printf("file_name_materials[%zu]: %s\n", i, file_name_materials[i]);
    }
    printf("file_name_voxels: %s\n", file_name_voxels);
    printf("file_name_output: %s\n", file_name_output);
    printf("file_name_espc: %s\n", file_name_espc);
    printf("file_dose_output: %s\n", file_dose_output);
  }
};

#endif
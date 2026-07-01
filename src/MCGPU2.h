/*
 * @Author: Tianling Lyu
 * @Date: 2025-01-23 00:38:22
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-06-29 14:12:03
 * @FilePath: /mcgpu_python/src/MCGPU2.h
 */

#pragma comment(linker, "/STACK:102400000,102400000")

#ifndef MCGPU2_H_
#define MCGPU2_H_

#include "common_defines.h"
#include "parameters.h"
#include "scatter_image.h"

class DLL_EXPORT MCGPU {
public:
  // Ctor and Dtor
  MCGPU();
  ~MCGPU();
  // utility functions
  void initialize(const char *filename);
  void initialize_from_params(const ParamStruct &params_in);
  void load_input(const float *material, const float *density, const int nx,
                  const int ny, const int nz, const float dx, const float dy,
                  const float dz);
  void run(ScatterImage &output);
  void clear();
  int get_output_size() const {
    return params.num_projections * params.detector_data[0].total_num_pixels;
  }

private:
  //// *** HOST FUNCTIONS *** ////
  void set_CT_trajectory(int num_projections, double D_angle,
                         double angularROI_0, double angularROI_1,
                         double SRotAxisD, source_struct *source_data,
                         detector_struct *detector_data,
                         double vertical_translation_per_projection);
  void init_energy_spectrum(char *file_name_espc,
                            source_energy_struct *source_energy_data,
                            float *mean_energy_spectrum);
  void update_seed_PRNG(int batch_number, unsigned long long total_histories,
                        int *seed);
  void IRND0(float *W, float *F, short int *K, int N);
  void _track_particles(dim3 block, dim3 thread, int num_p);

  // print functions
  void _print_init();
  void _print_read();
  void _print_allocated();
  bool _check_consistent();
  void _print_mc_start(time_t clock_start);
  bool _check_angle(double current_angle, int num_p);
  void _print_finish(clock_t clock_start_beginning,
                     double time_total_MC_simulation);
  void _check_block(int &total_threads, int &total_threads_blocks);

  // *** Declare the arrays and structures that will contain the simulation
  // data:
  voxel_struct voxel_data; // Define the geometric constants of the voxel file
  source_energy_struct source_energy_data; // Define the source energy spectrum
  linear_interp mfp_table_data;   // Constant data for the linear interpolation
  compton_struct compton_table;   // Structure containing Compton sampling data
                                  // (to be copied to CONSTANT memory)
  rayleigh_struct rayleigh_table; // Structure containing Rayleigh sampling data
                                  // (to be copied to CONSTANT memory)
  unsigned long long *image;
  int voxels_Edep_bytes;
  ulonglong2 *voxels_Edep;
  // -- Declare the pointers to the device global memory, when using the GPU:
  float2 *voxel_mat_dens_device, *mfp_Woodcock_table_device;
  float3 *mfp_table_a_device, *mfp_table_b_device;
  unsigned long long *image_device;
  rayleigh_struct *rayleigh_table_device;
  compton_struct *compton_table_device;
  ulonglong2 *voxels_Edep_device;
  detector_struct *detector_data_device;
  source_struct *source_data_device;
  ulonglong2 *materials_dose_device; // !!tally_materials_dose!!

  float2 *voxel_mat_dens; // Poiter where voxels array will be allocated
  unsigned int
      voxel_mat_dens_bytes; // Size (in bytes) of the voxels array (using
                            // unsigned int to allocate up to 4.2GBytes)
  float density_max[MAX_MATERIALS];
  float density_nominal[MAX_MATERIALS];

  ParamStruct params; // Structure containing the simulation parameters
  int mfp_table_bytes, mfp_Woodcock_table_bytes; // Size of the table arrays
  float2 *mfp_Woodcock_table; // Linear interpolation data for the Woodcock mean
                              // free path [cm]
  float3 *mfp_table_a,
      *mfp_table_b; // Linear interpolation data for 3 different
                    // interactions:(1) inverse total mean free path (divided by
                    // density, cm^2/g) (2) inverse Compton mean free path
                    // (divided by density, cm^2/g) (3) inverse Rayleigh mean
                    // free path (divided by density, cm^2/g)

  ulonglong2 materials_dose[MAX_MATERIALS]; // Array for tally_materials_dose.

  float mean_energy_spectrum;
}; // class MCGPU

#endif
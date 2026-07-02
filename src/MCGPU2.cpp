/*
 * @Author: Tianling Lyu
 * @Date: 2022-09-06 10:03:40
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2022-09-06 17:27:10
 * @FilePath: \mcgpu_python\src\MCGPU2.cpp
 */
#include "MCGPU2.h"

#include "file_io.h"
#include "gpu_functions.h"

#include <stdexcept>

MCGPU::MCGPU()
    : image(nullptr), voxels_Edep(nullptr), voxel_mat_dens(nullptr),
      voxel_mat_dens_bytes(0), mfp_table_bytes(-1),
      mfp_Woodcock_table_bytes(-1), mfp_table_a(nullptr), mfp_table_b(nullptr),
      mfp_Woodcock_table(nullptr), params(), mean_energy_spectrum(0.0) {
  // -- Declare the pointers to the device global memory, when using the GPU:
  voxel_mat_dens_device = NULL;
  mfp_Woodcock_table_device = NULL;
  mfp_table_a_device = NULL;
  mfp_table_b_device = NULL;
  image_device = NULL;
  rayleigh_table_device = NULL;
  compton_table_device = NULL;
  voxels_Edep_device = NULL;
  detector_data_device = NULL;
  source_data_device = NULL;
  materials_dose_device = NULL; // !!tally_materials_dose!!
  for (size_t kk = 0; kk < MAX_MATERIALS; kk++) {
    materials_dose[kk].x = 0; // Initializing data !!tally_materials_dose!!
    materials_dose[kk].y = 0;
    density_nominal[kk] = -1.0f;
  }
}

MCGPU::~MCGPU() { clear(); }

void MCGPU::initialize(const char *filename) {
  // cleanup params and pointers
  this->clear();
  for (size_t kk = 0; kk < MAX_MATERIALS; kk++) {
    materials_dose[kk].x = 0; // Initializing data !!tally_materials_dose!!
    materials_dose[kk].y = 0;
    density_nominal[kk] = -1.0f;
  }
  _print_init();

  // *** Read the input file given in the command line and return the
  // significant data:
  read_input(filename, params);
  // *** Allocate array for the 4 detected images (non-scattered, Compton,
  // Rayleigh, multiple-scatter):
  int pixels_per_image = params.detector_data[0].num_pixels.x *
                         params.detector_data[0].num_pixels.y;
  params.image_bytes = 4 * pixels_per_image * sizeof(unsigned long long int);
  (image) = (unsigned long long int *)malloc(params.image_bytes);
  if (image == NULL) {
    printf("\n\n   !!malloc ERROR!! Not enough memory to allocate %d pixels "
           "for the 4 scatter images (%f Mbytes)!!\n\n",
           pixels_per_image, params.image_bytes / (1024.f * 1024.f));
    throw std::runtime_error(
        "Not enough memory to allocate array for 4 scatter images.");
  } else {
    printf("       Array for 4 scatter images correctly allocated (%d pixels, "
           "%f Mbytes)\n",
           pixels_per_image, params.image_bytes / (1024.f * 1024.f));
  }

  // *** Allocate dose and dose^2 array if tally active:
  int num_voxels_ROI =
      ((int)(params.dose_ROI_x_max - params.dose_ROI_x_min + 1)) *
      ((int)(params.dose_ROI_y_max - params.dose_ROI_y_min + 1)) *
      ((int)(params.dose_ROI_z_max - params.dose_ROI_z_min + 1));
  if ((params.dose_ROI_x_max) > -1) {
    voxels_Edep_bytes = num_voxels_ROI * sizeof(ulonglong2);
    (voxels_Edep) = (ulonglong2 *)malloc(voxels_Edep_bytes);
    if (voxels_Edep == NULL) {
      printf("\n\n   !!malloc ERROR!! Not enough memory to allocate %d voxels "
             "for the deposited dose (and uncertainty) array (%f Mbytes)!!\n\n",
             num_voxels_ROI, voxels_Edep_bytes / (1024.f * 1024.f));
      throw std::runtime_error(
          "Not enough memory to allocate array for deposited dose.");
    } else {
      printf("       Array for the deposited dose ROI (and uncertainty) "
             "correctly allocated (%d voxels, %f Mbytes)\n",
             num_voxels_ROI, voxels_Edep_bytes / (1024.f * 1024.f));
    }
  } else {
    (voxels_Edep) = nullptr;
  }

  // *** Initialize the voxel dose to 0 in the CPU. Not necessary for the CUDA
  // code if dose matrix init. in the GPU global memory using a GPU kernel, but
  // needed if using cudaMemcpy.
  if ((params.dose_ROI_x_max) > -1) {
    memset(voxels_Edep, 0,
           voxels_Edep_bytes); // Init memory space to 0.
  }

  // *** Read the energy spectrum and initialize its sampling with the Walker
  // aliasing method:
  mean_energy_spectrum = 0.0f;
  init_energy_spectrum(params.file_name_espc, &source_energy_data,
                       &mean_energy_spectrum);

  _print_read();

  // *** Set the detectors and sources for the CT trajectory (if needed, ie, for
  // more than one projection):
  if (params.num_projections != 1) {
    set_CT_trajectory(
        params.num_projections, params.D_angle, params.angularROI_0,
        params.angularROI_1, params.SRotAxisD, params.source_data,
        params.detector_data, params.vertical_translation_per_projection);
  }

  fflush(stdout);
}

void MCGPU::initialize_from_params(const ParamStruct &params_in) {
  // cleanup params and pointers
  this->clear();
  for (size_t kk = 0; kk < MAX_MATERIALS; kk++) {
    materials_dose[kk].x = 0; // Initializing data !!tally_materials_dose!!
    materials_dose[kk].y = 0;
    density_nominal[kk] = -1.0f;
  }
  _print_init();

  this->params = params_in;
  // *** Allocate array for the 4 detected images (non-scattered, Compton,
  // Rayleigh, multiple-scatter):
  int pixels_per_image = params.detector_data[0].num_pixels.x *
                         params.detector_data[0].num_pixels.y;
  params.image_bytes = 4 * pixels_per_image * sizeof(unsigned long long int);
  (image) = (unsigned long long int *)malloc(params.image_bytes);
  if (image == NULL) {
    printf("\n\n   !!malloc ERROR!! Not enough memory to allocate %d pixels "
           "for the 4 scatter images (%f Mbytes)!!\n\n",
           pixels_per_image, params.image_bytes / (1024.f * 1024.f));
    throw std::runtime_error(
        "Not enough memory to allocate array for 4 scatter images.");
  } else {
    printf("       Array for 4 scatter images correctly allocated (%d pixels, "
           "%f Mbytes)\n",
           pixels_per_image, params.image_bytes / (1024.f * 1024.f));
  }

  // *** Allocate dose and dose^2 array if tally active:
  int num_voxels_ROI =
      ((int)(params.dose_ROI_x_max - params.dose_ROI_x_min + 1)) *
      ((int)(params.dose_ROI_y_max - params.dose_ROI_y_min + 1)) *
      ((int)(params.dose_ROI_z_max - params.dose_ROI_z_min + 1));
  if ((params.dose_ROI_x_max) > -1) {
    voxels_Edep_bytes = num_voxels_ROI * sizeof(ulonglong2);
    (voxels_Edep) = (ulonglong2 *)malloc(voxels_Edep_bytes);
    if (voxels_Edep == NULL) {
      printf("\n\n   !!malloc ERROR!! Not enough memory to allocate %d voxels "
             "for the deposited dose (and uncertainty) array (%f Mbytes)!!\n\n",
             num_voxels_ROI, voxels_Edep_bytes / (1024.f * 1024.f));
      throw std::runtime_error(
          "Not enough memory to allocate array for deposited dose.");
    } else {
      printf("       Array for the deposited dose ROI (and uncertainty) "
             "correctly allocated (%d voxels, %f Mbytes)\n",
             num_voxels_ROI, voxels_Edep_bytes / (1024.f * 1024.f));
    }
  } else {
    (voxels_Edep) = nullptr;
  }

  // *** Initialize the voxel dose to 0 in the CPU. Not necessary for the CUDA
  // code if dose matrix init. in the GPU global memory using a GPU kernel, but
  // needed if using cudaMemcpy.
  if ((params.dose_ROI_x_max) > -1) {
    memset(voxels_Edep, 0,
           voxels_Edep_bytes); // Init memory space to 0.
  }

  // *** Read the energy spectrum and initialize its sampling with the Walker
  // aliasing method:
  mean_energy_spectrum = 0.0f;
  init_energy_spectrum(params.file_name_espc, &source_energy_data,
                       &mean_energy_spectrum);

  _print_read();

  // *** Set the detectors and sources for the CT trajectory (if needed, ie, for
  // more than one projection):
  if (params.num_projections != 1) {
    set_CT_trajectory(
        params.num_projections, params.D_angle, params.angularROI_0,
        params.angularROI_1, params.SRotAxisD, params.source_data,
        params.detector_data, params.vertical_translation_per_projection);
  }

  fflush(stdout);
}

void MCGPU::load_input(const InputImage &input_image) {
  // *** Read the voxel data and allocate the density map matrix. Return the
  // maximum density:
  load_voxel_data(
      input_image.material, input_image.density, input_image.nx, input_image.ny,
      input_image.nz, input_image.dx, input_image.dy, input_image.dz,
      density_max, &voxel_data, &voxel_mat_dens, &voxel_mat_dens_bytes,
      &params.dose_ROI_x_max, &params.dose_ROI_y_max, &params.dose_ROI_z_max);
  _print_allocated();

  return;
}

void MCGPU::run(ScatterImage &output) {
  output.allocate(params.detector_data[0].num_pixels.x,
                  params.detector_data[0].num_pixels.y, params.num_projections);
  // -- Start time counter:
  time_t current_time = time(NULL); // Get current time (in seconds)
  clock_t clock_start, clock_end,
      clock_start_beginning; // (requires standard header <time.h>)
  clock_start = clock();
  clock_start_beginning = clock_start;
  clock_t clock_kernel; // Using only cpu timers after CUDA 5.0

  double time_elapsed_MC_loop = 0.0, time_total_MC_simulation = 0.0,
         time_total_MC_init_report = 0.0;

  // *** Read the material mean free paths and set the interaction table in a
  // "linear_interp" structure:
  load_material(params.file_name_materials, density_max, density_nominal,
                &mfp_table_data, &mfp_Woodcock_table, &mfp_Woodcock_table_bytes,
                &mfp_table_a, &mfp_table_b, &mfp_table_bytes, &rayleigh_table,
                &compton_table);

  // -- Check that the input material tables and the x-ray source are
  // consistent:
  if (!_check_consistent())
    throw std::runtime_error(
        "Inconsistent input material tables and x-ray source.");

  // -- Pre-compute the total mass of each material present in the voxel phantom
  // (to be used in "report_materials_dose"):
  double voxel_volume = 1.0 / (((double)voxel_data.inv_voxel_size.x) *
                               ((double)voxel_data.inv_voxel_size.y) *
                               ((double)voxel_data.inv_voxel_size.z));
  double mass_materials[MAX_MATERIALS];
  for (size_t kk = 0; kk < MAX_MATERIALS; kk++)
    mass_materials[kk] = 0.0;
  for (size_t kk = 0; kk < (voxel_data.num_voxels.x * voxel_data.num_voxels.y *
                            voxel_data.num_voxels.z);
       kk++) // For each voxel in the geometry
    mass_materials[((int)voxel_mat_dens[kk].x) - 1] +=
        ((double)voxel_mat_dens[kk].y) *
        voxel_volume; // Add material mass = density*volume

  // *** Initialize the GPU using the NVIDIA CUDA libraries

  // -- Sets the CUDA enabled GPU that will be used in the simulation, and
  // allocate and copies the simulation data in the GPU global and constant
  // memories.
  init_CUDA_device(
      &params.gpu_id, 0, 1, &voxel_data, params.source_data,
      &source_energy_data, params.detector_data,
      &mfp_table_data, /*Variables GPU constant memory*/
      voxel_mat_dens, &voxel_mat_dens_device,
      voxel_mat_dens_bytes, /*Variables GPU global memory*/
      image, &image_device, params.image_bytes, mfp_Woodcock_table,
      &mfp_Woodcock_table_device, mfp_Woodcock_table_bytes, mfp_table_a,
      mfp_table_b, &mfp_table_a_device, &mfp_table_b_device, mfp_table_bytes,
      &rayleigh_table, &rayleigh_table_device, &compton_table,
      &compton_table_device, &detector_data_device, &source_data_device,
      voxels_Edep, &voxels_Edep_device, voxels_Edep_bytes,
      &params.dose_ROI_x_min, &params.dose_ROI_x_max, &params.dose_ROI_y_min,
      &params.dose_ROI_y_max, &params.dose_ROI_z_min, &params.dose_ROI_z_max,
      materials_dose, &materials_dose_device, params.flag_material_dose,
      params.num_projections);

  _print_mc_start(clock_start);

  // -- A number of histories smaller than 24 hours in sec (3600*24=86400) means
  // that the user wants to simulate for the input number of seconds in each
  // GPU, not a fix number of histories:
  unsigned long long int total_histories_INPUT =
      params.total_histories; // Save the original input values to be re-used
                              // for multiple projections
  int seed_input_INPUT = params.seed_input, doing_speed_test = -1;
  int simulating_by_time = 0; // 0==false
  if (params.total_histories < (unsigned long long int)(95000))
    simulating_by_time = 1; // 1=true

  int num_blocks_speed_test = 0;
  unsigned long long int histories_speed_test = (unsigned long long int)0,
                         total_histories_speed_test = (unsigned long long int)0;
  float node_speed = -1.0f, total_speed = 1.0f;
  double current_angle;

  // *** CT simulation: find the current projection angle and start Monte Carlo
  // simulation:

  for (int num_p = 0; num_p < params.num_projections; num_p++) {
    // -- Check if this projection is inside the input angular region of
    // interest (the angle can be negative, or larger than 360 in helical
    // scans):
    current_angle = params.initial_angle + num_p * params.D_angle;

    if (!_check_angle(current_angle, num_p))
      continue;

    clock_start = clock(); // Start the CPU clock

    // *** Simulate in the GPUs the input amount of time or amount of particles:
    // -- Estimate GPU speed to use a total simulation time or multiple GPUs:
    if (simulating_by_time ==
            0 && // Simulating a fixed number of particles, not a fixed time (so
                 // performing the speed test only once)
        node_speed >
            0.0f // Speed test already performed for a previous projection in
                 // this simulation (node_speed and total_speed variables set)
        )        // Using multiple GPUs (ie, multiple MPI threads)
    {
      // -- Simulating successive projections after the first one with a fix
      // number of particles, with multiple MPI threads: re-use the speed test
      // results from the first projection image:
      params.total_histories =
          (unsigned long long int)(0.5 +
                                   ((double)params.total_histories) *
                                       (((double)node_speed) / total_speed));
      doing_speed_test = 0; // No speed test for this projection.
    } else if (simulating_by_time == 1) {
      // -- Simulating with a time limit OR multiple MPI threads for the first
      // time (num_p==0): run a speed test to calculate the speed of the current
      // GPU and distribute the number of particles to the multiple GPUs or
      // estimate the total number of particles required to run the input amount
      // of time:
      //    Note that this ELSE IF block will be skipped if we are using a
      //    single MPI thread and a fix number of particles.

      doing_speed_test =
          1; // Remember that we are performing the speed test to make sure we
             // add the test histories to the total before the tally reports.

      if (node_speed < 0.0f) // Speed test not performed before (first
                             // projection being simulated): set
                             // num_blocks_speed_test and histories_speed_test.
      {
        num_blocks_speed_test = guestimate_GPU_performance(
            params
                .gpu_id); // Guestimating a good number of blocks to estimate
                          // the speed of different generations of GPUs. Slower
                          // GPUs will simulate less particles and hopefully the
                          // fastest GPUs will not have to wait much.

        // !!DeBuG!! Error in code version 1.2 has been corrected here. Old
        // code:   histories_speed_test = (unsigned long long
        // int)(num_blocks_speed_test*num_threads_per_block)*(unsigned long long
        // int)(histories_per_thread);
      }

      histories_speed_test =
          (unsigned long long int)(num_blocks_speed_test *
                                   params.num_threads_per_block) *
          (unsigned long long int)(params.histories_per_thread);

      // Re-load the input total number of histories and the random seed:
      params.total_histories = total_histories_INPUT;
      params.seed_input = seed_input_INPUT;

      dim3 blocks_speed_test(num_blocks_speed_test, 1);
      dim3 threads_speed_test(params.num_threads_per_block, 1);

      // -- Init the current random number generator seed to avoid overlapping
      // sequences with other MPI threads:
      if (simulating_by_time == 1)
        // Simulating by time: set an arbitrary huge number of particles to
        // skip.
        update_seed_PRNG(
            (num_p), (unsigned long long int)(123456789012),
            &params
                 .seed_input); // Set the random number seed far from any other
                               // MPI thread (myID) and away from the seeds used
                               // in the previous projections (num_p*numprocs).
      else
        // Simulating by histories
        update_seed_PRNG((num_p), params.total_histories,
                         &params.seed_input); //  Using different random seeds
                                              //  for each projection

      printf(
          "        ==> CUDA: Estimating the GPU speed executing %d blocks of "
          "%d threads, %d histories per thread: %lld histories in total.\n",
          num_blocks_speed_test, params.num_threads_per_block,
          params.histories_per_thread, histories_speed_test);
      fflush(stdout);

      clock_kernel = clock();
      // -- Launch Monte Carlo simulation kernel for the speed test:
      _track_particles(blocks_speed_test, threads_speed_test, num_p);

      float speed_test_time = float(clock() - clock_kernel) / CLOCKS_PER_SEC;
      node_speed = (float)(((double)histories_speed_test) / speed_test_time);
      printf("                  Estimated GPU speed = %lld hist / %.3f s = "
             "%.3f hist/s\n",
             histories_speed_test, speed_test_time, node_speed);

      // -- Init random number generator seed to avoid repeating the random
      // numbers used in the speed test:
      update_seed_PRNG(1, histories_speed_test, &params.seed_input);

      if (simulating_by_time == 1) {
        // -- Set number of histories for each GPU when simulating by time:
        if (params.total_histories > speed_test_time)
          params.total_histories =
              (params.total_histories - speed_test_time) *
              node_speed; // Calculate the total number of remaining histories
                          // by "GPU speed" * "remaining time"
        else
          params.total_histories =
              1; // Enough particles simulated already, simulate just one more
                 // history (block) and report (kernel call would fail if
                 // total_histories < or == 0).
      } else {
        total_speed = node_speed;
        // - Divide the remaining histories among the MPI threads (GPUs)
        // according to their fraction of the total speed (rounding up).
        if (total_histories_speed_test < params.total_histories)
          params.total_histories =
              (unsigned long long int)(0.5 +
                                       ((double)(params.total_histories -
                                                 total_histories_speed_test)) *
                                           ((double)(node_speed /
                                                     total_speed)));
        else
          params.total_histories =
              1; // Enough particles simulated already, simulate just one more
                 // history (block) and report (kernel call would fail if
                 // total_histories < or == 0).
      }

    } // [Done with case of simulating projections by time or first projection
      // by number of particles]

    // *** Perform the MC simulation itself (the speed test would be skipped for
    // a single CPU thread using a fix number of histories):
    int total_threads, total_threads_blocks;
    _check_block(total_threads, total_threads_blocks);

    // -- Setup the execution parameters (Max number threads per block: 512, Max
    // sizes each dimension of grid: 65535x65535x1)

    dim3 blocks(total_threads_blocks, 1);
    dim3 threads(params.num_threads_per_block, 1);

    clock_kernel = clock();

    // *** Execute the x-ray transport kernel in the GPU ***
    _track_particles(blocks, threads, num_p);

    if (1 == doing_speed_test)
      params.total_histories +=
          histories_speed_test; // Speed test was done: compute the total number
                                // of histories including the particles
                                // simulated in the speed test

    // -- Move the pseudo-random number generator seed ahead to skip all the
    // random numbers generated in the current projection by this and the other
    //    "numprocs" MPI threads. Each projection will use independent seeds!
    //    (this code runs in parallel with the asynchronous GPU kernel):
    update_seed_PRNG(
        1, params.total_histories,
        &params.seed_input); // Do not repeat seed for each projection.
                             // Note that this function only updates 1
                             // seed, the other is not computed.

    float real_GPU_speed =
        float(params.total_histories) /
        (float(clock() - clock_kernel) /
         CLOCKS_PER_SEC); // GPU speed for all the image simulation, not just
                          // the speed test.

    // -- Copy the simulated image from the GPU memory to the CPU:
    checkCudaErrors(
        cudaMemcpy(image, image_device, params.image_bytes,
                   cudaMemcpyDeviceToHost)); // Copy final results to host

    ///////////////////////////////////////////////////////////////////////////////////////////////////
    // Get current time and calculate execution time in the MC loop:
    time_elapsed_MC_loop = ((double)(clock() - clock_start)) / CLOCKS_PER_SEC;
    time_total_MC_simulation +=
        time_elapsed_MC_loop; // Count total time (in seconds).
                              //  printf("\n    -- MONTE CARLO LOOP finished:
                              //  time tallied in MAIN program: %.3f s\n\n",
                              //  time_elapsed_MC_loop);

    ///////////////////////////////////////////////////////////////////////////////////////////////////

    // *** Move the images simulated in the GPU (or multiple CPU cores) to the
    // host memory space:
    // *** Report the final results:
    report_image(output, params.detector_data, image, time_elapsed_MC_loop,
                 params.total_histories, num_p, params.num_projections,
                 params.D_angle, params.initial_angle);

    // *** Clear the image after reporting, unless this is the last projection
    // to simulate:
    if (num_p < (params.num_projections - 1)) {
      int pixels_per_image = params.detector_data[0].num_pixels.x *
                             params.detector_data[0].num_pixels.y;
      init_image_array_GPU(image_device, pixels_per_image);
    }

  } // [Projection loop end: iterate for next CT projection angle]

  ///////////////////////////////////////////////////////////////////////////////////////////////////

  // *** Simulation finished! Report dose and timings and clean up.
  if (params.dose_ROI_x_max > -1) {
    clock_kernel = clock();

    checkCudaErrors(
        cudaMemcpy(voxels_Edep, voxels_Edep_device, voxels_Edep_bytes,
                   cudaMemcpyDeviceToHost)); // Copy final dose results to host
                                             // (for every MPI threads)

    printf("       ==> CUDA: Time copying dose results from device to host: "
           "%.6f s\n",
           float(clock() - clock_kernel) / CLOCKS_PER_SEC);
  }

  if (params.flag_material_dose == 1)
    checkCudaErrors(
        cudaMemcpy(materials_dose, materials_dose_device,
                   MAX_MATERIALS * sizeof(ulonglong2),
                   cudaMemcpyDeviceToHost)); // Copy materials dose results to
                                             // host, if tally enabled in input
                                             // file.   !!tally_materials_dose!!

  // *** Report the total dose for all the projections, if the tally is not
  // disabled (must be done after MPI_Barrier to have all the MPI threads
  // synchronized):
  clock_start = clock();

  if (params.dose_ROI_x_max > -1) {
    // -- Report the total dose for all the projections:
    report_voxels_dose(
        params.file_dose_output, params.num_projections, &voxel_data,
        voxel_mat_dens, voxels_Edep, time_total_MC_simulation,
        params.total_histories, params.dose_ROI_x_min, params.dose_ROI_x_max,
        params.dose_ROI_y_min, params.dose_ROI_y_max, params.dose_ROI_z_min,
        params.dose_ROI_z_max, params.source_data);
  }

  // -- Report "tally_materials_dose" with data from all MPI threads, if tally
  // enabled:
  if (params.flag_material_dose == 1) {
    ulonglong2 *materials_dose_total =
        materials_dose; // Create a dummy pointer to the materials_dose data
    report_materials_dose(
        params.num_projections, params.total_histories, density_nominal,
        materials_dose_total,
        mass_materials); // Report the material dose  !!tally_materials_dose!!
  }

  clock_end = clock();
  printf("\n\n       ==> CUDA: Time reporting the dose data: %.6f s\n",
         ((double)(clock_end - clock_start)) / CLOCKS_PER_SEC);

  _print_finish(clock_start_beginning, time_total_MC_simulation);
  return;
}

void MCGPU::clear() {
  // *** Clean up RAM memory. If CUDA was used, the geometry and table data were
  // already cleaned for MPI threads other than root after copying data to the
  // GPU:
  params.clear();
  // cleanup params and pointers
  CHECK_AND_DELETE(image);
  CHECK_AND_DELETE(voxels_Edep);
  CHECK_AND_DELETE(voxel_mat_dens);
  voxel_mat_dens_bytes = 0;
  mfp_table_bytes = -1;
  mfp_Woodcock_table_bytes = -1;
  CHECK_AND_DELETE(mfp_table_a);
  CHECK_AND_DELETE(mfp_table_b);
  CHECK_AND_DELETE(mfp_Woodcock_table);
  mean_energy_spectrum = 0.0;
  // -- cleanup the pointers to the device global memory, when using the GPU:
  CHECK_AND_FREE(voxel_mat_dens_device);
  CHECK_AND_FREE(mfp_Woodcock_table_device);
  CHECK_AND_FREE(mfp_table_a_device);
  CHECK_AND_FREE(mfp_table_b_device);
  CHECK_AND_FREE(image_device);
  CHECK_AND_FREE(rayleigh_table_device);
  CHECK_AND_FREE(compton_table_device);
  CHECK_AND_FREE(voxels_Edep_device);
  CHECK_AND_FREE(detector_data_device);
  CHECK_AND_FREE(source_data_device);
  CHECK_AND_FREE(materials_dose_device);
  return;
}

void MCGPU::set_CT_trajectory(int num_projections, double D_angle,
                              double angularROI_0, double angularROI_1,
                              double SRotAxisD, source_struct *source_data,
                              detector_struct *detector_data,
                              double vertical_translation_per_projection) {
  printf("\n    -- Setting the sources and detectors for the %d CT projections "
         "(MAX_NUM_PROJECTIONS=%d):\n",
         num_projections, MAX_NUM_PROJECTIONS);
  double cos_rX, cos_rZ, sin_rX, sin_rZ, current_angle;

  // --Set center of rotation at the input distance between source and detector:
  float3 center_rotation;
  center_rotation.x =
      source_data[0].position.x + source_data[0].direction.x * SRotAxisD;
  center_rotation.y =
      source_data[0].position.y + source_data[0].direction.y * SRotAxisD;
  center_rotation.z =
      source_data[0].position.z; //  + source_data[0].direction.z * SRotAxisD;
                                 //  // w=0 all the time!!

  // --Angular span between projections:

  //  -Set initial angle for the source (180 degress less than the detector
  //  pointed by the direction vector; the zero angle is the X axis, increasing
  //  to +Y axis).
  current_angle = acos((double)source_data[0].direction.x);
  if (source_data[0].direction.y < 0)
    current_angle = -current_angle; // Correct for the fact that positive and
                                    // negative angles have the same ACOS
  if (current_angle < 0.0)
    current_angle +=
        2.0 *
        PI; // Make sure the angle is not negative, between [0,360) degrees.
  current_angle =
      current_angle - PI; // Correct the fact that the source is opposite to the
                          // detector (180 degrees difference).
  if (current_angle < 0.0)
    current_angle +=
        2.0 *
        PI; // Make sure the angle is not negative, between [0,360) degrees..

  printf("         << Projection #1 >> initial_angle=%.8f , D_angle=%.8f\n",
         current_angle * RAD2DEG, D_angle * RAD2DEG);
  printf("                             Source direction=(%.8f,%.8f,%.8f), "
         "position=(%.8f,%.8f,%.8f)\n",
         source_data[0].direction.x, source_data[0].direction.y,
         source_data[0].direction.z, source_data[0].position.x,
         source_data[0].position.y, source_data[0].position.z);

  for (int i = 1; i < num_projections;
       i++) // The first projection (i=0) was initialized in function
            // "read_input".
  {
    // --Init constant parameters to the values in projection 0:
    source_data[i].cos_theta_low = source_data[0].cos_theta_low;
    source_data[i].phi_low = source_data[0].phi_low;
    source_data[i].D_cos_theta = source_data[0].D_cos_theta;
    source_data[i].D_phi = source_data[0].D_phi;
    source_data[i].max_height_at_y1cm = source_data[0].max_height_at_y1cm;
    detector_data[i].sdd = detector_data[0].sdd;
    detector_data[i].width_X = detector_data[0].width_X;
    detector_data[i].height_Z = detector_data[0].height_Z;
    detector_data[i].inv_pixel_size_X = detector_data[0].inv_pixel_size_X;
    detector_data[i].inv_pixel_size_Z = detector_data[0].inv_pixel_size_Z;
    detector_data[i].num_pixels = detector_data[0].num_pixels;
    detector_data[i].total_num_pixels = detector_data[0].total_num_pixels;
    detector_data[i].rotation_flag = detector_data[0].rotation_flag;

    // --Set the new source location and direction, for the current CT
    // projection:
    current_angle += D_angle;
    if (current_angle >= (2.0 * PI - 0.0001))
      current_angle -=
          2.0 * PI; // Make sure the angle is not above or equal to 360 degrees.

    source_data[i].position.x =
        center_rotation.x + SRotAxisD * cos(current_angle);
    source_data[i].position.y =
        center_rotation.y + SRotAxisD * sin(current_angle);
    source_data[i].position.z =
        source_data[i - 1].position.z +
        vertical_translation_per_projection; //  The Z position can increase
                                             //  between projections for a
                                             //  helical scan. But rotation
                                             //  still around Z always: (w=0)!!

    source_data[i].direction.x = center_rotation.x - source_data[i].position.x;
    source_data[i].direction.y = center_rotation.y - source_data[i].position.y;
    source_data[i].direction.z =
        0.0f; //  center_rotation.z - source_data[0].position.z;   !! w=0 all
              //  the time!!

    double norm =
        1.0 / sqrt((double)source_data[i].direction.x *
                       (double)source_data[i].direction.x +
                   (double)source_data[i].direction.y * (double)
                                                            source_data[i]
                                                                .direction.y /* + source_data[i].direction.z*source_data[i].direction.z*/);
    source_data[i].direction.x =
        (float)(((double)source_data[i].direction.x) * norm);
    source_data[i].direction.y =
        (float)(((double)source_data[i].direction.y) * norm);
    // source_data[i].direction.z =
    // (float)(((double)source_data[i].direction.z)*norm);

    // --Set the new detector in front of the new source:
    detector_data[i].center.x =
        source_data[i].position.x +
        source_data[i].direction.x *
            detector_data[i].sdd; // Set the center of the detector straight
                                  // ahead of the focal spot.
    detector_data[i].center.y =
        source_data[i].position.y +
        source_data[i].direction.y * detector_data[i].sdd;
    detector_data[i].center.z =
        source_data[i]
            .position.z; //  + source_data[i].direction.z *
                         //  detector_data[i].sdd;   !! w=0 all the time!!

    double rotX, rotZ;

    //  detector_data[0].rotation_flag = 1;   //  Already set in read_input!

    // -- Rotate the detector center to +Y:
    //    Set the rotation that will bring particles from the detector plane to
    //    +Y=(0,+1,0) through a rotation around X and around Z (counter-clock):
    rotX = 0.0; // !! w=0 all the time!!  CORRECT CALCULATION:
                // acos(source_data[0].direction.z) - 0.5*PI;  // Rotate to +Y =
                // (0,+1,0) --> rotX_0 =  -PI/2

    if ((source_data[i].direction.x * source_data[i].direction.x +
         source_data[i].direction.y * source_data[i].direction.y) >
        1.0e-8) // == u^2+v^2 > 0
      if (source_data[i].direction.y >= 0.0f)
        rotZ =
            0.5 * PI -
            acos(source_data[i].direction.x /
                 sqrt(source_data[i].direction.x * source_data[i].direction.x +
                      source_data[i].direction.y * source_data[i].direction.y));
      else
        rotZ =
            0.5 * PI -
            (-acos(
                source_data[i].direction.x /
                sqrt(source_data[i].direction.x * source_data[i].direction.x +
                     source_data[i].direction.y * source_data[i].direction.y)));
    else
      rotZ = 0.0; // Vector pointing to +Z, do not rotate around Z then.

    printf("         << Projection #%d >> current_angle=%.8f degrees (rotation "
           "around Z axis = %.8f)\n",
           (i + 1), current_angle * RAD2DEG, rotZ * RAD2DEG);
    printf("                             Source direction = (%.8f,%.8f,%.8f) , "
           "position = (%.8f,%.8f,%.8f)\n",
           source_data[i].direction.x, source_data[i].direction.y,
           source_data[i].direction.z, source_data[i].position.x,
           source_data[i].position.y, source_data[i].position.z);

    cos_rX = cos(rotX);
    cos_rZ = cos(rotZ);
    sin_rX = sin(rotX);
    sin_rZ = sin(rotZ);
    detector_data[i].rot_inv[0] = cos_rZ; // Rotation matrix RxRz:
    detector_data[i].rot_inv[1] = -sin_rZ;
    detector_data[i].rot_inv[2] = 0.0f;
    detector_data[i].rot_inv[3] = cos_rX * sin_rZ;
    detector_data[i].rot_inv[4] = cos_rX * cos_rZ;
    detector_data[i].rot_inv[5] = -sin_rX;
    detector_data[i].rot_inv[6] = sin_rX * sin_rZ;
    detector_data[i].rot_inv[7] = sin_rX * cos_rZ;
    detector_data[i].rot_inv[8] = cos_rX;

    detector_data[i].corner_min_rotated_to_Y.x =
        detector_data[i].center.x * detector_data[i].rot_inv[0] +
        detector_data[i].center.y * detector_data[i].rot_inv[1] +
        detector_data[i].center.z * detector_data[i].rot_inv[2];
    detector_data[i].corner_min_rotated_to_Y.y =
        detector_data[i].center.x * detector_data[i].rot_inv[3] +
        detector_data[i].center.y * detector_data[i].rot_inv[4] +
        detector_data[i].center.z * detector_data[i].rot_inv[5];
    detector_data[i].corner_min_rotated_to_Y.z =
        detector_data[i].center.x * detector_data[i].rot_inv[6] +
        detector_data[i].center.y * detector_data[i].rot_inv[7] +
        detector_data[i].center.z * detector_data[i].rot_inv[8];

    // -- Set the lower corner (minimum) coordinates at the normalized
    // orientation: +Y. The detector has thickness 0.
    detector_data[i].corner_min_rotated_to_Y.x =
        detector_data[i].corner_min_rotated_to_Y.x -
        0.5 * detector_data[i].width_X;
    //  detector_data[i].corner_min_rotated_to_Y.y =
    //  detector_data[i].corner_min_rotated_to_Y.y;
    detector_data[i].corner_min_rotated_to_Y.z =
        detector_data[i].corner_min_rotated_to_Y.z -
        0.5 * detector_data[i].height_Z;

    // *** Init the fan beam source model:

    rotZ = -rotZ; // The source rotation is the inverse of the detector.
    cos_rX = cos(rotX);
    cos_rZ = cos(rotZ);
    sin_rX = sin(rotX);
    sin_rZ = sin(rotZ);
    // --Rotation around X (alpha) and then around Z (phi): Rz*Rx (oposite of
    // detector rotation)
    source_data[i].rot_fan[0] = cos_rZ;
    source_data[i].rot_fan[1] = -cos_rX * sin_rZ;
    source_data[i].rot_fan[2] = sin_rX * sin_rZ;
    source_data[i].rot_fan[3] = sin_rZ;
    source_data[i].rot_fan[4] = cos_rX * cos_rZ;
    source_data[i].rot_fan[5] = -sin_rX * cos_rZ;
    source_data[i].rot_fan[6] = 0.0f;
    source_data[i].rot_fan[7] = sin_rX;
    source_data[i].rot_fan[8] = cos_rX;
  }
}

void MCGPU::init_energy_spectrum(char *file_name_espc,
                                 source_energy_struct *source_energy_data,
                                 float *mean_energy_spectrum) {
  printf("    -- Reading the energy spectrum and initializing the Walker "
         "aliasing sampling algorithm.\n");
  char *new_line_ptr = NULL, new_line[250];
  float lower_energy_bin, prob;
  float prob_espc_bin[MAX_ENERGY_BINS]; // The input probabilities of each
                                        // energy bin will be discarded after
                                        // Walker is initialized

  // -- Read spectrum from file:
  FILE *file_ptr = fopen(file_name_espc, "r");
  if (NULL == file_ptr) {
    printf("\n\n   !!init_energy_spectrum ERROR!! Error trying to read the "
           "energy spectrum input file \"%s\".\n\n",
           file_name_espc);
    throw std::runtime_error("Error opening energy spectrum file.");
  }

  int current_bin = -1;
  do {
    current_bin++; // Update bin counter

    if (current_bin >= MAX_ENERGY_BINS) {
      printf("\n !!init_energy_spectrum ERROR!!: too many energy bins in the "
             "input spectrum. Increase the value of MAX_ENERGY_BINS=%d.\n",
             MAX_ENERGY_BINS);
      printf("            A negative probability marks the end of the "
             "spectrum.\n\n");
      throw std::runtime_error("Too many energy bins in the input spectrum.");
    }

    new_line_ptr = fgets_trimmed(
        new_line, 250, file_ptr); // Read the following line of text skipping
                                  // comments and extra spaces

    if (new_line_ptr == NULL) {
      printf("\n\n   !!init_energy_spectrum ERROR!! The input file for the x "
             "ray spectrum (%s) is not readable or incomplete (a negative "
             "probability marks the end of the spectrum).\n",
             file_name_espc);
      throw std::runtime_error("Error reading the energy spectrum input file.");
    }

    prob = -123456789.0f;

    sscanf(new_line, "%f %f", &lower_energy_bin,
           &prob); // Extract the lowest energy in the bin and the corresponding
                   // emission probability from the line read

    prob_espc_bin[current_bin] = prob;
    source_energy_data->espc[current_bin] = lower_energy_bin;

    if (prob == -123456789.0f) {
      printf("\n !!init_energy_spectrum ERROR!!: invalid energy bin number "
             "%d?\n\n",
             current_bin);
      throw std::runtime_error("Invalid energy bin number.");
    } else if (lower_energy_bin <
               source_energy_data->espc[max_value(
                   current_bin - 1,
                   0)]) // (Avoid a negative index using the macro "max_value"
                        // defined in the header file)
    {
      printf("\n !!init_energy_spectrum ERROR!!: input energy bins with "
             "decreasing energy? espc(%d)=%f, espc(%d)=%f\n\n",
             current_bin - 1,
             source_energy_data->espc[max_value(current_bin - 1, 0)],
             current_bin, lower_energy_bin);
      throw std::runtime_error("Input energy bins with decreasing energy.");
    }

  } while (prob >
           -1.0e-11f); // A negative probability marks the end of the spectrum

  // Store the number of bins read from the input energy spectrum file:
  source_energy_data->num_bins_espc = current_bin;

  // Init the remaining bins (which will not be used) with the last energy read
  // (will be assumed as the highest energy in the last bin) and 0 probability
  // of emission.
  register int i;
  for (i = current_bin; i < MAX_ENERGY_BINS; i++) {
    source_energy_data->espc[i] = lower_energy_bin;
    prob_espc_bin[i] = 0.0f;
  }

  // Compute the mean energy in the spectrum, taking into account the energy and
  // prob of each bin:
  float all_energy = 0.0f;
  float all_prob = 0.0f;
  for (i = 0; i < source_energy_data->num_bins_espc; i++) {
    all_energy +=
        0.5f * (source_energy_data->espc[i] + source_energy_data->espc[i + 1]) *
        prob_espc_bin[i];
    all_prob += prob_espc_bin[i];
  }
  *mean_energy_spectrum = all_energy / all_prob;

  // -- Init the Walker aliasing sampling method (as it is done in PENELOPE):
  IRND0(
      prob_espc_bin, source_energy_data->espc_cutoff,
      source_energy_data->espc_alias,
      source_energy_data->num_bins_espc); //!!Walker!! Calling PENELOPE's
                                          //! function to init the Walker method
}

void MCGPU::update_seed_PRNG(int batch_number,
                             unsigned long long total_histories, int *seed) {
  if (0 == batch_number)
    return;

  unsigned long long int leap =
      total_histories * (batch_number * LEAP_DISTANCE);
  int y = 1;
  int z = a1_RANECU;
  // -- Calculate the modulo power '(a^leap)MOD(m)' using a divide-and-conquer
  // algorithm adapted to modulo arithmetic
  for (;;) {
    // (A2) Halve n, and store the integer part and the residue
    if (0 != (leap &
              01)) // (bit-wise operation for MOD(leap,2), or leap%2 ==> proceed
                   // if leap is an odd number)  Equivalent: t=(short)(leap%2);
    {
      leap >>= 1; // Halve n moving the bits 1 position right. Equivalent to:
                  // leap=(leap/2);
      y = abMODm(m1_RANECU, z, y); // (A3) Multiply y by z:  y = [z*y] MOD m
      if (0 == leap)
        break; // (A4) leap==0? ==> finish
    } else     // (leap is even)
    {
      leap >>= 1; // Halve leap moving the bits 1 position right. Equivalent to:
                  // leap=(leap/2);
    }
    z = abMODm(m1_RANECU, z, z); // (A5) Square z:  z = [z*z] MOD m
  }
  // AjMODm1 = y;                 // Exponentiation finished:  AjMODm = expMOD =
  // y = a^j
  // -- Compute and display the seeds S(i+j), from the present seed S(i), using
  // the previously calculated value of (a^j)MOD(m):
  //         S(i+j) = [(a**j MOD m)*S(i)] MOD m
  //         S_i = abMODm(m,S_i,AjMODm)
  *seed = abMODm(m1_RANECU, *seed, y);
}

void MCGPU::IRND0(float *W, float *F, short int *K, int N) {
  register int I;

  //  ****  Renormalisation.
  double WS = 0.0;
  for (I = 0; I < N; I++) {
    if (W[I] < 0.0f) {
      printf("\n\n !!ERROR!! IRND0: Walker sampling initialization. Negative "
             "point probability? W(%d)=%f\n\n",
             I, W[I]);
      throw std::runtime_error(
          "Walker sampling initialization. Negative point probability.");
    }
    WS = WS + W[I];
  }
  WS = ((double)N) / WS;

  for (I = 0; I < N; I++) {
    K[I] = I;
    F[I] = W[I] * WS;
  }

  if (N == 1)
    return;

  //  ****  Cutoff and alias values.
  float HLOW, HIGH;
  int ILOW, IHIGH, J;
  for (I = 0; I < N - 1; I++) {
    HLOW = 1.0f;
    HIGH = 1.0f;
    ILOW = -1;
    IHIGH = -1;
    for (J = 0; J < N; J++) {
      if (K[J] == J) {
        if (F[J] < HLOW) {
          HLOW = F[J];
          ILOW = J;
        } else if (F[J] > HIGH) {
          HIGH = F[J];
          IHIGH = J;
        }
      }
    }

    if ((ILOW == -1) || (IHIGH == -1))
      return;

    K[ILOW] = IHIGH;
    F[IHIGH] = HIGH + HLOW - 1.0f;
  }
  return;
}

void MCGPU::_track_particles(dim3 block, dim3 thread, int num_p) {
  track_particles(block, thread, params.histories_per_thread, num_p,
                  params.seed_input, image_device, voxels_Edep_device,
                  voxel_mat_dens_device, mfp_Woodcock_table_device,
                  mfp_table_a_device, mfp_table_b_device, rayleigh_table_device,
                  compton_table_device, detector_data_device,
                  source_data_device, materials_dose_device);
  return;
}

void MCGPU::_print_init() {
  printf("\n\n     "
         "*********************************************************************"
         "********\n");
  printf("     ***         MC-GPU, version 1.3 "
         "(http://code.google.com/p/mcgpu/)         ***\n");
  printf("     ***                                                             "
         "          ***\n");
  printf("     ***  A. Badal and A. Badano, \"Accelerating Monte Carlo "
         "simulations of     *** \n");
  printf("     ***  photon transport in a voxelized geometry using a massively "
         "parallel  *** \n");
  printf("     ***  Graphics Processing Unit\", Medical Physics 36, pp. "
         "4878–4880 (2009)  ***\n");
  printf("     ***                                                             "
         "          ***\n");
  printf("     ***                     Andreu Badal "
         "(Andreu.Badal-Soler@fda.hhs.gov)     ***\n");
  printf("     "
         "*********************************************************************"
         "********\n\n");
  auto current_time = time(nullptr);
  printf("****** Code execution started on: %s\n\n", ctime(&current_time));
  fflush(stdout);

  // The "MASTER_THREAD" macro prints the messages just once when using MPI
  // threads (it has no effect if MPI is not used):  MASTER_THREAD ==
  // "if(0==myID)"
  printf("\n             *** CUDA SIMULATION IN THE GPU ***\n");

  printf("\n    -- INITIALIZATION phase:\n");
  fflush(stdout); // Clear the screen output buffer for the master thread

  return;
}

void MCGPU::_print_read() {
  // *** Output some of the data read to make sure everything was correctly
  // read:
  if (params.total_histories < (unsigned long long int)(100000))
    printf("                       simulation time = %lld s\n",
           params.total_histories);
  else
    printf("              x-ray tracks to simulate = %lld\n",
           params.total_histories);
  printf("                   initial random seed = %d\n", params.seed_input);
  printf("      azimuthal (phi), polar apertures = %.6f , %.6f degrees\n",
         ((double)params.source_data[0].D_phi) * RAD2DEG,
         2.0 * (90.0 -
                acos(((double)params.source_data[0].cos_theta_low)) * RAD2DEG));
  printf("                   focal spot position = (%f, %f, %f)\n",
         params.source_data[0].position.x, params.source_data[0].position.y,
         params.source_data[0].position.z);
  printf("                      source direction = (%f, %f, %f)\n",
         params.source_data[0].direction.x, params.source_data[0].direction.y,
         params.source_data[0].direction.z);
  printf("                  initial angle from X = %lf\n",
         params.initial_angle * RAD2DEG);
  printf("              source-detector distance = %f cm\n",
         params.detector_data[0].sdd);
  printf("                       detector center = (%f, %f, %f)\n",
         (params.source_data[0].position.x +
          params.source_data[0].direction.x *
              params.detector_data[0].sdd), // Center of the detector straight
                                            // ahead of the focal spot.
         (params.source_data[0].position.y +
          params.source_data[0].direction.y * params.detector_data[0].sdd),
         (params.source_data[0].position.z +
          params.source_data[0].direction.z * params.detector_data[0].sdd));
  printf("           detector low corner (at +Y) = (%f, %f, %f)\n",
         params.detector_data[0].corner_min_rotated_to_Y.x,
         params.detector_data[0].corner_min_rotated_to_Y.y,
         params.detector_data[0].corner_min_rotated_to_Y.z);
  printf("                number of pixels image = %dx%d = %d\n",
         params.detector_data[0].num_pixels.x,
         params.detector_data[0].num_pixels.y,
         params.detector_data[0].total_num_pixels);
  printf("                            pixel size = %.3fx%.3f cm\n",
         1.0f / params.detector_data[0].inv_pixel_size_X,
         1.0f / params.detector_data[0].inv_pixel_size_Z);
  printf("                 number of projections = %d\n",
         params.num_projections);
  if (params.num_projections != 1) {
    printf("         source-rotation axis-distance = %lf cm\n",
           params.SRotAxisD);
    printf("             angle between projections = %lf\n",
           params.D_angle * RAD2DEG);
    printf("            angular region of interest = [%lf,%lf] degrees\n",
           params.angularROI_0 * RAD2DEG, params.angularROI_1 * RAD2DEG);
    printf("   vertical translation per projection = %lf cm\n",
           params.vertical_translation_per_projection);
  }
  printf("                      Input voxel file = %s\n",
         params.file_name_voxels);
  printf("                     Output image file = %s\n",
         params.file_name_output);
  if (params.output_proj_type == 1)
    printf("                     Output image type = Raw\n");
  else if (params.output_proj_type == 2)
    printf("                     Output image type = Ascii\n");
  else if (params.output_proj_type == 3)
    printf("                     Output image type = Raw and Ascii\n");

  if (params.dose_ROI_x_max > -1) {
    printf("                      Output dose file = %s\n",
           params.file_dose_output);
    printf("         Input region of interest dose = X[%d,%d], Y[%d,%d], "
           "Z[%d,%d]\n",
           params.dose_ROI_x_min + 1, params.dose_ROI_x_max + 1,
           params.dose_ROI_y_min + 1, params.dose_ROI_y_max + 1,
           params.dose_ROI_z_min + 1,
           params.dose_ROI_z_max +
               1); // Show ROI with index=1 for the first voxel instead of 0.
  }

  printf("\n                  Energy spectrum file = %s\n",
         params.file_name_espc);
  printf("            number of energy bins read = %d\n",
         source_energy_data.num_bins_espc);
  printf("             minimum, maximum energies = %.3f, %.3f keV\n",
         0.001f * source_energy_data.espc[0],
         0.001f * source_energy_data.espc[source_energy_data.num_bins_espc]);
  printf("                  mean energy spectrum = %.3f keV\n\n",
         0.001f * mean_energy_spectrum);

  fflush(stdout);
}

void MCGPU::_print_allocated() {
  printf("       Total CPU memory allocated for voxels vector and data "
         "structures = %f Mbytes\n",
         (voxel_mat_dens_bytes + params.image_bytes + sizeof(voxel_struct) +
          sizeof(source_struct) + sizeof(detector_struct) +
          sizeof(linear_interp) + 2 * mfp_table_bytes +
          sizeof(rayleigh_struct) + sizeof(compton_struct)) /
             (1024.f * 1024.f));
  fflush(stdout);
  return;
}

bool MCGPU::_check_consistent() {
  // -- Check that the input material tables and the x-ray source are
  // consistent:
  if ((source_energy_data.espc[0] < mfp_table_data.e0) ||
      (source_energy_data.espc[source_energy_data.num_bins_espc] >
       (mfp_table_data.e0 +
        (mfp_table_data.num_values - 1) / mfp_table_data.ide))) {
    printf("\n\n\n !!ERROR!! The input x-ray source energy spectrum minimum "
           "(%.3f eV) and maximum (%.3f eV) energy values\n",
           source_energy_data.espc[0],
           source_energy_data.espc[source_energy_data.num_bins_espc]);
    printf("           are outside the tabulated energy interval for the "
           "material properties tables (from %.3f to %.3f eV)!!\n",
           mfp_table_data.e0,
           (mfp_table_data.e0 +
            (mfp_table_data.num_values - 1) / mfp_table_data.ide));
    printf("           Please, modify the input energy spectra to fit the "
           "tabulated limits or create new tables.\n\n");
    return false;
  }
  return true;
}

void MCGPU::_print_mc_start(time_t clock_start) {
  printf("\n    -- INITIALIZATION finished: elapsed time = %.3f s. \n\n",
         ((double)(clock() - clock_start)) / CLOCKS_PER_SEC);

  ///////////////////////////////////////////////////////////////////////////////////////////////////
  time_t current_time = time(NULL);
  printf("\n\n    -- MONTE CARLO LOOP phase. Time: %s\n\n",
         ctime(&current_time));
  fflush(stdout);
  return;
}

bool MCGPU::_check_angle(double current_angle, int num_p) {
  if ((current_angle < params.angularROI_0) ||
      (current_angle > params.angularROI_1)) {
    printf("         << Skipping projection #%d of %d >> Angle %f degrees: "
           "outside angular region of interest.\n",
           num_p + 1, params.num_projections, current_angle * RAD2DEG);
    return false; // Cycle loop: do not simulate this projection!
  }

  if (params.num_projections != 1)
    printf("\n\n\n   << Simulating Projection %d of %d >> Angle: %lf "
           "degrees.\n\n\n",
           num_p + 1, params.num_projections, current_angle * RAD2DEG);
  return true;
}

void MCGPU::_print_finish(clock_t clock_start_beginning,
                          double time_total_MC_simulation) {
  printf("\n\n\n    -- SIMULATION FINISHED!\n");

  double time_total_MC_init_report =
      ((double)(clock() - clock_start_beginning)) / CLOCKS_PER_SEC;

  // -- Report total performance:
  printf("\n\n       ****** TOTAL SIMULATION PERFORMANCE (including "
         "initialization and reporting) ******\n\n");
  printf("          >>> Execution time including initialization, transport and "
         "report: %.3f s.\n",
         time_total_MC_init_report);
  printf(
      "          >>> Time spent in the Monte Carlo transport only: %.3f s.\n",
      time_total_MC_simulation);
  printf("          >>> Time spent in initialization, reporting and clean up: "
         "%.3f s.\n\n",
         (time_total_MC_init_report - time_total_MC_simulation));
  printf("          >>> Total number of simulated x rays:  %lld\n",
         params.total_histories *
             ((unsigned long long int)params.num_projections));
  if (time_total_MC_init_report > 0.000001)
    printf(
        "          >>> Total speed (using %d thread, including initialization "
        "time) [x-rays/s]:  %.2f\n\n",
        1,
        (double)(params.total_histories *
                 ((unsigned long long int)params.num_projections)) /
            time_total_MC_init_report);

  time_t current_time = time(NULL); // Get current time (in seconds)

  printf("\n****** Code execution finished on: %s\n\n", ctime(&current_time));
  return;
}

void MCGPU::_check_block(int &total_threads, int &total_threads_blocks) {
  // -- Compute the number of CUDA blocks to simulate, rounding up and making
  // sure it is below the limit of 65535 blocks.
  //    The total number of particles simulated will be increased to the nearest
  //    multiple "histories_per_thread".
  total_threads =
      (int)(((double)params.total_histories) /
                ((double)params.histories_per_thread) +
            0.9990); // Divide the histories among GPU threads, rounding up
  total_threads_blocks =
      (int)(((double)total_threads) / ((double)params.num_threads_per_block) +
            0.9990); // Divide the GPU threads among CUDA blocks, rounding up
  if (total_threads_blocks > 65535) {
    printf("\n          WARNING: %d hist per thread would produce %d CUDA "
           "blocks, more than the maximum value of 65535.",
           params.histories_per_thread, total_threads_blocks);
    total_threads_blocks = 65000; // Increase the histories per thread to have
                                  // exactly 65000 blocks.
    params.histories_per_thread =
        (int)(((double)params.total_histories) /
                  ((double)(total_threads_blocks *
                            params.num_threads_per_block)) +
              0.9990);
    printf(" Increasing to %d hist to run exactly %d blocks in the GPU.\n",
           params.histories_per_thread, total_threads_blocks);
  } else if (total_threads_blocks < 1) {
    total_threads_blocks = 1; // Make sure we have at least 1 block to run
  }

  params.total_histories =
      ((unsigned long long int)(total_threads_blocks *
                                params.num_threads_per_block)) *
      params.histories_per_thread; // Total histories will be equal or higher
                                   // than the input value due to the rounding
                                   // up in the division of the histories

  printf(
      "\n        ==> CUDA: Executing %d blocks of %d threads, with %d "
      "histories in each thread: %lld histories in total (random seed: %d).\n",
      total_threads_blocks, params.num_threads_per_block,
      params.histories_per_thread, params.total_histories, params.seed_input);
  fflush(stdout);
  return;
}
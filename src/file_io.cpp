#include "file_io.h"
#include <fstream>
#include <stdexcept>

void read_input(const char *f, ParamStruct &params) {
  FILE *file_ptr = NULL;
  char new_line[250];
  char *new_line_ptr = NULL;
  double dummy_double;

  // -- Read the input file name from command line, if given (otherwise keep
  // default value):
  file_ptr = fopen(f, "r");
  if (NULL == file_ptr) {
    printf("\n\n   !!read_input ERROR!! Input file not found or not readable. "
           "Input file name: \'%s\'\n\n",
           f);
    throw std::runtime_error("Input file not found or not readable.");
  }
  printf("\n    -- Reading the input file \'%s\':\n", f);

  // -- Init. [SECTION SIMULATION CONFIG v.2009-05-12]:
  do {
    new_line_ptr =
        fgets(new_line, 250, file_ptr); // Read full line (max. 250 characters).
    if (new_line_ptr == NULL) {
      printf(
          "\n\n   !!read_input ERROR!! Input file is not readable or does not "
          "contain the string \'SECTION SIMULATION CONFIG v.2009-05-12\'!!\n");
      throw std::runtime_error("Input file is not readable or does not contain "
                               "the required section.");
    }
  } while (strstr(new_line, "SECTION SIMULATION CONFIG v.2009-05-12") ==
           NULL); // Skip comments and empty lines until the section begins
  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  sscanf(new_line, "%lf", &dummy_double);
  params.total_histories =
      (unsigned long long int)(dummy_double +
                               0.0001); // Maximum unsigned long long value:
                                        // 18446744073709551615
  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  sscanf(new_line, "%d",
         &params.seed_input); // Set the RANECU PRNG seed (the same seed will be
                              // used to init the 2 MLCGs in RANECU)
  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  sscanf(new_line, "%d",
         &params.gpu_id); // GPU NUMBER WHERE SIMULATION WILL RUN
  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  sscanf(new_line, "%d",
         &params.num_threads_per_block); // GPU THREADS PER CUDA BLOCK

  if ((params.num_threads_per_block % 32) != 0) {
    printf(
        "\n\n   !!read_input ERROR!! The input number of GPU threads per CUDA "
        "block must be a multiple of 32 (warp size). Input value: %d !!\n\n",
        params.num_threads_per_block);
    throw std::runtime_error("Invalid number of GPU threads per CUDA block.");
  }
  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  sscanf(new_line, "%d",
         &params.histories_per_thread); // HISTORIES PER GPU THREAD

  // -- Init. [SECTION SOURCE v.2009-05-12]:
  do {
    new_line_ptr = fgets(new_line, 250, file_ptr);
    if (new_line_ptr == NULL) {
      printf("\n\n   !!read_input ERROR!! Input file is not readable or does "
             "not contain the string \'SECTION SOURCE v.2011-07-12\'!!\n");
      throw std::runtime_error(
          "Input file is not readable or does not contain the SOURCE section.");
    }
  } while (strstr(new_line, "SECTION SOURCE v.2011-07-12") ==
           NULL); // Skip comments and empty lines until the section begins

  new_line_ptr =
      fgets_trimmed(new_line, 250, file_ptr); // X-RAY ENERGY SPECTRUM FILE
  trim_name(new_line, params.file_name_espc);

  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  sscanf(new_line, "%f %f %f", &params.source_data[0].position.x,
         &params.source_data[0].position.y,
         &params.source_data[0].position.z); // SOURCE POSITION: X Y Z [cm]
  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  sscanf(new_line, "%f %f %f", &params.source_data[0].direction.x,
         &params.source_data[0].direction.y,
         &params.source_data[0].direction.z); // SOURCE DIRECTION COSINES: U V W
  // -- Normalize the input beam direction to 1:
  dummy_double = 1.0 / sqrt((double)(params.source_data[0].direction.x *
                                         params.source_data[0].direction.x +
                                     params.source_data[0].direction.y *
                                         params.source_data[0].direction.y +
                                     params.source_data[0].direction.z *
                                         params.source_data[0].direction.z));
  params.source_data[0].direction.x =
      (float)(((double)params.source_data[0].direction.x) * dummy_double);
  params.source_data[0].direction.y =
      (float)(((double)params.source_data[0].direction.y) * dummy_double);
  params.source_data[0].direction.z =
      (float)(((double)params.source_data[0].direction.z) * dummy_double);
  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);

  // Read input fan beam polar (theta) and azimuthal (phi) aperture angles
  // (deg):
  double phi_aperture, theta_aperture;
  sscanf(new_line, "%lf %lf", &phi_aperture, &theta_aperture);

  if (theta_aperture > 180.0) {
    printf("\n\n   !!read_input ERROR!! Input polar aperture must be in "
           "[0,180] deg.!\n");
    printf("                       theta_aperture = %lf, phi_aperture = %lf\n",
           theta_aperture, phi_aperture);
    throw std::runtime_error("Invalid polar aperture angle.");
  }
  if (phi_aperture > 360.0) {
    printf("\n\n   !!read_input ERROR!! Input azimuthal aperture must be in "
           "[0,360] deg.!\n");
    printf("                       theta_aperture = %lf, phi_aperture = %lf\n",
           theta_aperture, phi_aperture);
    throw std::runtime_error("Invalid azimuthal aperture angle.");
  }

  // Entering a negative theta_aperture or phi_aperture, the emitted fan beam
  // will cover exactly the detector: see below.

  // *** RECTANGULAR BEAM INITIALIZATION: aperture initially centered at
  // (0,1,0), ie, THETA_0=90, PHI_0=90
  //     Using the algorithm used in PENMAIN.f, from penelope 2008 (by F.
  //     Salvat).
  params.source_data[0].cos_theta_low =
      (float)(cos((90.0 - 0.5 * theta_aperture) * DEG2RAD));
  params.source_data[0].D_cos_theta =
      (float)(-2.0 * params.source_data[0]
                         .cos_theta_low); // Theta aperture is symetric above
                                          // and below 90 deg
  params.source_data[0].phi_low =
      (float)((90.0 - 0.5 * phi_aperture) * DEG2RAD);
  params.source_data[0].D_phi = (float)(phi_aperture * DEG2RAD);
  params.source_data[0].max_height_at_y1cm =
      (float)(tan(0.5 * theta_aperture * DEG2RAD));

  // If a pencil beam is input, convert the 0 angle to a very small square beam
  // to avoid precission errors:
  if (fabs(theta_aperture) < 1.0e-7) {
    theta_aperture = +1.00e-7;
    params.source_data[0].cos_theta_low = 0.0f; // = cos(90-0)
    params.source_data[0].D_cos_theta = 0.0f;
    params.source_data[0].max_height_at_y1cm = 0.0f;
  }
  if (fabs(phi_aperture) < 1.0e-7) {
    phi_aperture = +1.00e-7;
    params.source_data[0].phi_low = (float)(90.0 * DEG2RAD);
    params.source_data[0].D_phi = 0.0f;
  }

  // -- Init. [SECTION IMAGE DETECTOR v.2009-12-02]:
  do {
    new_line_ptr = fgets(new_line, 250, file_ptr);
    if (new_line_ptr == NULL) {
      printf(
          "\n\n   !!read_input ERROR!! Input file is not readable or does not "
          "contain the string \'SECTION IMAGE DETECTOR v.2009-12-02\'!!\n");
      throw std::runtime_error("Input file is not readable or does not contain "
                               "the DETECTOR section.");
    }
  } while (strstr(new_line, "SECTION IMAGE DETECTOR v.2009-12-02") ==
           NULL); // Skip comments and empty lines until the section begins
  // add output proj file type control flag by Hao SL
  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  sscanf(new_line, "%d", &params.output_proj_type);
  // add output proj file type control flag by Hao SL
  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  trim_name(new_line,
            params.file_name_output); // OUTPUT IMAGE FILE NAME (no spaces)
  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  float dummy_num_pixels_x,
      dummy_num_pixels_y; // Read input pixel number as float and truncated to
                          // integer
  sscanf(new_line, "%f %f", &dummy_num_pixels_x,
         &dummy_num_pixels_y); // NUMBER OF PIXELS IN THE IMAGE: Nx Nz
  params.detector_data[0].num_pixels.x = (int)(dummy_num_pixels_x + 0.001f);
  params.detector_data[0].num_pixels.y = (int)(dummy_num_pixels_y + 0.001f);
  params.detector_data[0].total_num_pixels =
      params.detector_data[0].num_pixels.x *
      params.detector_data[0].num_pixels.y;

  if (params.detector_data[0].total_num_pixels < 1 ||
      params.detector_data[0].total_num_pixels > 99999999) {
    printf("\n\n   !!read_input ERROR!! The input number of pixels is "
           "incorrect. Input: X_pix = %d, Y_pix = %d, total_num_pix = %d!!\n\n",
           params.detector_data[0].num_pixels.x,
           params.detector_data[0].num_pixels.y,
           params.detector_data[0].total_num_pixels);
    throw std::runtime_error("Invalid number of pixels in the detector.");
  }

  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  sscanf(new_line, "%f %f", &params.detector_data[0].width_X,
         &params.detector_data[0]
              .height_Z); // IMAGE SIZE (width, height): Dx Dz [cm]
  params.detector_data[0].inv_pixel_size_X =
      params.detector_data[0].num_pixels.x / params.detector_data[0].width_X;
  params.detector_data[0].inv_pixel_size_Z =
      params.detector_data[0].num_pixels.y / params.detector_data[0].height_Z;

  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  sscanf(new_line, "%f",
         &params.detector_data[0]
              .sdd); // SOURCE-TO-DETECTOR DISTANCE [cm] (detector set in front
                     // of the source, normal to the input direction)

  float3 detector_center; // Center of the detector straight ahead of the focal
                          // spot.
  detector_center.x =
      params.source_data[0].position.x +
      params.source_data[0].direction.x * params.detector_data[0].sdd;
  detector_center.y =
      params.source_data[0].position.y +
      params.source_data[0].direction.y * params.detector_data[0].sdd;
  detector_center.z =
      params.source_data[0].position.z +
      params.source_data[0].direction.z * params.detector_data[0].sdd;

  if ((params.detector_data[0].sdd) < 1.0e-6) {
    printf("\n\n   !!read_input ERROR!! The source-to-detector distance must "
           "be positive. Input: sdd=%f!!\n\n",
           params.detector_data[0].sdd);
    throw std::runtime_error("Invalid source-to-detector distance.");
  }

  if ((theta_aperture < -1.0e-7) ||
      (phi_aperture < -1.0e-7)) // If we enter a negative angle, the fan beam
                                // will cover exactly the detector surface.
  {
    theta_aperture = 2.0 *
                     atan(0.5 * params.detector_data[0].height_Z /
                          (params.detector_data[0].sdd)) *
                     RAD2DEG; // Optimum angles
    phi_aperture = 2.0 *
                   atan(0.5 * params.detector_data[0].width_X /
                        (params.detector_data[0].sdd)) *
                   RAD2DEG;

    params.source_data[0].cos_theta_low =
        (float)(cos((90.0 - 0.5 * theta_aperture) * DEG2RAD));
    params.source_data[0].D_cos_theta =
        (float)(-2.0 * params.source_data[0]
                           .cos_theta_low); // Theta aperture is symetric
                                            // above and below 90 deg
    params.source_data[0].phi_low =
        (float)((90.0 - 0.5 * phi_aperture) * DEG2RAD);
    params.source_data[0].D_phi = (float)(phi_aperture * DEG2RAD);
    params.source_data[0].max_height_at_y1cm =
        (float)(tan(0.5 * theta_aperture * DEG2RAD));
  }

  // -- Init. [SECTION CT SCAN v.2011-10-25]:
  do {
    new_line_ptr = fgets(new_line, 250, file_ptr);
    if (new_line_ptr == NULL) {
      printf(
          "\n\n   !!read_input ERROR!! Input file is not readable or does not "
          "contain the string \'SECTION CT SCAN TRAJECTORY v.2011-10-25\'!!\n");
      throw std::runtime_error("Input file is not readable or does not contain "
                               "the TRAJECTORY section.");
    }
  } while (strstr(new_line, "SECTION CT SCAN TRAJECTORY v.2011-10-25") ==
           NULL); // Skip comments and empty lines until the section begins
  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  sscanf(new_line, "%d",
         &params.num_projections); // NUMBER OF PROJECTIONS (beam must be
                                   // perpendicular to Z axis, set to 1 for a
                                   // single projection)
  if (0 == (params.num_projections))
    params.num_projections =
        1; // Zero projections has the same effect as 1 projection (ie, no CT
           // scan rotation). Negative values are allowed and then the source
           // rotates in opposite direction (negative angles).
  if ((fabs(params.num_projections) > 1) &&
      (fabs(params.source_data[0].direction.z) > 0.00001f)) {
    printf(
        "\n\n   !!read_input ERROR!! Sorry, but currently we can only simulate "
        "CT scans when the source direction is perpendicular to the Z axis "
        "(ie, w=0).\n\n\n"); // The reconstructed planes are always parallel to
                             // the XY plane.\n");
    throw std::runtime_error(
        "Invalid source direction for CT scan simulation.");
  }
  if (fabs(params.num_projections) > MAX_NUM_PROJECTIONS) {
    printf("\n\n   !!read_input ERROR!! The input number of projections is too "
           "large. Increase parameter MAX_NUM_PROJECTIONS=%d in the header "
           "file and recompile.\n",
           MAX_NUM_PROJECTIONS);
    printf("                        There is no limit in the number of "
           "projections to be simulated because the source, detector data for "
           "each projection is stored in global memory and transfered to "
           "shared memory for each projection.\n\n");
    throw std::runtime_error("Invalid number of projections. Increase "
                             "MAX_NUM_PROJECTIONS in the header file.");
  }

  if (params.num_projections != 1) {
    // -- Skip rest of the section if simulating a single projection:
    new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
    sscanf(new_line, "%lf",
           &params.D_angle); // ANGLE BETWEEN PROJECTIONS [degrees]
                             // (360/num_projections for full CT)
                             //     printf("       [Input] %s",new_line);
    params.D_angle = (params.D_angle) * DEG2RAD; // store the angle in radians

    // Calculate initial source angle:
    params.initial_angle = acos((double)(params.source_data[0].direction.x));
    if (params.source_data[0].direction.y < 0)
      params.initial_angle =
          -(params.initial_angle); // Correct for the fact that positive and
                                   // negative angles have the same ACOS
    if (params.initial_angle < 0.0)
      params.initial_angle = (params.initial_angle) +
                             2.0 * PI; // Make sure the angle is not negative,
                                       // between [0,360) degrees.
    params.initial_angle = (params.initial_angle) -
                           PI; // Correct the fact that the source is opposite
                               // to the detector (180 degrees difference).
    if (params.initial_angle < 0.0)
      params.initial_angle = (params.initial_angle) +
                             2.0 * PI; // Make sure the initial angle is not
                                       // negative, between [0,360) degrees.

    new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
    sscanf(new_line, "%lf %lf", &params.angularROI_0,
           &params.angularROI_1); // ANGLES OF INTEREST (projections outside
                                  // this interval will be skipped)

    params.angularROI_0 =
        (params.angularROI_0 - 0.00001) *
        DEG2RAD; // Store the angles of interest in radians, increasing a little
                 // the interval to avoid floating point precision problems
    params.angularROI_1 = (params.angularROI_1 + 0.00001) * DEG2RAD;

    new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
    sscanf(new_line, "%lf",
           &params.SRotAxisD); // SOURCE-TO-ROTATION AXIS DISTANCE (rotation
                               // axis parallel to Z, located between the source
                               // and the detector)
    if (params.SRotAxisD < 0.0 ||
        params.SRotAxisD > params.detector_data[0].sdd) {
      printf("\n\n   !!read_input ERROR!! Invalid source-to-rotation axis "
             "distance! Input: %f (sdd=%f).\n\n\n",
             params.SRotAxisD, params.detector_data[0].sdd);
      throw std::runtime_error("Invalid source-to-rotation axis distance.");
    }

    new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
    sscanf(new_line, "%lf",
           &params.vertical_translation_per_projection); // VERTICAL TRANSLATION
                                                         // BETWEEN PROJECTIONS
                                                         // (HELICAL SCAN)
  }

  // -- Init. [SECTION DOSE DEPOSITION v.2012-12-12] (MC-GPU v.1.3):
  //    Electrons are not transported and therefore we are approximating that
  //    the dose is equal to the KERMA (energy released by the photons alone).
  //    This approximation is acceptable when there is electronic equilibrium
  //    and when the range of the secondary electrons is shorter than the voxel
  //    size. Usually the doses will be acceptable for photon energies below 1
  //    MeV. The dose estimates may not be accurate at the interface of low
  //    density volumes.
  do {
    new_line_ptr = fgets(new_line, 250, file_ptr);
    if (new_line_ptr == NULL) {
      printf(
          "\n\n   !!read_input ERROR!! Input file is not readable or does not "
          "contain the string \'SECTION DOSE DEPOSITION v.2012-12-12\'!!\n");
      throw std::runtime_error("Input file is not readable or does not contain "
                               "the DOSE DEPOSITION section.");
    }

    if (strstr(new_line, "SECTION DOSE DEPOSITION v.2011-02-18") !=
        NULL) // Detect previous version of input file
    {
      printf("\n\n   !!read_input ERROR!! Please update the input file to the "
             "new version of MC-GPU (v1.3)!!\n\n    You simply have to change "
             "the input file text line:\n         [SECTION DOSE DEPOSITION "
             "v.2011-02-18]\n\n    for these two lines:\n         [SECTION "
             "DOSE DEPOSITION v.2012-12-12]\n         NO                       "
             "       # TALLY MATERIAL DOSE? [YES/NO]\n\n");
      throw std::runtime_error(
          "Please update the input file to the new version of MC-GPU (v1.3).");
    }

  } while (strstr(new_line, "SECTION DOSE DEPOSITION v.2012-12-12") ==
           NULL); // Skip comments and empty lines until the section begins

  new_line_ptr =
      fgets_trimmed(new_line, 250,
                    file_ptr); // TALLY MATERIAL DOSE? [YES/NO]  --> turn on/off
                               // the material dose tallied adding the Edep in
                               // each material, independently of the voxels.
  if (0 == strncmp("YE", new_line, 2) || 0 == strncmp("Ye", new_line, 2) ||
      0 == strncmp("ye", new_line, 2)) {
    params.flag_material_dose = 1;
    printf("       Material dose deposition tally ENABLED.\n");
  } else if (0 == strncmp("NO", new_line, 2) ||
             0 == strncmp("No", new_line, 2) ||
             0 == strncmp("no", new_line, 2)) {
    params.flag_material_dose = 0; // -- NO: disabling tally
    printf("       Material dose deposition tally DISABLED.\n");
  } else {
    printf("\n\n   !!read_input ERROR!! Answer YES or NO in the first two line "
           "of \'SECTION DOSE DEPOSITION\' to enable or disable the material "
           "dose and 3D voxel dose tallies.\n                        Input "
           "text: %s\n\n",
           new_line);
    throw std::runtime_error(
        "Invalid input for material dose deposition tally.");
  }

  new_line_ptr =
      fgets_trimmed(new_line, 250, file_ptr); // TALLY 3D VOXEL DOSE? [YES/NO]

  if (0 == strncmp("YE", new_line, 2) || 0 == strncmp("Ye", new_line, 2) ||
      0 == strncmp("ye", new_line, 2)) {
    // -- YES: using the tally
    new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
    trim_name(new_line,
              params.file_dose_output); // OUTPUT DOSE FILE NAME (no spaces)
    new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
    sscanf(new_line, "%hd %hd", &params.dose_ROI_x_min,
           &params.dose_ROI_x_max); // # VOXELS TO TALLY DOSE: X-index min max
                                    // (first voxel has index 1)
    new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
    sscanf(new_line, "%hd %hd", &params.dose_ROI_y_min,
           &params.dose_ROI_y_max); // # VOXELS TO TALLY DOSE: Y-index min max
    new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
    sscanf(new_line, "%hd %hd", &params.dose_ROI_z_min,
           &params.dose_ROI_z_max); // # VOXELS TO TALLY DOSE: Z-index min max

    params.dose_ROI_x_min -= 1;
    params.dose_ROI_x_max -= 1; // -Re-scale input coordinates to have index=0
                                // for the first voxel instead of 1.
    params.dose_ROI_y_min -= 1;
    params.dose_ROI_y_max -= 1;
    params.dose_ROI_z_min -= 1;
    params.dose_ROI_z_max -= 1;

    printf("       3D voxel dose deposition tally ENABLED.\n");
    if (((params.dose_ROI_x_min) > (params.dose_ROI_x_max)) ||
        ((params.dose_ROI_y_min) > (params.dose_ROI_y_max)) ||
        ((params.dose_ROI_z_min) > (params.dose_ROI_z_max)) ||
        (params.dose_ROI_x_min) < 0 || (params.dose_ROI_y_min) < 0 ||
        (params.dose_ROI_z_min) < 0) {
      printf("\n\n   !!read_input ERROR!! The input region-of-interst in "
             "\'SECTION DOSE DEPOSITION\' is not valid: the minimum voxel "
             "index may not be zero or larger than the maximum index.\n");
      printf("                          Input data = X[%d,%d], Y[%d,%d], "
             "Z[%d,%d]\n\n",
             params.dose_ROI_x_min + 1, params.dose_ROI_x_max + 1,
             params.dose_ROI_y_min + 1, params.dose_ROI_y_max + 1,
             params.dose_ROI_z_min + 1,
             params.dose_ROI_z_max +
                 1); // Show ROI with index=1 for the first voxel instead of 0.
      throw std::runtime_error(
          "Invalid region-of-interest for dose deposition.");
    }
    if (((params.dose_ROI_x_min) == (params.dose_ROI_x_max)) &&
        ((params.dose_ROI_y_min) == (params.dose_ROI_y_max)) &&
        ((params.dose_ROI_z_min) == (params.dose_ROI_z_max))) {
      printf("\n\n   !!read_input!! According to the input region-of-interest "
             "in \'SECTION DOSE DEPOSITION\', only the dose in the voxel "
             "(%d,%d,%d) will be tallied.\n\n",
             params.dose_ROI_x_min, params.dose_ROI_y_min,
             params.dose_ROI_z_min);
    }
  } else if (0 == strncmp("NO", new_line, 2) ||
             0 == strncmp("No", new_line, 2) ||
             0 == strncmp("no", new_line, 2)) {
    // -- NO: disabling tally
    printf("       3D voxel dose deposition tally DISABLED.\n");
    params.dose_ROI_x_min = (short int)32500;
    params.dose_ROI_x_max =
        (short int)-32500; // Set absurd values for the ROI to make sure we
                           // never get any dose tallied
    params.dose_ROI_y_min = (short int)32500;
    params.dose_ROI_y_max = (short int)-32500; // (the maximum values for short
                                               // int variables are +-32768)
    params.dose_ROI_z_min = (short int)32500;
    params.dose_ROI_z_max = (short int)-32500;
  } else {
    printf("\n\n   !!read_input ERROR!! Answer YES or NO in the first two line "
           "of \'SECTION DOSE DEPOSITION\' to enable or disable the material "
           "dose and 3D voxel dose tallies.\n                        Input "
           "text: %s\n\n",
           new_line);
    throw std::runtime_error("Invalid input for dose deposition tally.");
  }
  printf("\n");

  // -- Init. [SECTION VOXELIZED GEOMETRY FILE v.2009-11-30]:
  do {
    new_line_ptr = fgets(new_line, 250, file_ptr);
    if (new_line_ptr == NULL) {
      printf("\n\n   !!read_input ERROR!! Input file is not readable or does "
             "not contain the string \'SECTION VOXELIZED GEOMETRY FILE "
             "v.2009-11-30\'!!\n");
      throw std::runtime_error("Input file is not readable or does not contain "
                               "the VOXELIZED GEOMETRY FILE section.");
    }
  } while (strstr(new_line, "SECTION VOXELIZED GEOMETRY FILE v.2009-11-30") ==
           NULL); // Skip comments and empty lines until the section begins
  new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
  trim_name(
      new_line,
      params.file_name_voxels); // VOXEL GEOMETRY FILE (penEasy 2008 format)

  do {
    new_line_ptr = fgets(new_line, 250, file_ptr);
    if (new_line_ptr == NULL) {
      printf("\n\n   !!read_input ERROR!! Input file is not readable or does "
             "not contain the string \'SECTION MATERIAL FILE LIST\'!!\n");
      throw std::runtime_error("Input file is not readable or does not contain "
                               "the MATERIAL FILE LIST section.");
    }
  } while (strstr(new_line, "SECTION MATERIAL") ==
           NULL); // Skip comments and empty lines until the section begins

  int i;
  for (i = 0; i < MAX_MATERIALS; i++) {
    new_line_ptr = fgets_trimmed(new_line, 250, file_ptr);
    if (new_line_ptr == NULL)
      params.file_name_materials[i][0] =
          '\n'; // The input file is allowed to finish
                // without defining all the materials
    else
      trim_name(new_line, params.file_name_materials[i]);
  }
  // [Finish reading input file]

  /////////////////////////////////////////////////////////////////////////////

  // *** Set the rotation that will bring particles from the detector plane to
  // +Y=(0,+1,0) through a rotation around X and around Z (counter-clock):
  double rotX, rotZ, cos_rX, cos_rZ, sin_rX, sin_rZ;
  // rotX = 1.5*PI - acos(source_data[0].direction.z);  // Rotate to +Y =
  // (0,+1,0) --> rotX_0 = 3/2*PI == -PI/2
  rotX = acos(params.source_data[0].direction.z) -
         0.5 * PI; // Rotate to +Y = (0,+1,0) --> rotX_0 =  -PI/2
                   // rotX = 0.5*PI - acos(source_data[0].direction.z);  //
                   // Rotate to +Y = (0,+1,0) --> rotX_0 =  PI/2
  if ((params.source_data[0].direction.x * params.source_data[0].direction.x +
       params.source_data[0].direction.y * params.source_data[0].direction.y) >
      1.0e-8) // == u^2+v^2 > 0
  {
    // rotZ = 0.5*PI -
    // acos(source_data[0].direction.x/sqrt(source_data[0].direction.x*source_data[0].direction.x
    // + source_data[0].direction.y*source_data[0].direction.y));
    if (params.source_data[0].direction.y >= 0.0f)
      rotZ = 0.5 * PI - acos(params.source_data[0].direction.x /
                             sqrt(params.source_data[0].direction.x *
                                      params.source_data[0].direction.x +
                                  params.source_data[0].direction.y *
                                      params.source_data[0].direction.y));
    else
      rotZ = 0.5 * PI - (-acos(params.source_data[0].direction.x /
                               sqrt(params.source_data[0].direction.x *
                                        params.source_data[0].direction.x +
                                    params.source_data[0].direction.y *
                                        params.source_data[0].direction.y)));
  } else
    rotZ = 0.0; // Vector pointing to +Z, do not rotate around Z then.

  // -- Set the rotation matrix RzRx (called inverse because moves from the
  // correct position to the reference at +Y):
  cos_rX = cos(rotX);
  cos_rZ = cos(rotZ);
  sin_rX = sin(rotX);
  sin_rZ = sin(rotZ);

  // Rotation matrix RxRz:
  params.detector_data[0].rot_inv[0] = cos_rZ;
  params.detector_data[0].rot_inv[1] = -sin_rZ;
  params.detector_data[0].rot_inv[2] = 0.0f;
  params.detector_data[0].rot_inv[3] = cos_rX * sin_rZ;
  params.detector_data[0].rot_inv[4] = cos_rX * cos_rZ;
  params.detector_data[0].rot_inv[5] = -sin_rX;
  params.detector_data[0].rot_inv[6] = sin_rX * sin_rZ;
  params.detector_data[0].rot_inv[7] = sin_rX * cos_rZ;
  params.detector_data[0].rot_inv[8] = cos_rX;

  if ((params.source_data[0].direction.y > 0.99999f) &&
      (params.num_projections == 1)) {
    // Simulating a single projection and initial beam pointing to +Y: no
    // rotation needed!!
    params.detector_data[0].rotation_flag = 0;
    params.detector_data[0].corner_min_rotated_to_Y.x = detector_center.x;
    params.detector_data[0].corner_min_rotated_to_Y.y = detector_center.y;
    params.detector_data[0].corner_min_rotated_to_Y.z = detector_center.z;

    printf("       Source pointing to (0,1,0): detector not rotated, initial "
           "location in voxels found faster.\n"); // maximizing code efficiency
                                                  // -> the simulation will be
                                                  // faster than for other
                                                  // angles (but not much).");
  } else { // Rotation needed to set the detector perpendicular to +Y:
    params.detector_data[0].rotation_flag = 1;
    // -- Rotate the detector center to +Y:
    params.detector_data[0].corner_min_rotated_to_Y.x =
        detector_center.x * params.detector_data[0].rot_inv[0] +
        detector_center.y * params.detector_data[0].rot_inv[1] +
        detector_center.z * params.detector_data[0].rot_inv[2];
    params.detector_data[0].corner_min_rotated_to_Y.y =
        detector_center.x * params.detector_data[0].rot_inv[3] +
        detector_center.y * params.detector_data[0].rot_inv[4] +
        detector_center.z * params.detector_data[0].rot_inv[5];
    params.detector_data[0].corner_min_rotated_to_Y.z =
        detector_center.x * params.detector_data[0].rot_inv[6] +
        detector_center.y * params.detector_data[0].rot_inv[7] +
        detector_center.z * params.detector_data[0].rot_inv[8];

    printf("       Rotations from the input direction to +Y [deg]: rotZ = %f , "
           "rotX = %f\n",
           rotZ * RAD2DEG, rotX * RAD2DEG);
  }
  // -- Set the lower corner (minimum) coordinates at the normalized
  // orientation: +Y. The detector has thickness 0.
  params.detector_data[0].corner_min_rotated_to_Y.x =
      params.detector_data[0].corner_min_rotated_to_Y.x -
      0.5 * params.detector_data[0].width_X;
  //  params.detector_data[0].corner_min_rotated_to_Y.y =
  //  params.detector_data[0].corner_min_rotated_to_Y.y;
  params.detector_data[0].corner_min_rotated_to_Y.z =
      params.detector_data[0].corner_min_rotated_to_Y.z -
      0.5 * params.detector_data[0].height_Z;

  params.detector_data[0].center.x =
      params.source_data[0].position.x +
      params.source_data[0].direction.x * params.detector_data[0].sdd;
  params.detector_data[0].center.y =
      params.source_data[0].position.y +
      params.source_data[0].direction.y * params.detector_data[0].sdd;
  params.detector_data[0].center.z =
      params.source_data[0].position.z +
      params.source_data[0].direction.z * params.detector_data[0].sdd;

  /////////////////////////////////////////////////////////////////////////////

  // *** Init the fan beam source model:

  if (1 == params.detector_data[0].rotation_flag) {
    // Initial beam NOT pointing to +Y: rotation is needed to move the sampled
    // vector from (0,1,0) to the given direction!!
    rotX = 0.5 * PI -
           acos(params.source_data[0]
                    .direction.z); // ! Rotation about X: acos(wsrc)==theta,
                                   // theta=90 for alpha=0, ie, +Y.
    rotZ = atan2(params.source_data[0].direction.y,
                 params.source_data[0].direction.x) -
           0.5 * PI; // ! Rotation about Z:  initial phi = 90 (+Y).  [ATAN2(v,u)
                     // = TAN(v/u), with the angle in the correct quadrant.
    cos_rX = cos(rotX);
    cos_rZ = cos(rotZ);
    sin_rX = sin(rotX);
    sin_rZ = sin(rotZ);
    // --Rotation around X (alpha) and then around Z (phi): Rz*Rx (oposite of
    // detector rotation)
    params.source_data[0].rot_fan[0] = cos_rZ;
    params.source_data[0].rot_fan[1] = -cos_rX * sin_rZ;
    params.source_data[0].rot_fan[2] = sin_rX * sin_rZ;
    params.source_data[0].rot_fan[3] = sin_rZ;
    params.source_data[0].rot_fan[4] = cos_rX * cos_rZ;
    params.source_data[0].rot_fan[5] = -sin_rX * cos_rZ;
    params.source_data[0].rot_fan[6] = 0.0f;
    params.source_data[0].rot_fan[7] = sin_rX;
    params.source_data[0].rot_fan[8] = cos_rX;

    printf("       Rotations from +Y to the input direction for the fan beam "
           "source model [deg]: rotZ = %f , rotX = %f\n",
           rotZ * RAD2DEG, rotX * RAD2DEG);
  }

  /////////////////////////////////////////////////////////////////////////////

  // *** Allocate array for the 4 detected images (non-scattered, Compton,
  // Rayleigh, multiple-scatter):
  int pixels_per_image = params.detector_data[0].num_pixels.x *
                         params.detector_data[0].num_pixels.y;
  params.image_bytes = 4 * pixels_per_image * sizeof(unsigned long long int);
  (params.image) = (unsigned long long int *)malloc(params.image_bytes);
  if (params.image == NULL) {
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
    params.voxels_Edep_bytes = num_voxels_ROI * sizeof(ulonglong2);
    (params.voxels_Edep) = (ulonglong2 *)malloc(params.voxels_Edep_bytes);
    if (params.voxels_Edep == NULL) {
      printf("\n\n   !!malloc ERROR!! Not enough memory to allocate %d voxels "
             "for the deposited dose (and uncertainty) array (%f Mbytes)!!\n\n",
             num_voxels_ROI, params.voxels_Edep_bytes / (1024.f * 1024.f));
      throw std::runtime_error(
          "Not enough memory to allocate array for deposited dose.");
    } else {
      printf("       Array for the deposited dose ROI (and uncertainty) "
             "correctly allocated (%d voxels, %f Mbytes)\n",
             num_voxels_ROI, params.voxels_Edep_bytes / (1024.f * 1024.f));
    }
  } else {
    (params.voxels_Edep) = 0;
  }

  // *** Initialize the voxel dose to 0 in the CPU. Not necessary for the CUDA
  // code if dose matrix init. in the GPU global memory using a GPU kernel, but
  // needed if using cudaMemcpy.
  if ((params.dose_ROI_x_max) > -1) {
    memset(params.voxels_Edep, 0,
           params.voxels_Edep_bytes); // Init memory space to 0.
  }

  return;
}

////////////////////////////////////////////////////////////////////////////////
//! Extract a file name from an input text line, trimming the initial blanks,
//! trailing comment (#) and stopping at the first blank (the file name should
//! not contain blanks).
//!
//!       @param[in] input_line   Input sentence with blanks and a trailing
//!       comment
//!       @param[out] file_name   Trimmed file name
////////////////////////////////////////////////////////////////////////////////
void trim_name(char *input_line, char *file_name) {
  int a = 0, b = 0;

  // Discard initial blanks:
  while (' ' == input_line[a]) {
    a++;
  }

  // Read file name until a blank or a comment symbol (#) is found:
  while ((' ' != input_line[a]) && ('#' != input_line[a])) {
    file_name[b] = input_line[a];
    b++;
    a++;
  }

  file_name[b] = '\0'; // Terminate output string
}

////////////////////////////////////////////////////////////////////////////////
//! Read a line of text and trim initial blancks and trailing comments (#).
//!
//!       @param[in] num   Characters to read
//!       @param[in] file_ptr   Pointer to the input file stream
//!       @param[out] trimmed_line   Trimmed line from input file, skipping
//!       empty lines and comments
////////////////////////////////////////////////////////////////////////////////
char *fgets_trimmed(char *trimmed_line, int num, FILE *file_ptr) {
  char new_line[250];
  char *new_line_ptr = NULL;
  int a = 0, b = 0;
  trimmed_line[0] = '\0'; //  Init with a mark that means no file input

  do {
    a = 0;
    b = 0;
    new_line_ptr = fgets(new_line, num, file_ptr); // Read new line
    if (new_line_ptr != NULL) {
      // Discard initial blanks:
      while (' ' == new_line[a]) {
        a++;
      }
      // Read file until a comment symbol (#) or end-of-line are found:
      while (('\n' != new_line[a]) && ('#' != new_line[a])) {
        trimmed_line[b] = new_line[a];
        b++;
        a++;
      }
    }
  } while (
      new_line_ptr != NULL &&
      '\0' ==
          trimmed_line[0]); // Keep reading lines until end-of-file or a line
                            // that is not empty or only comment is found

  trimmed_line[b] = '\0'; // Terminate output string
  return new_line_ptr;
}

////////////////////////////////////////////////////////////////////////////////
//! Read the voxel data and allocate the material and density matrix.
//! Also find and report the maximum density defined in the geometry.
//!
// -- Sample voxel geometry file:
//
//   #  (comment lines...)
//   #
//   #   Voxel order: X runs first, then Y, then Z.
//   #
//   [SECTION VOXELS HEADER v.2008-04-13]
//   411  190  113      No. OF VOXELS IN X,Y,Z
//   5.000e-02  5.000e-02  5.000e-02    VOXEL SIZE (cm) ALONG X,Y,Z
//   1                  COLUMN NUMBER WHERE MATERIAL ID IS LOCATED
//   2                  COLUMN NUMBER WHERE THE MASS DENSITY IS LOCATED
//   1                  BLANK LINES AT END OF X,Y-CYCLES (1=YES,0=NO)
//   [END OF VXH SECTION]
//   1 0.00120479
//   1 0.00120479
//   ...
//
//!       @param[in] file_name_voxels  Name of the voxelized geometry file.
//!       @param[out] density_max  Array with the maximum density for each
//!       material in the voxels.
//!       @param[out] voxel_data   Pointer to a structure containing the voxel
//!       number and size.
//!       @param[out] voxel_mat_dens_ptr   Pointer to the vector with the voxel
//!       materials and densities.
//!       @param[in] dose_ROI_x/y/z_max   Size of the dose ROI: can not be
//!       larger than the total number of voxels in the geometry.
////////////////////////////////////////////////////////////////////////////////
void load_voxels(char *file_name_voxels, float *density_max,
                 struct voxel_struct *voxel_data, float2 **voxel_mat_dens_ptr,
                 unsigned int *voxel_mat_dens_bytes, short int *dose_ROI_x_max,
                 short int *dose_ROI_y_max, short int *dose_ROI_z_max) {
  char new_line[250];
  char *new_line_ptr = NULL;

  if (strstr(file_name_voxels, ".zip") != NULL)
    printf(
        "\n\n    -- WARNING load_voxels! The input voxel file name has the "
        "extension \'.zip\'. Only \'.gz\' compression is allowed!!\n\n"); // !!zlib!!

  gzFile file_ptr = gzopen(
      file_name_voxels, "rb"); // Open the file with zlib: the file can be
                               // compressed with gzip or uncompressed. !!zlib!!

  if (file_ptr == NULL) {
    printf("\n\n   !! fopen ERROR load_voxels!! File %s does not exist!!\n",
           file_name_voxels);
    throw std::runtime_error("Voxel file does not exist.");
  }
  printf("\n    -- Reading voxel file \'%s\':\n", file_name_voxels);
  if (strstr(file_name_voxels, ".gz") == NULL)
    printf("         (note that MC-GPU can also read voxel and material files "
           "compressed with gzip)\n"); // !!zlib!!
  fflush(stdout);
  do {
    new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!

    if (new_line_ptr == NULL) {
      printf("\n\n   !!Reading ERROR load_voxels!! File is not readable or "
             "does not contain the string \'[SECTION VOXELS HEADER\'!!\n");
      throw std::runtime_error("Invalid voxel file format.");
    }
  } while (strstr(new_line, "[SECTION VOXELS") ==
           NULL); // Skip comments and empty lines until the header begins

  float3 voxel_size;
  new_line_ptr =
      gzgets(file_ptr, new_line,
             250); //  !!zlib!!   // Read full line (max. 250 characters).
  sscanf(new_line, "%d %d %d", &voxel_data->num_voxels.x,
         &voxel_data->num_voxels.y, &voxel_data->num_voxels.z);
  new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
  sscanf(new_line, "%f %f %f", &voxel_size.x, &voxel_size.y, &voxel_size.z);
  do {
    new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
    if (new_line_ptr == NULL) {
      printf("\n\n   !!Reading ERROR load_voxels!! File is not readable or "
             "does not contain the string \'[END OF VXH SECTION]\'!!\n");
      throw std::runtime_error("Invalid voxel file format.");
    }
  } while (strstr(new_line, "[END OF VXH SECTION") ==
           NULL); // Skip rest of the header

  // -- Store the size of the voxel bounding box (used in the source function):
  voxel_data->size_bbox.x = voxel_data->num_voxels.x * voxel_size.x;
  voxel_data->size_bbox.y = voxel_data->num_voxels.y * voxel_size.y;
  voxel_data->size_bbox.z = voxel_data->num_voxels.z * voxel_size.z;

  printf("       Number of voxels in the input geometry file: %d x %d x %d =  "
         "%d\n",
         voxel_data->num_voxels.x, voxel_data->num_voxels.y,
         voxel_data->num_voxels.z,
         (voxel_data->num_voxels.x * voxel_data->num_voxels.y *
          voxel_data->num_voxels.z));
  printf("       Size of the input voxels: %f x %f x %f cm  (voxel volume=%f "
         "cm^3)\n",
         voxel_size.x, voxel_size.y, voxel_size.z,
         voxel_size.x * voxel_size.y * voxel_size.z);
  printf("       Voxel bounding box size: %f x %f x %f cm\n",
         voxel_data->size_bbox.x, voxel_data->size_bbox.y,
         voxel_data->size_bbox.z);
  // printf("       The geometry must be given in two columns, with the voxel
  // density in the second column.\n"); printf("       The  X,Y-cycles may, or
  // may not, be separated by blank lines.\n");

  // -- Make sure the input number of voxels in the vox file is compatible with
  // the input dose ROI (ROI assumes first voxel is index 0):
  if ((*dose_ROI_x_max + 1) > (voxel_data->num_voxels.x) ||
      (*dose_ROI_y_max + 1) > (voxel_data->num_voxels.y) ||
      (*dose_ROI_z_max + 1) > (voxel_data->num_voxels.z)) {
    printf("\n       The input region of interest for the dose deposition is "
           "larger than the size of the voxelized geometry:\n");
    *dose_ROI_x_max = min_value(voxel_data->num_voxels.x - 1, *dose_ROI_x_max);
    *dose_ROI_y_max = min_value(voxel_data->num_voxels.y - 1, *dose_ROI_y_max);
    *dose_ROI_z_max = min_value(voxel_data->num_voxels.z - 1, *dose_ROI_z_max);
    printf("       updating the ROI max limits to fit the geometry -> "
           "dose_ROI_max=(%d, %d, %d)\n",
           *dose_ROI_x_max + 1, *dose_ROI_y_max + 1,
           *dose_ROI_z_max +
               1); // Allowing the input of an ROI larger than the voxel volume:
                   // in this case some of the allocated memory will be wasted
                   // but the program will run ok.
  }

  if ((*dose_ROI_x_max + 1) == (voxel_data->num_voxels.x) &&
      (*dose_ROI_y_max + 1) == (voxel_data->num_voxels.y) &&
      (*dose_ROI_z_max + 1) == (voxel_data->num_voxels.z))
    printf("       The voxel dose tally ROI covers the entire voxelized "
           "phantom: the dose to every voxel will be tallied.\n");
  else
    printf("       The voxel dose tally ROI covers only a fraction of the "
           "voxelized phantom: the dose to voxels outside the ROI will not be "
           "tallied.\n");

  // -- Store the inverse of the pixel sides (in cm) to speed up the particle
  // location in voxels.
  voxel_data->inv_voxel_size.x = 1.0f / (voxel_size.x);
  voxel_data->inv_voxel_size.y = 1.0f / (voxel_size.y);
  voxel_data->inv_voxel_size.z = 1.0f / (voxel_size.z);

  // -- Allocate the voxel matrix and store array size:
  *voxel_mat_dens_bytes = sizeof(float2) * (voxel_data->num_voxels.x) *
                          (voxel_data->num_voxels.y) *
                          (voxel_data->num_voxels.z);
  *voxel_mat_dens_ptr = (float2 *)malloc(*voxel_mat_dens_bytes);
  if (*voxel_mat_dens_ptr == NULL) {
    printf("\n\n   !!malloc ERROR load_voxels!! Not enough memory to allocate "
           "%d voxels (%f Mbytes)!!\n\n",
           (voxel_data->num_voxels.x * voxel_data->num_voxels.y *
            voxel_data->num_voxels.z),
           (*voxel_mat_dens_bytes) / (1024.f * 1024.f));
    throw std::runtime_error("Not enough memory to allocate voxels.");
  }
  printf("\n    -- Initializing the voxel material and density vector (%f "
         "Mbytes)...\n",
         (*voxel_mat_dens_bytes) / (1024.f * 1024.f));
  fflush(stdout);

  // -- Read the voxel densities:
  int i, j, k, read_lines = 0, dummy_material, read_items = -99;
  float dummy_density;
  float2 *voxels_ptr = *voxel_mat_dens_ptr;

  for (k = 0; k < MAX_MATERIALS; k++)
    density_max[k] = -999.0f; // Init array with an impossible low density value

  for (k = 0; k < (voxel_data->num_voxels.z); k++) {
    for (j = 0; j < (voxel_data->num_voxels.y); j++) {
      for (i = 0; i < (voxel_data->num_voxels.x); i++) {

        do {
          new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
        } while (('\n' == new_line[0]) || ('\n' == new_line[1]) ||
                 ('#' == new_line[0]) ||
                 ('#' == new_line[1])); // Skip empty lines and comments.
        read_items = sscanf(new_line, "%d %f", &dummy_material,
                            &dummy_density); // Read the next 2 numbers

        if (read_items != 2)
          printf("\n   !!WARNING load_voxels!! Expecting to read 2 items "
                 "(material and density). read_items=%d, read_lines=%d \n",
                 read_items, read_lines);

        if (dummy_material > MAX_MATERIALS) {
          printf("\n\n   !!ERROR load_voxels!! Voxel material number too "
                 "high!! #mat=%d, MAX_MATERIALS=%d, voxel number=%d\n\n",
                 dummy_material, MAX_MATERIALS, read_lines + 1);
          throw std::runtime_error("Voxel material number too high.");
        }
        if (dummy_material < 1) {
          printf("\n\n   !!ERROR load_voxels!! Voxel material number can not "
                 "be zero or negative!! #mat=%d, voxel number=%dd\n\n",
                 dummy_material, read_lines + 1);
          throw std::runtime_error("Invalid voxel material number.");
        }

        if (dummy_density < 1.0e-9f) {
          printf("\n\n   !!ERROR load_voxels!! Voxel density can not be 0 or "
                 "negative: #mat=%d, density=%f, voxel number=%d\n\n",
                 dummy_material, dummy_density, read_lines + 1);
          throw std::runtime_error("Invalid voxel density.");
        }

        if (dummy_density > density_max[dummy_material - 1])
          density_max[dummy_material - 1] =
              dummy_density; // Store maximum density for each material

        (*voxels_ptr).x =
            (float)(dummy_material) +
            0.0001f; // Assign material value as float (the integer value will
                     // be recovered by truncation)
        (*voxels_ptr).y = dummy_density; // Assign density value

        voxels_ptr++; // Move to next voxel

        read_lines++;
      }
    }
  }
  printf("       Total number of voxels read: %d\n", read_lines);
  gzclose(file_ptr); // Close input file    !!zlib!!
}

////////////////////////////////////////////////////////////////////////////////
//! Read the material input files and set the mean free paths and the
//! "linear_interp" structures. Find the material nominal density. Set the
//! Woodcock trick data.
//
// -- Sample material data file (data obtained from the PENELOPE 2006 database
// and models):
//
//    [MATERIAL NAME]
//     Water
//    [NOMINAL DENSITY (g/cm^3)]
//     1.000
//    [NUMBER OF DATA VALUES]
//     4096
//    [MEAN FREE PATHS :: Energy (eV) || Rayleigh | Compton | Photoelectric |
//    Pair-production | TOTAL (cm)]
//     1.00000E+03  7.27451E-01  9.43363E+01  2.45451E-04  1.00000E+35  2.45367E-04
//     5.00000E+03  1.80004E+00  8.35996E+00  2.38881E-02  1.00000E+35  2.35089E-02
//     1.00000E+04  4.34941E+00  6.26746E+00  2.02568E-01  1.00000E+35  1.87755E-01
//     ...
//     #[RAYLEIGH INTERACTIONS (RITA sampling  of atomic form factor from EPDL
//     database)]
//     ...
//     #[COMPTON INTERACTIONS (relativistic impulse model with approximated
//     one-electron analytical profiles)]
//     ...
//
//!       @param[in] file_name_materials    Array with the names of the material
//!       files.
//!       @param[in] density_max   maximum density in the geometry (needed to
//!       set Woodcock trick)
//!       @param[out] density_nominal   Array with the nominal density of the
//!       materials read
//!       @param[out] mfp_table_data   Constant values for the linear
//!       interpolation
//!       @param[out] mfp_table_a_ptr   First element for the linear
//!       interpolation.
//!       @param[out] mfp_table_b_ptr   Second element for the linear
//!       interpolation.
////////////////////////////////////////////////////////////////////////////////
void load_material(char file_name_materials[MAX_MATERIALS][250],
                   float *density_max, float *density_nominal,
                   struct linear_interp *mfp_table_data,
                   float2 **mfp_Woodcock_table_ptr,
                   int *mfp_Woodcock_table_bytes, float3 **mfp_table_a_ptr,
                   float3 **mfp_table_b_ptr, int *mfp_table_bytes,
                   struct rayleigh_struct *rayleigh_table_ptr,
                   struct compton_struct *compton_table_ptr) {
  char new_line[250];
  char *new_line_ptr = NULL;
  int mat, i, bin, input_num_values = 0, input_rayleigh_values = 0,
                   input_num_shells = 0;
  double delta_e = -99999.0;

  // -- Init the number of shells to 0 for all materials
  for (mat = 0; mat < MAX_MATERIALS; mat++)
    compton_table_ptr->noscco[mat] = 0;

  // --Read the material data files:
  printf("\n    -- Reading the material data files (MAX_MATERIALS=%d):\n",
         MAX_MATERIALS);
  for (mat = 0; mat < MAX_MATERIALS; mat++) {
    if ((file_name_materials[mat][0] == '\0') ||
        (file_name_materials[mat][0] == '\n')) //  Empty file name
      continue; // Re-start loop for next material

    printf("         Mat %d: File \'%s\'\n", mat + 1, file_name_materials[mat]);
    //     printf("    -- Reading material file #%d: \'%s\'\n", mat,
    //     file_name_materials[mat]);

    gzFile file_ptr = gzopen(file_name_materials[mat], "rb"); // !!zlib!!
    if (file_ptr == NULL) {
      printf("\n\n   !!fopen ERROR!! File %d \'%s\' does not exist!!\n", mat,
             file_name_materials[mat]);
      throw std::runtime_error("Material file does not exist.");
    }
    do {
      new_line_ptr =
          gzgets(file_ptr, new_line,
                 250); // Read full line (max. 250 characters).   //  !!zlib!!
      if (new_line_ptr == NULL) {
        printf("\n\n   !!Reading ERROR!! File is not readable or does not "
               "contain the string \'[NOMINAL DENSITY\'!!\n");
        throw std::runtime_error("Invalid material file format.");
      }
    } while (strstr(new_line, "[NOMINAL DENSITY") ==
             NULL); // Skip rest of the header

    // Read the material nominal density:
    new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
    sscanf(new_line, "# %f", &density_nominal[mat]);

    if (density_max[mat] > 0) //  Material found in the voxels
    {
      printf("                Nominal density = %f g/cm^3; Max density in "
             "voxels = %f g/cm^3\n",
             density_nominal[mat], density_max[mat]);
    } else //  Material NOT found in the voxels
    {
      printf("                This material is not used in any voxel.\n");

      // Do not lose time reading the data for materials not found in the
      // voxels, except for the first one (needed to determine the size of the
      // input data).
      if (0 == mat)
        density_max[mat] =
            0.01f *
            density_nominal[mat]; // Assign a small but positive density; this
                                  // material will not be used anyway.
      else
        continue; //  Move on to next material
    }

    // --For the first material, set the number of energy values and allocate
    // table arrays:
    new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
    new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
    sscanf(new_line, "# %d", &input_num_values);
    if (0 == mat) {
      mfp_table_data->num_values = input_num_values;
      printf("                Number of energy values in the mean free path "
             "database: %d.\n",
             input_num_values);

      // Allocate memory for the linear interpolation arrays:
      *mfp_Woodcock_table_bytes = sizeof(float2) * input_num_values;
      *mfp_Woodcock_table_ptr =
          (float2 *)malloc(*mfp_Woodcock_table_bytes); // Allocate space for the
                                                       // 2 parameter table
      *mfp_table_bytes = sizeof(float3) * input_num_values * MAX_MATERIALS;
      *mfp_table_a_ptr = (float3 *)malloc(
          *mfp_table_bytes); // Allocate space for the 4 MFP tables
      *mfp_table_b_ptr = (float3 *)malloc(*mfp_table_bytes);
      *mfp_table_bytes = sizeof(float3) * input_num_values * MAX_MATERIALS;

      if (input_num_values > MAX_ENERGYBINS_RAYLEIGH) {
        printf("\n\n   !!load_material ERROR!! Too many energy bins (Input "
               "bins=%d): increase parameter MAX_ENERGYBINS_RAYLEIGH=%d!!\n\n",
               input_num_values, MAX_ENERGYBINS_RAYLEIGH);
        throw std::runtime_error("Too many energy bins in material file.");
      }

      if ((NULL == *mfp_Woodcock_table_ptr) || (NULL == *mfp_table_a_ptr) ||
          (NULL == *mfp_table_b_ptr)) {
        printf("\n\n   !!malloc ERROR!! Not enough memory to allocate the "
               "linear interpolation data: %d bytes!!\n\n",
               (*mfp_Woodcock_table_bytes + 2 * (*mfp_table_bytes)));
        throw std::runtime_error(
            "Not enough memory to allocate linear interpolation data.");
      } else {
        printf("                Linear interpolation data correctly allocated "
               "(%f Mbytes)\n",
               (*mfp_Woodcock_table_bytes + 2 * (*mfp_table_bytes)) /
                   (1024.f * 1024.f));
      }
      for (i = 0; i < input_num_values; i++) {
        (*mfp_Woodcock_table_ptr)[i].x =
            99999999.99f; // Init this array with a huge MFP, the minimum values
                          // are calculated below
      }
    } else // Materials after first
    {
      if (input_num_values != mfp_table_data->num_values) {
        printf("\n\n   !!load_material ERROR!! Incorrect number of energy "
               "values given in material \'%s\': input=%d, expected=%d\n",
               file_name_materials[mat], input_num_values,
               mfp_table_data->num_values);
        throw std::runtime_error(
            "Incorrect number of energy values in material file.");
      }
    }

    // -- Read the mean free paths (and Rayleigh cumulative prob):
    new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
    new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
    double d_energy, d_rayleigh, d_compton, d_photelectric, d_total_mfp, d_pmax,
        e_last = -1.0;

    for (i = 0; i < input_num_values; i++) {

      new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
      sscanf(new_line, "  %le  %le  %le  %le  %le  %le", &d_energy, &d_rayleigh,
             &d_compton, &d_photelectric, &d_total_mfp, &d_pmax);

      // Find and store the minimum total MFP at the current energy, for every
      // material's maximum density:
      float temp_mfp =
          d_total_mfp * (density_nominal[mat]) / (density_max[mat]);
      if (temp_mfp < (*mfp_Woodcock_table_ptr)[i].x)
        (*mfp_Woodcock_table_ptr)[i].x =
            temp_mfp; // Store minimum total mfp [cm]

      // Store the inverse MFP data points with [num_values rows]*[MAX_MATERIALS
      // columns] Scaling the table to the nominal density so that I can
      // re-scale in the kernel to the actual local density:
      (*mfp_table_a_ptr)[i * (MAX_MATERIALS) + mat].x =
          1.0 / (d_total_mfp *
                 density_nominal[mat]); // inverse TOTAL mfp * nominal density
      (*mfp_table_a_ptr)[i * (MAX_MATERIALS) + mat].y =
          1.0 / (d_compton *
                 density_nominal[mat]); // inverse Compton mfp * nominal density
      (*mfp_table_a_ptr)[i * (MAX_MATERIALS) + mat].z =
          1.0 /
          (d_rayleigh *
           density_nominal[mat]); // inverse Rayleigh mfp * nominal density

      rayleigh_table_ptr->pmax[i * (MAX_MATERIALS) + mat] =
          d_pmax; // Store the maximum cumulative probability of atomic form
                  // factor F^2 for

      if (0 == i && 0 == mat) {
        mfp_table_data->e0 =
            d_energy; // Store the first energy of the first material
      }

      if (0 == i) {
        if (fabs(d_energy - mfp_table_data->e0) > 1.0e-9) {
          printf("\n\n   !!load_material ERROR!! Incorrect first energy value "
                 "given in material \'%s\': input=%f, expected=%f\n",
                 file_name_materials[mat], d_energy, mfp_table_data->e0);
          throw std::runtime_error(
              "Incorrect first energy value in material file.");
        }
      } else if (1 == i) {
        delta_e = d_energy - e_last;
      } else if (i > 1) {
        if (((fabs((d_energy - e_last) - delta_e)) / delta_e) >
            0.001) // Tolerate up to a 0.1% relative variation in the delta e
                   // (for each bin) to account for possible precission errors
                   // reading the energy values
        {
          printf(
              "  !!ERROR reading material data!! The energy step between mean "
              "free path values is not constant!!\n      (maybe not enough "
              "decimals given for the energy values)\n      #value = %d, First "
              "delta: %f , New delta: %f, Energy: %f ; Rel.Dif=%f\n",
              i, delta_e, (d_energy - e_last), d_energy,
              ((fabs((d_energy - e_last) - delta_e)) / delta_e));
          throw std::runtime_error(
              "Non-constant energy step in material file.");
        }
      }
      e_last = d_energy;
    }

    if (0 == mat)
      printf("                Lowest energy first bin = %f eV, last bin = %f "
             "eV; bin width = %f eV\n",
             (mfp_table_data->e0), e_last, delta_e);

    // -- Store the inverse of delta energy:
    mfp_table_data->ide = 1.0f / delta_e;

    // -- Store MFP data slope 'b' (.y for Woodcock):
    for (i = 0; i < (input_num_values - 1); i++) {
      bin = i * MAX_MATERIALS +
            mat; // Set current bin, skipping MAX_MATERIALS columns
      (*mfp_table_b_ptr)[bin].x = ((*mfp_table_a_ptr)[bin + MAX_MATERIALS].x -
                                   (*mfp_table_a_ptr)[bin].x) /
                                  delta_e;
      (*mfp_table_b_ptr)[bin].y = ((*mfp_table_a_ptr)[bin + MAX_MATERIALS].y -
                                   (*mfp_table_a_ptr)[bin].y) /
                                  delta_e;
      (*mfp_table_b_ptr)[bin].z = ((*mfp_table_a_ptr)[bin + MAX_MATERIALS].z -
                                   (*mfp_table_a_ptr)[bin].z) /
                                  delta_e;
    }
    // After maximum energy (last bin), assume constant slope:
    (*mfp_table_b_ptr)[(input_num_values - 1) * MAX_MATERIALS + mat] =
        (*mfp_table_b_ptr)[(input_num_values - 2) * MAX_MATERIALS + mat];

    // -- Rescale the 'a' parameter (.x for Woodcock) as if the bin started at
    // energy = 0: we will not have to rescale to the bin minimum energy every
    // time
    for (i = 0; i < input_num_values; i++) {
      d_energy = mfp_table_data->e0 +
                 i * delta_e; // Set current bin lowest energy value
      bin = i * MAX_MATERIALS +
            mat; // Set current bin, skipping MAX_MATERIALS columns
      (*mfp_table_a_ptr)[bin].x =
          (*mfp_table_a_ptr)[bin].x - d_energy * (*mfp_table_b_ptr)[bin].x;
      (*mfp_table_a_ptr)[bin].y =
          (*mfp_table_a_ptr)[bin].y - d_energy * (*mfp_table_b_ptr)[bin].y;
      (*mfp_table_a_ptr)[bin].z =
          (*mfp_table_a_ptr)[bin].z - d_energy * (*mfp_table_b_ptr)[bin].z;
    }

    // -- Reading data for RAYLEIGH INTERACTIONS (RITA sampling  of atomic form
    // factor from EPDL database):
    do {
      new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
      if (gzeof(file_ptr) != 0)                       //  !!zlib!!
      {
        printf("\n\n   !!End-of-file ERROR!! Rayleigh data not found: \"#[DATA "
               "VALUES...\" in file \'%s\'. Last line read: %s\n\n",
               file_name_materials[mat], new_line);
        throw std::runtime_error("Rayleigh data not found.");
      }
    } while (strstr(new_line, "[DATA VALUES") ==
             NULL); // Skip all lines until this text is found

    new_line_ptr = gzgets(
        file_ptr, new_line,
        250); // Read the number of data points in Rayleigh     //  !!zlib!!
    sscanf(new_line, "# %d", &input_rayleigh_values);

    if (input_rayleigh_values != NP_RAYLEIGH) {
      printf("\n\n   !!ERROR!! The number of values for Rayleigh sampling is "
             "different than the allocated space: input=%d, NP_RAYLEIGH=%d. "
             "File=\'%s\'\n",
             input_rayleigh_values, NP_RAYLEIGH, file_name_materials[mat]);
      throw std::runtime_error("Incorrect number of Rayleigh sampling values.");
    }
    new_line_ptr =
        gzgets(file_ptr, new_line,
               250); // Comment line:  #[SAMPLING DATA FROM COMMON/CGRA/: X, P,
                     // A, B, ITL, ITU]     //  !!zlib!!
    for (i = 0; i < input_rayleigh_values; i++) {
      int itlco_tmp, ituco_tmp;
      bin = NP_RAYLEIGH * mat + i;

      new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
      sscanf(new_line, "  %e  %e  %e  %e  %d  %d",
             &(rayleigh_table_ptr->xco[bin]), &(rayleigh_table_ptr->pco[bin]),
             &(rayleigh_table_ptr->aco[bin]), &(rayleigh_table_ptr->bco[bin]),
             &itlco_tmp, &ituco_tmp);

      rayleigh_table_ptr->itlco[bin] = (unsigned char)itlco_tmp;
      rayleigh_table_ptr->ituco[bin] = (unsigned char)ituco_tmp;
    }
    //  printf("    -- Rayleigh sampling data read. Input values =
    //  %d\n",input_rayleigh_values);

    // -- Reading COMPTON INTERACTIONS data (relativistic impulse model with
    // approximated one-electron analytical profiles):
    do {
      new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
      if (gzeof(file_ptr) != 0)                       //  !!zlib!!
      {
        printf("\n\n   !!End-of-file ERROR!! Compton data not found: \"[NUMBER "
               "OF SHELLS]\" in file \'%s\'. Last line read: %s\n\n",
               file_name_materials[mat], new_line);
        throw std::runtime_error("Compton data not found.");
      }
    } while (strstr(new_line, "[NUMBER OF SHELLS") ==
             NULL); // Skip all lines until this text is found
    new_line_ptr = gzgets(file_ptr, new_line, 250);
    sscanf(new_line, "# %d", &input_num_shells); // Read the NUMBER OF SHELLS
    if (input_num_shells > MAX_SHELLS) {
      printf("\n\n   !!ERROR!! Too many shells for Compton interactions in "
             "file \'%s\': input=%d, MAX_SHELLS=%d\n",
             file_name_materials[mat], input_num_shells, MAX_SHELLS);
      throw std::runtime_error("Too many shells for Compton interactions.");
    }
    compton_table_ptr->noscco[mat] =
        input_num_shells; // Store number of shells for this material in
                          // structure
    new_line_ptr = gzgets(file_ptr, new_line,
                          250); // Comment line:  #[SHELL INFORMATION FROM
                                // COMMON/CGCO/: FCO, UICO, FJ0, KZCO, KSCO]
    int kzco_dummy, ksco_dummy;
    for (i = 0; i < input_num_shells; i++) {

      bin = mat + i * MAX_MATERIALS;

      new_line_ptr = gzgets(file_ptr, new_line, 250); //  !!zlib!!
      sscanf(new_line, " %e  %e  %e  %d  %d", &(compton_table_ptr->fco[bin]),
             &(compton_table_ptr->uico[bin]), &(compton_table_ptr->fj0[bin]),
             &kzco_dummy, &ksco_dummy);
    }

    gzclose(file_ptr); // Material data read. Close the current material input
                       // file.           //  !!zlib!!

  } // ["for" loop: continue with next material]

  // -- Store Woodcock MFP slope in component '.y':
  for (i = 0; i < (mfp_table_data->num_values - 1); i++)
    (*mfp_Woodcock_table_ptr)[i].y =
        ((*mfp_Woodcock_table_ptr)[i + 1].x - (*mfp_Woodcock_table_ptr)[i].x) /
        delta_e;

  // -- Rescale the first parameter in component .x for Woodcock
  for (i = 0; i < mfp_table_data->num_values; i++) {
    (*mfp_Woodcock_table_ptr)[i].x =
        (*mfp_Woodcock_table_ptr)[i].x -
        (mfp_table_data->e0 + i * delta_e) * (*mfp_Woodcock_table_ptr)[i].y;
  }
}

////////////////////////////////////////////////////////////////////////////////
//! Report the tallied image in ASCII and binary form (32-bit floats).
//! Separate images for primary and scatter radiation are generated.
//!
//!
//!       @param[in] file_name_output   File where tallied image is reported
//!       @param[in] detector_data   Detector description read from the input
//!       file (pointer to detector_struct)
//!       @param[in] image  Tallied image (in meV per pixel)
//!       @param[in] time_elapsed   Time elapsed during the main loop execution
//!       (in seconds)
//!       @param[in] total_histories   Total number of x-rays simulated
////////////////////////////////////////////////////////////////////////////////
int report_image(char *file_name_output, int r_output_proj_type,
                 struct detector_struct *detector_data,
                 struct source_struct *source_data, float mean_energy_spectrum,
                 unsigned long long int *image, double time_elapsed,
                 unsigned long long int total_histories, int current_projection,
                 int num_projections, double D_angle, double initial_angle) {

  //  -Find current angle
  double current_angle = initial_angle + current_projection * D_angle;

  // -- Report data:
  printf("\n\n          *** IMAGE TALLY PERFORMANCE REPORT ***\n");

  if (num_projections != 1) // Output the projection angle when simulating a CT:
  {
    printf("              CT projection %d of %d: angle from X axis = %lf \n",
           current_projection + 1, num_projections, current_angle * RAD2DEG);
  }

  printf("              Simulated x rays:    %lld\n", total_histories);
  printf("              Simulation time [s]: %.2f\n", time_elapsed);
  if (time_elapsed > 0.000001)
    printf("              Speed [x-rays/s]:    %.2f\n\n",
           ((double)total_histories) / time_elapsed);

  const double SCALE =
      1.0 / SCALE_eV; // conversion to eV using the inverse of the constant used
                      // in the "tally_image" kernel function (defined in the
                      // header file)
  const double NORM = SCALE * detector_data[0].inv_pixel_size_X *
                      detector_data[0].inv_pixel_size_Z /
                      ((double)total_histories); // ==> [eV/cm^2 per history]
  int pixels_per_image =
      (detector_data[0].num_pixels.x * detector_data[0].num_pixels.y);

  printf("output_proj_type: %d\n", r_output_proj_type);
  printf("%s\n", file_name_output);

  // -- ASCII output:
  if (r_output_proj_type & 0x0010) {
    double energy_noScatter, energy_compton, energy_rayleigh,
        energy_multiscatter;
    double energy_integral =
        0.0; // Integrate (add) the energy in the image pixels [meV]
    double maximum_energy_pixel = -100.0; // Find maximum pixel signal
    int maximum_energy_pixel_x = 0, maximum_energy_pixel_y = 0,
        maximum_energy_pixel_number = 0;

    FILE *file_ptr = fopen(file_name_output, "w");

    if (file_ptr == NULL) {
      printf(
          "\n\n   !!fopen ERROR report_image!! File %s can not be opened!!\n",
          file_name_output);
      throw std::runtime_error("report_image file can not be opened.");
    }

    fprintf(file_ptr, "# \n");
    fprintf(file_ptr, "#     "
                      "********************************************************"
                      "*********************\n");
    fprintf(file_ptr, "#     ***         MC-GPU, version 1.3 "
                      "(http://code.google.com/p/mcgpu/)         ***\n");
    fprintf(file_ptr, "#     ***                                               "
                      "                        ***\n");
    fprintf(file_ptr, "#     ***                     Andreu Badal "
                      "(Andreu.Badal-Soler@fda.hhs.gov)     ***\n");
    fprintf(file_ptr, "#     "
                      "********************************************************"
                      "*********************\n");
    fprintf(file_ptr, "# \n");
    fprintf(file_ptr, "#  *** SIMULATION IN THE GPU USING CUDA ***\n");
    fprintf(file_ptr, "#\n");
    fprintf(file_ptr, "#  Image created counting the energy arriving at each "
                      "pixel: ideal energy integrating detector.\n");
    fprintf(file_ptr,
            "#  Pixel value units: eV/cm^2 per history (energy fluence).\n");

    if (num_projections !=
        1) // Output the projection angle when simulating a CT:
    {
      fprintf(file_ptr, "#  CT projection %d of %d: angle from X axis = %lf \n",
              current_projection + 1, num_projections, current_angle * RAD2DEG);
    }

    fprintf(file_ptr,
            "#  Focal spot position = (%.8f,%.8f,%.8f), cone beam direction = "
            "(%.8f,%.8f,%.8f)\n",
            source_data[current_projection].position.x,
            source_data[current_projection].position.y,
            source_data[current_projection].position.z,
            source_data[current_projection].direction.x,
            source_data[current_projection].direction.y,
            source_data[current_projection].direction.z);

    fprintf(file_ptr, "#  Pixel size:  %lf x %lf = %lf cm^2\n",
            1.0 / (double)(detector_data[0].inv_pixel_size_X),
            1.0 / (double)(detector_data[0].inv_pixel_size_Z),
            1.0 / (double)(detector_data[0].inv_pixel_size_X *
                           detector_data[0].inv_pixel_size_Z));

    fprintf(file_ptr, "#  Number of pixels in X and Z:  %d  %d\n",
            detector_data[0].num_pixels.x, detector_data[0].num_pixels.y);
    fprintf(file_ptr, "#  (X rows given first, a blank line separates the "
                      "different Z values)\n");
    fprintf(file_ptr, "# \n");
    fprintf(file_ptr,
            "#  [NON-SCATTERED] [COMPTON] [RAYLEIGH] [MULTIPLE-SCATTING]\n");
    fprintf(file_ptr,
            "# ==========================================================\n");

    int i, j;
    int pixel = 0;
    double noScatter_integral = 0.0;
    double compton_integral = 0.0;
    double rayleigh_integral = 0.0;
    double multiscatter_integral = 0.0;
    for (j = 0; j < detector_data[0].num_pixels.y; j++) {
      for (i = 0; i < detector_data[0].num_pixels.x; i++) {
        energy_noScatter = (double)(image[pixel]);
        energy_compton = (double)(image[pixel + pixels_per_image]);
        energy_rayleigh = (double)(image[pixel + 2 * pixels_per_image]);
        energy_multiscatter = (double)(image[pixel + 3 * pixels_per_image]);

        // -- Write the results in an external file; the image corresponding to
        // all particles not written: it has to be infered adding all images
        fprintf(file_ptr, "%.8lf %.8lf %.8lf %.8lf\n", NORM * energy_noScatter,
                NORM * energy_compton, NORM * energy_rayleigh,
                NORM * energy_multiscatter);

        register double total_energy_pixel =
            energy_noScatter + energy_compton + energy_rayleigh +
            energy_multiscatter; // Find and report the pixel with maximum
                                 // signal
        if (total_energy_pixel > maximum_energy_pixel) {
          maximum_energy_pixel = total_energy_pixel;
          maximum_energy_pixel_x = i;
          maximum_energy_pixel_y = j;
          maximum_energy_pixel_number = pixel;
        }
        energy_integral +=
            total_energy_pixel; // Count total energy in the whole image
        noScatter_integral += energy_noScatter;
        compton_integral += energy_compton;
        rayleigh_integral += energy_rayleigh;
        multiscatter_integral += energy_multiscatter;

        pixel++; // Move to next pixel
      }
      fprintf(file_ptr, "\n"); // Separate rows with an empty line for
                               // visualization with gnuplot.
    }

    fprintf(file_ptr, "#   *** Simulation REPORT: ***\n");
    fprintf(file_ptr,
            "#       Fraction of energy detected (over the mean energy of the "
            "spectrum): %.3lf%%\n",
            100.0 * SCALE * (energy_integral / (double)(total_histories)) /
                (double)(mean_energy_spectrum));
    fprintf(file_ptr,
            "#       Maximum energy detected in pixel %i: (x,y)=(%i,%i) -> "
            "pixel value = %lf eV/cm^2\n",
            maximum_energy_pixel_number, maximum_energy_pixel_x,
            maximum_energy_pixel_y, NORM * maximum_energy_pixel);
    fprintf(file_ptr, "#       Simulated x rays:    %lld\n", total_histories);
    fprintf(file_ptr, "#       Simulation time [s]: %.2f\n", time_elapsed);
    if (time_elapsed > 0.000001)
      fprintf(file_ptr, "#       Speed [x-rays/sec]:  %.2f\n\n",
              ((double)total_histories) / time_elapsed);

    fprintf(file_ptr, "#        Scattering Ratio :\n");
    fprintf(file_ptr, "#        Compton:      %.3lf%%\n",
            100.0 * compton_integral / energy_integral);
    fprintf(file_ptr, "#        Rayleigh:     %.3lf%%\n",
            100.0 * rayleigh_integral / energy_integral);
    fprintf(file_ptr, "#        Multiscatter: %.3lf%%\n",
            100.0 * multiscatter_integral / energy_integral);
    fprintf(file_ptr, "#        Summary:      %.3lf%%\n",
            100.0 * (1 - noScatter_integral / energy_integral));

    fclose(file_ptr); // Close output file and flush stream

    printf("              Fraction of initial energy arriving at the detector "
           "(over the mean energy of the spectrum):  %.3lf%%\n",
           100.0 * SCALE * (energy_integral / (double)(total_histories)) /
               (double)(mean_energy_spectrum));
    printf("              Maximum energy detected in pixel %i: (x,y)=(%i,%i). "
           "Maximum pixel value = %lf eV/cm^2\n\n",
           maximum_energy_pixel_number, maximum_energy_pixel_x,
           maximum_energy_pixel_y, NORM * maximum_energy_pixel);
    fflush(stdout);
  }

  // -- Binary output:
  if (r_output_proj_type & 0x0001) {
    float energy_float;
    char file_binary[250];
    strncpy(file_binary, file_name_output, 250);
    strcat(file_binary, ".raw"); // !!BINARY!!
    std::fstream file_binary_ptr(file_binary, std::ios::out | std::ios::binary);
    if (!file_binary_ptr.is_open()) {
      printf("\n\n   !!fopen ERROR report_image!! Binary file %s can not be "
             "opened for writing!!\n",
             file_binary);
      throw std::runtime_error(
          "report_image binary file can not be opened for writing.");
    }

    int i;

    double noScatter_integral = 0.0;
    double compton_integral = 0.0;
    double rayleigh_integral = 0.0;
    double multiscatter_integral = 0.0;
    float *tmp = new float[pixels_per_image * 4 + 4];
    memset(tmp, 0, pixels_per_image * 4 * sizeof(float));

    for (i = 0; i < pixels_per_image; i++) {
      energy_float = (float)(NORM * (double)(image[i])); // Non-scattered image
      noScatter_integral += energy_float;
      tmp[i] = energy_float;
    }
    for (i = 0; i < pixels_per_image; i++) {

      energy_float =
          (float)(NORM *
                  (double)(image[i + pixels_per_image])); // Compton image
      compton_integral += energy_float;
      tmp[i + pixels_per_image] = energy_float;
    }
    for (i = 0; i < pixels_per_image; i++) {
      energy_float =
          (float)(NORM *
                  (double)(image[i + 2 * pixels_per_image])); // Rayleigh image
      rayleigh_integral += energy_float;
      tmp[i + 2 * pixels_per_image] = energy_float;
    }
    for (i = 0; i < pixels_per_image; i++) {
      energy_float =
          (float)(NORM *
                  (double)(image[i +
                                 3 * pixels_per_image])); // Multiple-scatter
                                                          // image
      multiscatter_integral += energy_float;
      tmp[i + 3 * pixels_per_image] = energy_float;
    }

    double energy_intergral = noScatter_integral + compton_integral +
                              rayleigh_integral + multiscatter_integral;
    float noScatter_ratio = (float)(noScatter_integral / energy_intergral);
    float compton_ratio = (float)(compton_integral / energy_intergral);
    float rayleigh_ratio = (float)(rayleigh_integral / energy_intergral);
    float multiscatter_ratio =
        (float)(multiscatter_integral / energy_intergral);
    tmp[4 * pixels_per_image] = noScatter_ratio;
    tmp[4 * pixels_per_image + 1] = compton_ratio;
    tmp[4 * pixels_per_image + 2] = rayleigh_ratio;
    tmp[4 * pixels_per_image + 3] = multiscatter_ratio;

    file_binary_ptr.write(reinterpret_cast<char *>(tmp),
                          (4 * pixels_per_image + 4) * sizeof(float));
    file_binary_ptr.close();
    delete[] tmp;
  }

  return 0; // Report could return not 0 to continue the simulation...
}
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
//! Report the total tallied 3D voxel dose deposition for all projections.
//! The voxel doses in the input ROI and their respective uncertainties are
//! reported in binary form (32-bit floats) in two separate .raw files. The dose
//! in a single plane at the level of the focal spot is also reported in ASCII
//! format for simple visualization with GNUPLOT. The total dose deposited in
//! each different material is reported to the standard output. The material
//! dose is calculated adding the energy deposited in the individual voxels
//! within the dose ROI, and dividing by the total mass of the material in the
//! ROI.
//!
//!       @param[in] file_dose_output   File where tallied image is reported
//!       @param[in] detector_data   Detector description read from the input
//!       file (pointer to detector_struct)
//!       @param[in] image  Tallied image (in meV per pixel)
//!       @param[in] time_elapsed   Time elapsed during the main loop execution
//!       (in seconds)
//!       @param[in] total_histories   Total number of x-rays simulated
//!       @param[in] source_data   Data required to compute the voxel plane to
//!       report in ASCII format: Z at the level of the source, 1st projection
////////////////////////////////////////////////////////////////////////////////
int report_voxels_dose(char *file_dose_output, int num_projections,
                       struct voxel_struct *voxel_data, float2 *voxel_mat_dens,
                       ulonglong2 *voxels_Edep,
                       double time_total_MC_init_report,
                       unsigned long long int total_histories,
                       short int dose_ROI_x_min, short int dose_ROI_x_max,
                       short int dose_ROI_y_min, short int dose_ROI_y_max,
                       short int dose_ROI_z_min, short int dose_ROI_z_max,
                       struct source_struct *source_data) {

  printf("\n\n          *** VOXEL ROI DOSE TALLY REPORT ***\n\n");

  FILE *file_ptr = fopen(file_dose_output, "w");
  if (file_ptr == NULL) {
    printf("\n\n   !!fopen ERROR report_voxels_dose!! File %s can not be "
           "opened!!\n",
           file_dose_output);
    throw std::runtime_error("report_voxels_dose file can not be opened.");
  }

  // -- Binary output:                                         // !!BINARY!!
  char file_binary_mean[250], file_binary_sigma[250];
  strncpy(file_binary_mean, file_dose_output, 250);
  strcat(file_binary_mean, ".raw");
  strncpy(file_binary_sigma, file_dose_output, 250);
  strcat(file_binary_sigma, "_2sigma.raw");
  FILE *file_binary_mean_ptr = fopen(file_binary_mean, "w");   // !!BINARY!!
  FILE *file_binary_sigma_ptr = fopen(file_binary_sigma, "w"); // !!BINARY!!
  if (file_binary_mean_ptr == NULL) {
    printf("\n\n   !!fopen ERROR report_voxels_dose!! Binary file %s can not "
           "be opened!!\n",
           file_dose_output);
    throw std::runtime_error(
        "report_voxels_dose binary file can not be opened for writing.");
  }

  int DX = dose_ROI_x_max - dose_ROI_x_min + 1,
      DY = dose_ROI_y_max - dose_ROI_y_min + 1,
      DZ = dose_ROI_z_max - dose_ROI_z_min + 1;

  // -- Calculate the dose plane that will be output as ASCII text:
  int z_plane_dose =
      (int)(source_data[0].position.z * voxel_data->inv_voxel_size.z +
            0.00001f); // Select voxel plane at the level of the source, 1st
                       // projections
  if ((z_plane_dose < dose_ROI_z_min) || (z_plane_dose > dose_ROI_z_max))
    z_plane_dose = (dose_ROI_z_max + dose_ROI_z_min) / 2;

  int z_plane_dose_ROI = z_plane_dose - dose_ROI_z_min;

  printf(
      "              Reporting the 3D voxel dose distribution as binary floats "
      "in the .raw file, and the 2D dose for Z plane %d as ASCII text.\n",
      z_plane_dose);
  //   printf("              Also reporting the dose to each material inside the
  //   input ROI adding the energy deposited in each individual voxel\n");
  //   printf("              (these material dose results will be equal to the
  //   materials dose tally below if the ROI covers all the voxels).\n");

  fprintf(file_ptr, "# \n");
  fprintf(file_ptr, "#     "
                    "**********************************************************"
                    "*******************\n");
  fprintf(file_ptr, "#     ***         MC-GPU, version 1.3 "
                    "(http://code.google.com/p/mcgpu/)         ***\n");
  fprintf(file_ptr, "#     ***                                                 "
                    "                      ***\n");
  fprintf(file_ptr, "#     ***                     Andreu Badal "
                    "(Andreu.Badal-Soler@fda.hhs.gov)     ***\n");
  fprintf(file_ptr, "#     "
                    "**********************************************************"
                    "*******************\n");
  fprintf(file_ptr, "# \n");
#ifdef USING_CUDA
  fprintf(file_ptr, "#  *** SIMULATION IN THE GPU USING CUDA ***\n");
#else
  fprintf(file_ptr, "#  *** SIMULATION IN THE CPU ***\n");
#endif
  fprintf(file_ptr, "#\n");

  // Report only one dose plane in ASCII, all the other data in binary only:

  fprintf(file_ptr, "#\n");
  fprintf(
      file_ptr,
      "#  3D dose deposition map (and dose uncertainty) created tallying the "
      "energy deposited by photons inside each voxel of the input geometry.\n");
  fprintf(file_ptr, "#  Electrons were not transported and therefore we are "
                    "approximating that the dose is equal to the KERMA (energy "
                    "released by the photons alone).\n");
  fprintf(file_ptr, "#  This approximation is acceptable when there is "
                    "electronic equilibrium and when the range of the "
                    "secondary electrons is shorter than the voxel size.\n");
  fprintf(file_ptr, "#  Usually the doses will be acceptable for photon "
                    "energies below 1 MeV. The dose estimates may not be "
                    "accurate at the interface of low density volumes.\n");
  fprintf(file_ptr, "#\n");
  fprintf(file_ptr, "#  The 3D dose deposition is reported in binary form in "
                    "the .raw files (data given as 32-bit floats). \n");
  fprintf(file_ptr,
          "#  To reduce the memory use and the reporting time this text output "
          "reports only the 2D dose at the Z plane at the level\n");
  fprintf(file_ptr,
          "#  of the source focal spot: z_coord = %d (z_coord in ROI = %d)\n",
          z_plane_dose, z_plane_dose_ROI);
  fprintf(file_ptr, "#\n");
  fprintf(file_ptr, "#  The total dose deposited in each different material is "
                    "reported to the standard output.\n");
  fprintf(file_ptr, "#  The dose is calculated adding the energy deposited in "
                    "the individual voxels within the dose ROI and dividing by "
                    "the total mass of the material in the ROI.\n");
  fprintf(file_ptr, "#\n");
  fprintf(file_ptr, "#\n");
  fprintf(file_ptr, "#  Voxel size:  %lf x %lf x %lf = %lf cm^3\n",
          1.0 / (double)(voxel_data->inv_voxel_size.x),
          1.0 / (double)(voxel_data->inv_voxel_size.y),
          1.0 / (double)(voxel_data->inv_voxel_size.z),
          1.0 / (double)(voxel_data->inv_voxel_size.x *
                         voxel_data->inv_voxel_size.y *
                         voxel_data->inv_voxel_size.z));
  fprintf(file_ptr, "#  Number of voxels in the reported region of interest "
                    "(ROI) X, Y and Z:\n");
  fprintf(file_ptr, "#      %d  %d  %d\n", DX, DY, DZ);
  fprintf(file_ptr,
          "#  Coordinates of the ROI inside the voxel volume = X[%d,%d], "
          "Y[%d,%d], Z[%d,%d]\n",
          dose_ROI_x_min + 1, dose_ROI_x_max + 1, dose_ROI_y_min + 1,
          dose_ROI_y_max + 1, dose_ROI_z_min + 1,
          dose_ROI_z_max +
              1); // Show ROI with index=1 for the first voxel instead of 0.
  fprintf(file_ptr, "#\n");
  fprintf(file_ptr, "#  Voxel dose units: eV/g per history\n");
  fprintf(file_ptr,
          "#  X rows given first, then Y, then Z. One blank line separates the "
          "different Y, and two blanks the Z values (GNUPLOT format).\n");
  fprintf(file_ptr,
          "#  The dose distribution is also reported with binary FLOAT values "
          "(.raw file) for easy visualization in ImageJ.\n");
  fprintf(file_ptr, "# \n");
  fprintf(file_ptr, "#    [DOSE]   [2*standard_deviation]\n");
  fprintf(file_ptr, "# =====================================\n");
  fflush(file_ptr);

  double voxel_dose, max_voxel_dose = -1.0, max_voxel_dose_std_dev = -1.0;

  int max_dose_voxel_geometry = 0, max_voxel_dose_x = -1, max_voxel_dose_y = -1,
      max_voxel_dose_z = -1;
  unsigned long long int total_energy_deposited = 0;
  double
      inv_SCALE_eV =
          1.0 /
          SCALE_eV, // conversion to eV using the inverse of the constant used
                    // in the tally function (defined in the header file).
      inv_N = 1.0 / (double)(total_histories *
                             ((unsigned long long int)num_projections));

  register int i, j, k, voxel = 0;

  double mat_Edep[MAX_MATERIALS], mat_Edep2[MAX_MATERIALS],
      mat_mass_ROI[MAX_MATERIALS]; // Arrays with the total energy, energy
                                   // squared and mass of each material inside
                                   // the ROI (mass and dose outside the ROI was
                                   // not tallied).
  unsigned int mat_voxels[MAX_MATERIALS];
  for (i = 0; i < MAX_MATERIALS; i++) {
    mat_Edep[i] = 0.0;
    mat_Edep2[i] = 0.0;
    mat_mass_ROI[i] = 0.0;
    mat_voxels[i] = 0;
  }

  double voxel_volume = 1.0 / (((double)voxel_data->inv_voxel_size.x) *
                               ((double)voxel_data->inv_voxel_size.y) *
                               ((double)voxel_data->inv_voxel_size.z));

  for (k = 0; k < DZ; k++) {
    for (j = 0; j < DY; j++) {
      for (i = 0; i < DX; i++) {
        register int voxel_geometry =
            (i + dose_ROI_x_min) +
            (j + dose_ROI_y_min) * voxel_data->num_voxels.x +
            (k + dose_ROI_z_min) * voxel_data->num_voxels.x *
                voxel_data->num_voxels.y;
        register double inv_voxel_mass =
            1.0 / (voxel_mat_dens[voxel_geometry].y * voxel_volume);

        register int mat_number = (int)(voxel_mat_dens[voxel_geometry].x) -
                                  1; // Material number, starting at 0.
        mat_mass_ROI[mat_number] +=
            voxel_mat_dens[voxel_geometry].y *
            voxel_volume; // Estimate mass and energy deposited in this material
        mat_Edep[mat_number] +=
            (double)voxels_Edep[voxel].x; // Using doubles to avoid overflow
        mat_Edep2[mat_number] += (double)voxels_Edep[voxel].y;
        mat_voxels[mat_number]++; // Count voxels made of this material

        // Optional code to eliminate dose deposited in air (first material).
        // Sometimes useful for visualization (dose to air irrelevant, noisy)
        //   if (voxel_mat_dens[voxel_geometry].x < 1.1f)
        //   {
        //     voxels_Edep[voxel].x = 0.0f;
        //     voxels_Edep[voxel].y = 0.0f;
        //   }

        // -- Convert total energy deposited to dose [eV/gram] per history:
        voxel_dose = ((double)voxels_Edep[voxel].x) * inv_N * inv_voxel_mass *
                     inv_SCALE_eV; // [dose == Edep * voxel_volume /
                                   // voxel_density / N_hist]
        total_energy_deposited += voxels_Edep[voxel].x;

        register double voxel_std_dev =
            (((double)voxels_Edep[voxel].y) * inv_N * inv_SCALE_eV *
                 inv_voxel_mass -
             voxel_dose * voxel_dose) *
            inv_N; // [sigma = (<Edep^2> - <Edep>^2) / N_hist]
        if (voxel_std_dev > 0.0)
          voxel_std_dev = sqrt(voxel_std_dev);

        if (voxel_dose > max_voxel_dose) {
          // Find the voxel that has the maximum dose:
          max_voxel_dose = voxel_dose;
          max_voxel_dose_std_dev = voxel_std_dev;
          max_voxel_dose_x = i + dose_ROI_x_min;
          max_voxel_dose_y = j + dose_ROI_y_min;
          max_voxel_dose_z = k + dose_ROI_z_min;
          max_dose_voxel_geometry = voxel_geometry;
        }

        // Report only one dose plane in ASCII:
        if (k == z_plane_dose_ROI)
          fprintf(file_ptr, "%.6lf %.6lf\n", voxel_dose, 2.0 * voxel_std_dev);

        float voxel_dose_float =
            (float)voxel_dose; // After dividing by the number of histories I
                               // can report FLOAT bc the number of significant
                               // digits will be low.
        float voxel_sigma_float = 2.0f * (float)(voxel_std_dev);

        fwrite(
            &voxel_dose_float, sizeof(float), 1,
            file_binary_mean_ptr); // Write dose data in a binary file that can
                                   // be easyly open in imageJ.   !!BINARY!!
        fwrite(&voxel_sigma_float, sizeof(float), 1, file_binary_sigma_ptr);

        voxel++;
      }
      if (k == z_plane_dose_ROI)
        fprintf(file_ptr, "\n"); // Separate Ys with an empty line for
                                 // visualization with gnuplot.
    }
    if (k == z_plane_dose_ROI)
      fprintf(file_ptr, "\n"); // Separate Zs.
  }

  fprintf(file_ptr, "#   ****** DOSE REPORT: TOTAL SIMULATION PERFORMANCE FOR "
                    "ALL PROJECTIONS ******\n");
  fprintf(file_ptr, "#       Total number of simulated x rays: %lld\n",
          total_histories * ((unsigned long long int)num_projections));
  fprintf(file_ptr, "#       Simulated x rays per projection:  %lld\n",
          total_histories);
  fprintf(file_ptr, "#       Total simulation time [s]:  %.2f\n",
          time_total_MC_init_report);
  if (time_total_MC_init_report > 0.000001)
    fprintf(
        file_ptr, "#       Total speed [x-rays/s]:  %.2f\n",
        (double)(total_histories * ((unsigned long long int)num_projections)) /
            time_total_MC_init_report);

  fprintf(
      file_ptr,
      "\n#       Total energy absorved inside the dose ROI: %.5lf keV/hist\n\n",
      0.001 * ((double)total_energy_deposited) * inv_N * inv_SCALE_eV);

  // Output data to standard input:
  printf("\n              Total energy absorved inside the dose deposition "
         "ROI: %.5lf keV/hist\n",
         0.001 * ((double)total_energy_deposited) * inv_N * inv_SCALE_eV);
  register double voxel_mass_max_dose =
      voxel_volume * voxel_mat_dens[max_dose_voxel_geometry].y;
  printf("              Maximum voxel dose (+-2 sigma): %lf +- %lf eV/g per "
         "history (E_dep_voxel=%lf eV/hist)\n",
         max_voxel_dose, max_voxel_dose_std_dev,
         (max_voxel_dose * voxel_mass_max_dose));
  printf("              for the voxel: material=%d, density=%.8f g/cm^3, "
         "voxel_mass=%.8lf g, voxel coord in geometry=(%d,%d,%d)\n\n",
         (int)voxel_mat_dens[max_dose_voxel_geometry].x,
         voxel_mat_dens[max_dose_voxel_geometry].y, voxel_mass_max_dose,
         max_voxel_dose_x, max_voxel_dose_y, max_voxel_dose_z);

  // -- Report dose deposited in each material:
  printf("              Dose deposited in the different materials inside the "
         "input ROI computed post-processing the 3D voxel dose results:\n\n");
  printf("    [MATERIAL]  [DOSE_ROI, eV/g/hist]  [2*std_dev]  [Rel error "
         "2*std_dev, %%]  [E_dep [eV/hist]  [MASS_ROI, g]  [NUM_VOXELS_ROI]\n");
  printf("   "
         "====================================================================="
         "========================================================\n");

  for (i = 0; i < MAX_MATERIALS; i++) {
    if (mat_voxels[i] >
        0) // Report only for materials found at least in 1 voxel of the input
           // geometry (prevent dividing by 0 mass).
    {

      double Edep =
          mat_Edep[i] * inv_N * inv_SCALE_eV; // [dose == Edep/Mass/N_hist]
      // !!DeBuG!! BUG in version 1.2: I have to divide by mass after computing
      // the mean and sigma!!!
      // !!DeBuG!! WRONG code:  double material_dose = mat_Edep[i] * inv_N  *
      // inv_SCALE_eV / mat_mass_ROI[i];    // [dose == Edep/Mass/N_hist]
      // !!DeBuG!! WRONG code:  double material_std_dev = (mat_Edep2[i] * inv_N
      // * inv_SCALE_eV / mat_mass_ROI[i] - material_dose*material_dose) *
      // inv_N;   // [sigma^2 = (<Edep^2> - <Edep>^2) / N_hist]

      double material_std_dev =
          (mat_Edep2[i] * inv_N - Edep * Edep) *
          inv_N; // [sigma^2 = (<Edep^2> - <Edep>^2) / N_hist]   (mat_Edep2 not
                 // scaled by SCALE_eV in kernel to prevent overflow)
      if (material_std_dev > 0.0)
        material_std_dev = sqrt(material_std_dev);

      double material_dose = Edep / mat_mass_ROI[i];
      material_std_dev = material_std_dev / mat_mass_ROI[i];

      double rel_diff = 0.0;
      if (material_dose > 0.0)
        rel_diff = material_std_dev / material_dose;

      printf("\t%d\t%.5lf\t\t%.5lf\t\t%.2lf\t\t%.2lf\t\t%.5lf\t%u\n", (i + 1),
             material_dose, 2.0 * material_std_dev, (2.0 * 100.0 * rel_diff),
             Edep, mat_mass_ROI[i], mat_voxels[i]);
    }
  }
  printf("\n");

  fflush(stdout);
  fclose(file_ptr); // Close output file and flush stream
  fclose(file_binary_mean_ptr);
  fclose(file_binary_sigma_ptr);

  return 0; // Report could return not 0 to continue the simulation...
}
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
//! Report the tallied dose to each material number, accounting for different
//! densities in different regions with the same material number.
//!
//!       @param[in] num_projections   Number of projections simulated
//!       @param[in] total_histories   Total number of x-rays simulated per
//!       projection
//!       @param[out] density_nominal   Array with the nominal densities of
//!       materials given in the input file; -1 for materials not defined. Used
//!       to report only defined materials.
//!       @param[in] materials_dose   Tallied dose and dose^2 arrays
////////////////////////////////////////////////////////////////////////////////
int report_materials_dose(int num_projections,
                          unsigned long long int total_histories,
                          float *density_nominal, ulonglong2 *materials_dose,
                          double *mass_materials) // !!tally_materials_dose!!
{

  printf("\n\n          *** MATERIALS TOTAL DOSE TALLY REPORT ***\n\n");
  printf("              Dose deposited in each material defined in the input "
         "file (tallied directly per material, not per voxel):\n");
  printf("              The results of this tally should be equal to the voxel "
         "tally doses for an ROI covering all voxels.\n\n");
  printf("    [MAT]  [DOSE, eV/g/hist]  [2*std_dev]  [Rel_error 2*std_dev, %%] "
         " [E_dep [eV/hist]  [MASS_TOTAL, g]\n");
  printf("   "
         "====================================================================="
         "===============================\n");

  double dose, Edep, std_dev, rel_diff,
      inv_N = 1.0 / (double)(total_histories *
                             ((unsigned long long int)num_projections));
  int i, flag = 0, max_mat = 0;
  for (i = 0; i < MAX_MATERIALS; i++) {
    if (density_nominal[i] < 0.0f)
      break; // Skip report for materials not defined in the input file

    Edep = ((double)materials_dose[i].x) / SCALE_eV * inv_N;

    std_dev = sqrt((((double)materials_dose[i].y) * inv_N - Edep * Edep) *
                   inv_N); // [sigma^2 = (<Edep^2> - <Edep>^2) / N_hist]   (not
                           // scaling "materials_dose[i].y" by SCALE_eV in
                           // kernel to prevent overflow).

    if (Edep > 0.0)
      rel_diff = std_dev / Edep;
    else
      rel_diff = 0.0;

    dose = Edep / mass_materials[i];
    std_dev = std_dev / mass_materials[i];

    printf("\t%d\t%.5lf\t\t%.5lf\t\t%.2lf\t\t%.2lf\t\t%.5lf\n", (i + 1), dose,
           2.0 * std_dev, 2.0 * 100.0 * rel_diff, Edep, mass_materials[i]);

    // printf("\t%d\t%.5lf\t\t%.5lf\t\t%.2lf\t\t%.5lf\t\t%.5lf\t\t\t%llu,\t\t%llu\n",
    // (i+1), dose, 2.0*std_dev, 2.0*100.0*rel_diff, Edep, mass_materials[i],
    // materials_dose[i].x, materials_dose[i].y);  //!!DeBuG!! VERBOSE output:
    // counters not divided by num histories

    if (materials_dose[i].x > 1e16 || dose != fabs(dose) ||
        std_dev !=
            fabs(std_dev)) // !!DeBuG!!  Try to detect a possible overflow in
                           // any material: large counter or negative, nan value
    {
      flag = 1;
      if (materials_dose[i].x > materials_dose[max_mat].x)
        max_mat = i;
    }
  }

  if (flag != 0) // !!DeBuG!! Try to detect a possible overflow: large counter
                 // or negative, nan value. The value of SCALE_eV can be reduced
                 // to prevent this overflow in some cases.
  {
    printf("\n     WARNING: it is possible that the unsigned long long int "
           "counter used to tally the standard deviation overflowed "
           "(>2^64).\n"); // !!DeBuG!!
    printf("              The standard deviation may be incorrectly measured, "
           "but it will surely be very small (<< 1%%).\n");
    printf(
        "              Max counter (mat=%d): E_dep = %llu , E_dep^2 = %llu\n\n",
        max_mat + 1, materials_dose[max_mat].x, materials_dose[max_mat].y);
  }
  fflush(stdout);
  return 0;
}

///////////////////////////////////////////////////////////////////////////////
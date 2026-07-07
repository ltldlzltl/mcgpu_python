/*
 * @Author: Tianling Lyu
 * @Date: 2022-09-06 15:17:10
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2022-09-06 17:08:27
 * @FilePath: \mcgpu_python\src\test_main.cpp
 */
#include "MCGPU2.h"
#include "file_io.h"
#include "parameters.h"

int main() {
  const char *filename = "../../data_test/110kVp_water15cm.in";
  ParamStruct params;
  read_input(filename, params);

  MCGPU mcgpu;
  mcgpu.initialize_from_params(params);

  int nx = 300;
  int ny = 300;
  int nz = 300;
  float dx = 0.1f;
  float dy = 0.1f;
  float dz = 0.1f;
  const char *material_file = "../../data_test/column_15cm_material.raw";
  const char *density_file = "../../data_test/column_15cm_density.raw";
  int Nvox = nx * ny * nz;
  std::ifstream material_ifs(material_file, std::ios::in | std::ios::binary);
  if (!material_ifs) {
    std::cerr << "Failed to open material file: " << material_file << std::endl;
    return 1;
  }
  float *material = new float[Nvox];
  material_ifs.read(reinterpret_cast<char *>(material), Nvox * sizeof(float));
  material_ifs.close();
  std::ifstream density_ifs(density_file, std::ios::in | std::ios::binary);
  if (!density_ifs) {
    std::cerr << "Failed to open density file: " << density_file << std::endl;
    delete[] material;
    return 1;
  }
  float *density = new float[Nvox];
  density_ifs.read(reinterpret_cast<char *>(density), Nvox * sizeof(float));
  density_ifs.close();
  InputImage input_image;
  input_image.material = material;
  input_image.density = density;
  input_image.nx = nx;
  input_image.ny = ny;
  input_image.nz = nz;
  input_image.dx = dx;
  input_image.dy = dy;
  input_image.dz = dz;
  mcgpu.load_input(input_image);

  ScatterImage output;
  mcgpu.run(output);
  int N = mcgpu.get_output_size();
  mcgpu.clear();

  // check the output image
  // load noScatter
  std::ifstream noScatter_file("../../output/noScatter_target.raw",
                               std::ios::binary);
  if (!noScatter_file) {
    std::cerr << "Failed to open noScatter file." << std::endl;
    return -1;
  }
  float *noScatter_data = new float[N];
  noScatter_file.read(reinterpret_cast<char *>(noScatter_data),
                      N * sizeof(float));
  noScatter_file.close();
  bool match = true;
  for (int i = 0; i < N; ++i) {
    if (std::abs(noScatter_data[i] - output.noScatter[i]) > 1e-5) {
      match = false;
      std::cerr << "Mismatch noScatter at index " << i
                << ": target = " << noScatter_data[i]
                << ", output = " << output.noScatter[i] << std::endl;
      break;
    }
  }
  if (match) {
    std::cout << "NoScatter all values match." << std::endl;
  }
  delete[] noScatter_data;
  // load compton
  std::ifstream compton_file("../../output/compton_target.raw",
                             std::ios::binary);
  if (!compton_file) {
    std::cerr << "Failed to open compton file." << std::endl;
    return -1;
  }
  float *compton_data = new float[N];
  compton_file.read(reinterpret_cast<char *>(compton_data), N * sizeof(float));
  compton_file.close();
  match = true;
  for (int i = 0; i < N; ++i) {
    if (std::abs(compton_data[i] - output.compton[i]) > 1e-5) {
      match = false;
      std::cerr << "Mismatch compton at index " << i
                << ": target = " << compton_data[i]
                << ", output = " << output.compton[i] << std::endl;
      break;
    }
  }
  if (match) {
    std::cout << "Compton all values match." << std::endl;
  }
  delete[] compton_data;
  // load rayleigh
  std::ifstream rayleigh_file("../../output/rayleigh_target.raw",
                              std::ios::binary);
  if (!rayleigh_file) {
    std::cerr << "Failed to open rayleigh file." << std::endl;
    return -1;
  }
  float *rayleigh_data = new float[N];
  rayleigh_file.read(reinterpret_cast<char *>(rayleigh_data),
                     N * sizeof(float));
  rayleigh_file.close();
  match = true;
  for (int i = 0; i < N; ++i) {
    if (std::abs(rayleigh_data[i] - output.rayleigh[i]) > 1e-5) {
      match = false;
      std::cerr << "Mismatch rayleigh at index " << i
                << ": target = " << rayleigh_data[i]
                << ", output = " << output.rayleigh[i] << std::endl;
      break;
    }
  }
  if (match) {
    std::cout << "Rayleigh all values match." << std::endl;
  }
  delete[] rayleigh_data;
  // load multiscatter
  std::ifstream multiscatter_file("../../output/multiscatter_target.raw",
                                  std::ios::binary);
  if (!multiscatter_file) {
    std::cerr << "Failed to open multiscatter file." << std::endl;
    return -1;
  }
  float *multiscatter_data = new float[N];
  multiscatter_file.read(reinterpret_cast<char *>(multiscatter_data),
                         N * sizeof(float));
  multiscatter_file.close();
  match = true;
  for (int i = 0; i < N; ++i) {
    if (std::abs(multiscatter_data[i] - output.multiscatter[i]) > 1e-5) {
      match = false;
      std::cerr << "Mismatch multiscatter at index " << i
                << ": target = " << multiscatter_data[i]
                << ", output = " << output.multiscatter[i] << std::endl;
      break;
    }
  }
  if (match) {
    std::cout << "Multiscatter all values match." << std::endl;
  }
  delete[] multiscatter_data;

  // write output to file
  std::ofstream noScatter_out("../../output/noScatter.raw", std::ios::binary);
  noScatter_out.write(reinterpret_cast<const char *>(output.noScatter),
                      N * sizeof(float));
  noScatter_out.close();
  std::ofstream compton_out("../../output/compton.raw", std::ios::binary);
  compton_out.write(reinterpret_cast<const char *>(output.compton),
                    N * sizeof(float));
  compton_out.close();
  std::ofstream rayleigh_out("../../output/rayleigh.raw", std::ios::binary);
  rayleigh_out.write(reinterpret_cast<const char *>(output.rayleigh),
                     N * sizeof(float));
  rayleigh_out.close();
  std::ofstream multiscatter_out("../../output/multiscatter.raw",
                                 std::ios::binary);
  multiscatter_out.write(reinterpret_cast<const char *>(output.multiscatter),
                         N * sizeof(float));
  multiscatter_out.close();

  return 0;
}
/*
 * @Author: Tianling Lyu
 * @Date: 2022-09-06 15:17:10
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2022-09-06 17:08:27
 * @FilePath: \mcgpu_python\src\test_main.cpp
 */
#include "MCGPU2.h"

int main() {
  const char *filename = "../../test/110kVp_water15cm.in";
  MCGPU mcgpu;
  ScatterImage output;
  mcgpu.initialize(filename);
  mcgpu.run(output);
  mcgpu.clear();

  // check the output image
  int N = 256 * 256;
  // load target
  std::ifstream target_file("../../output/target.raw", std::ios::binary);
  if (!target_file) {
    std::cerr << "Failed to open target file." << std::endl;
    return -1;
  }
  float *target_data = new float[N * 4];
  target_file.read(reinterpret_cast<char *>(target_data),
                   N * 4 * sizeof(float));
  target_file.close();

  // compare
  bool match = true;
  for (int i = 0; i < N; ++i) {
    if (std::abs(target_data[i] - output.noScatter[i]) > 1e-5) {
      match = false;
      std::cerr << "Mismatch noScatter at index " << i
                << ": target = " << target_data[i]
                << ", output = " << output.noScatter[i] << std::endl;
      break;
    }
    if (std::abs(target_data[i + N] - output.compton[i]) > 1e-5) {
      match = false;
      std::cerr << "Mismatch compton at index " << i
                << ": target = " << target_data[i + N]
                << ", output = " << output.compton[i] << std::endl;
      break;
    }
    if (std::abs(target_data[i + 2 * N] - output.rayleigh[i]) > 1e-5) {
      match = false;
      std::cerr << "Mismatch rayleigh at index " << i
                << ": target = " << target_data[i + 2 * N]
                << ", output = " << output.rayleigh[i] << std::endl;
      break;
    }
    if (std::abs(target_data[i + 3 * N] - output.multiscatter[i]) > 1e-5) {
      match = false;
      std::cerr << "Mismatch multiscatter at index " << i
                << ": target = " << target_data[i + 3 * N]
                << ", output = " << output.multiscatter[i] << std::endl;
      break;
    }
  }
  if (match) {
    std::cout << "All values match." << std::endl;
  }

  delete[] target_data;
  return 0;
}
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
  mcgpu.initialize(filename);
  mcgpu.run();
  mcgpu.clear();

  // check the output image
  int N = 256 * 256 * 4;
  // load target
  std::ifstream target_file("../../output/target.raw", std::ios::binary);
  if (!target_file) {
    std::cerr << "Failed to open target file." << std::endl;
    return -1;
  }
  float *target_data = new float[N];
  target_file.read(reinterpret_cast<char *>(target_data), N * sizeof(float));
  target_file.close();
  // load output
  std::ifstream output_file("../../output/110kv_03mmCu_water15cm.raw",
                            std::ios::binary);
  if (!output_file) {
    std::cerr << "Failed to open output file." << std::endl;
    delete[] target_data;
    return -1;
  }
  float *output_data = new float[N];
  output_file.read(reinterpret_cast<char *>(output_data), N * sizeof(float));
  output_file.close();
  // compare
  bool match = true;
  for (int i = 0; i < N; ++i) {
    if (std::abs(target_data[i] - output_data[i]) > 1e-5) {
      match = false;
      std::cerr << "Mismatch at index " << i << ": target = " << target_data[i]
                << ", output = " << output_data[i] << std::endl;
      break;
    }
  }
  if (match) {
    std::cout << "All values match." << std::endl;
  }

  delete[] target_data;
  delete[] output_data;
  return 0;
}
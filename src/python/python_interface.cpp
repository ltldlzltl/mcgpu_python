/*
 * @Author: Tianling Lyu
 * @Date: 2026-07-01 13:46:23
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-07-01 14:45:34
 * @FilePath: /mcgpu_python/src/python_interface.cpp
 */

#include "python_interface.h"
#include "MCGPU2.h"
#include "input_image.h"
#include "parameters.h"
#include "python_parameter.h"
#include "scatter_image.h"

#include <memory>

void test_read_param(PyObject *py_params) {
  ParamStruct params;
  try {
    ParamAdapter::convert_param(py_params, params);
  } catch (const std::exception &e) {
    // Handle the exception, e.g., log the error message
    std::cerr << "Error converting Python parameters: " << e.what()
              << std::endl;
    return;
  }
  try {
    params.print();
  } catch (const std::exception &e) {
    std::cerr << "Error printing parameters: " << e.what() << std::endl;
  }
  return;
}

void test_read_input(PyObject *py_input) {
  InputImage input_image;
  try {
    ParamAdapter::convert_input(py_input, input_image);
    input_image.print();
  } catch (const std::exception &e) {
    std::cerr << "Error converting Python input image: " << e.what()
              << std::endl;
    return;
  }
  return;
}

void test_get_output(PyObject *py_output) {
  ScatterImage output;
  output.allocate(10, 10, 10);
  for (int i = 0; i < 10 * 10 * 10; ++i) {
    output.noScatter[i] = static_cast<float>(i);
    output.compton[i] = static_cast<float>(i + 1);
    output.rayleigh[i] = static_cast<float>(i + 2);
    output.multiscatter[i] = static_cast<float>(i + 3);
  }
  try {
    ParamAdapter::convert_output(py_output, output);
  } catch (const std::exception &e) {
    std::cerr << "Error converting Python output image: " << e.what()
              << std::endl;
    return;
  }
}

bool run_mcgpu(PyObject *py_params, PyObject *py_input, PyObject *py_output) {
  auto mcgpu = std::make_unique<MCGPU>();
  try {
    ParamStruct params;
    ParamAdapter::convert_param(py_params, params);
    mcgpu->initialize_from_params(params);
  } catch (const std::exception &e) {
    std::cerr << "Error initializing parameters: " << e.what() << std::endl;
    return false;
  }

  try {
    // Convert input image from Python to C++ structure
    InputImage input_image;
    ParamAdapter::convert_input(py_input, input_image);
    mcgpu->load_input(input_image);
  } catch (const std::exception &e) {
    std::cerr << "Error loading input image: " << e.what() << std::endl;
    return false;
  }

  ScatterImage output;
  try {
    // Run the MCGPU simulation
    mcgpu->run(output);
  } catch (const std::exception &e) {
    std::cerr << "Error during MCGPU run: " << e.what() << std::endl;
    return false;
  }
  try {
    // Convert output image from C++ structure to Python
    ParamAdapter::convert_output(py_output, output);
  } catch (const std::exception &e) {
    std::cerr << "Error converting output image: " << e.what() << std::endl;
    return false;
  }

  try {
    // Clear resources
    mcgpu->clear();
  } catch (const std::exception &e) {
    std::cerr << "Error clearing MCGPU resources: " << e.what() << std::endl;
    return false;
  }
  return true;
}
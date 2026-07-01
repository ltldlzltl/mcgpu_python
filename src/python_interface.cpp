/*
 * @Author: Tianling Lyu
 * @Date: 2026-07-01 13:46:23
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-07-01 14:45:34
 * @FilePath: /mcgpu_python/src/python_interface.cpp
 */

#include "python_interface.h"
#include "parameters.h"
#include "python_parameter.h"

void test_read_input(PyObject *py_params) {
  ParamStruct params;
  try {
    ParamAdapter::convert(py_params, params);
  } catch (const std::exception &e) {
    // Handle the exception, e.g., log the error message
    std::cerr << "Error converting Python parameters: " << e.what()
              << std::endl;
    return;
  }
  // You can now use the 'params' structure in your C++ code
  try {
    params.print();
  } catch (const std::exception &e) {
    std::cerr << "Error printing parameters: " << e.what() << std::endl;
  }
  return;
}
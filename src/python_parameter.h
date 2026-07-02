/*
 * @Author: Tianling Lyu
 * @Date: 2026-06-30 10:14:03
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-07-01 15:23:11
 * @FilePath: /mcgpu_python/src/python_parameter.h
 */

#ifndef MCGPU2_PYTHON_PARAMETER_H_
#define MCGPU2_PYTHON_PARAMETER_H_

#include "input_image.h"
#include "parameters.h"
#include "scatter_image.h"
#include <Python.h>


/**
 * @brief Adapts Python parameters to C++ parameter structure
 *
 */
class ParamAdapter {
public:
  /**
   * @brief Convert Python parameters to C++ parameter structure
   *
   * @param py_params Python object containing parameters
   * @param params reference to C++ parameter structure to populate
   */
  static void convert_param(PyObject *py_params, ParamStruct &params);
  static void convert_input(PyObject *py_input, InputImage &input_image);
  static void convert_output(PyObject *py_output, ScatterImage &output);

private:
  /**
   * @brief Get a string value from a Python object
   *
   * @param py_obj Python object (PyObject)
   * @param dest Destination buffer
   * @param max_length Maximum length of the destination buffer
   */
  static void get_string_from_pyobject(PyObject *py_obj, char *dest,
                                       size_t max_length);
  /**
   * @brief Get a double value from a Python object
   *
   * @param py_obj Python object (PyObject)
   * @param dest Destination variable
   */
  static double get_double_from_pyobject(PyObject *py_obj);
  /**
   * @brief Get an integer value from a Python object
   *
   * @param py_obj Python object (PyObject)
   * @param dest Destination variable
   */
  static int get_int_from_pyobject(PyObject *py_obj);
  /**
   * @brief Get an unsigned long long integer value from a Python object
   *
   * @param py_obj Python object (PyObject)
   * @param dest Destination variable
   */
  static unsigned long long
  get_unsigned_long_long_from_pyobject(PyObject *py_obj);
  /**
   * @brief Get a short integer value from a Python object
   *
   * @param py_obj Python object (PyObject)
   * @param dest Destination variable
   */
  static short get_short_from_pyobject(PyObject *py_obj);
  /**
   * @brief Get the detector struct from pyobject object
   *
   * @param py_obj Python object (PyObject)
   * @param dest Destination variable
   */
  static void get_detector_struct_from_pyobject(PyObject *py_obj,
                                                detector_struct &dest);
  /**
   * @brief Get the source struct from pyobject object
   *
   * @param py_obj Python object (PyObject)
   * @param dest Destination variable
   */
  static void get_source_struct_from_pyobject(PyObject *py_obj,
                                              source_struct &dest);

}; // class ParamAdapter

#endif // MCGPU2_PYTHON_PARAMETER_H_
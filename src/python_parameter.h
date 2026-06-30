/*
 * @Author: Tianling Lyu
 * @Date: 2026-06-30 10:14:03
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-06-30 10:15:51
 * @FilePath: /mcgpu_python/src/python_parameter.h
 */
#ifndef MCGPU2_PYTHON_PARAMETER_H_
#define MCGPU2_PYTHON_PARAMETER_H_

#include "parameters.h"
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
  static void convert(PyObject *py_params, ParamStruct &params);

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
  static void get_double_from_pyobject(PyObject *py_obj, double &dest);
  /**
   * @brief Get an integer value from a Python object
   *
   * @param py_obj Python object (PyObject)
   * @param dest Destination variable
   */
  static void get_int_from_pyobject(PyObject *py_obj, int &dest);
  /**
   * @brief Get an unsigned long long integer value from a Python object
   *
   * @param py_obj Python object (PyObject)
   * @param dest Destination variable
   */
  static void
  get_unsigned_long_long_from_pyobject(PyObject *py_obj,
                                       unsigned long long int &dest);
  /**
   * @brief Get a short integer value from a Python object
   *
   * @param py_obj Python object (PyObject)
   * @param dest Destination variable
   */
  static void get_short_from_pyobject(PyObject *py_obj, short &dest);

}; // class ParamAdapter

#endif // MCGPU2_PYTHON_PARAMETER_H_
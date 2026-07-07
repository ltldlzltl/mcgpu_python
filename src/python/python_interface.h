/*
 * @Author: Tianling Lyu
 * @Date: 2026-07-01 13:41:18
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-07-02 09:41:37
 * @FilePath: /mcgpu_python/src/python_interface.h
 */
/*
 * @Author: Tianling Lyu
 * @Date: 2026-07-01 13:41:18
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-07-01 13:45:56
 * @FilePath: /mcgpu_python/src/python_interface.h
 */
#ifndef MCGPU2_PYTHON_INTERFACE_H_
#define MCGPU2_PYTHON_INTERFACE_H_

#include "common_defines.h"
#include <Python.h>

DLL_EXPORT void test_read_param(PyObject *py_params);

DLL_EXPORT void test_read_input(PyObject *py_input);

DLL_EXPORT void test_get_output(PyObject *py_output);

DLL_EXPORT bool run_mcgpu(PyObject *py_params, PyObject *py_input,
                          PyObject *py_output);

#endif // MCGPU2_PYTHON_INTERFACE_H_
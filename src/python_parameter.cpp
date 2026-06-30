/*
 * @Author: Tianling Lyu
 * @Date: 2026-06-30 10:14:13
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-06-30 10:22:20
 * @FilePath: /mcgpu_python/src/python_parameter.cpp
 */

#include "python_parameter.h"
#include <numpy/arrayobject.h>

void ParamAdapter::convert(PyObject *py_params, ParamStruct &params) {
  // Extract values from the Python object and populate the C++ structure
  get_unsigned_long_long_from_pyobject(
      PyObject_GetAttrString(py_params, "total_histories"),
      params.total_histories);
  get_int_from_pyobject(PyObject_GetAttrString(py_params, "seed_input"),
                        params.seed_input);
  get_int_from_pyobject(PyObject_GetAttrString(py_params, "gpu_id"),
                        params.gpu_id);
  get_int_from_pyobject(
      PyObject_GetAttrString(py_params, "num_threads_per_block"),
      params.num_threads_per_block);
  get_int_from_pyobject(
      PyObject_GetAttrString(py_params, "histories_per_thread"),
      params.histories_per_thread);

  // Extract file names
  get_string_from_pyobject(
      PyObject_GetAttrString(py_params, "file_name_voxels"),
      params.file_name_voxels, sizeof(params.file_name_voxels));
  for (size_t i = 0; i < MAX_MATERIALS; ++i) {
    char attr_name[50];
    snprintf(attr_name, sizeof(attr_name), "file_name_materials[%zu]", i);
    get_string_from_pyobject(PyObject_GetAttrString(py_params, attr_name),
                             params.file_name_materials[i],
                             sizeof(params.file_name_materials[i]));
  }
  get_string_from_pyobject(
      PyObject_GetAttrString(py_params, "file_name_output"),
      params.file_name_output, sizeof(params.file_name_output));
  get_string_from_pyobject(PyObject_GetAttrString(py_params, "file_name_espc"),
                           params.file_name_espc,
                           sizeof(params.file_name_espc));
  get_string_from_pyobject(
      PyObject_GetAttrString(py_params, "file_dose_output"),
      params.file_dose_output, sizeof(params.file_dose_output));

  // Extract other parameters
  get_int_from_pyobject(PyObject_GetAttrString(py_params, "output_proj_type"),
                        params.output_proj_type);
  get_int_from_pyobject(PyObject_GetAttrString(py_params, "num_projections"),
                        params.num_projections);
  get_double_from_pyobject(PyObject_GetAttrString(py_params, "D_angle"),
                           params.D_angle);
  get_double_from_pyobject(PyObject_GetAttrString(py_params, "angularROI_0"),
                           params.angularROI_0);
  get_double_from_pyobject(PyObject_GetAttrString(py_params, "angularROI_1"),
                           params.angularROI_1);
  get_double_from_pyobject(PyObject_GetAttrString(py_params, "initial_angle"),
                           params.initial_angle);
  get_int_from_pyobject(PyObject_GetAttrString(py_params, "voxels_Edep_bytes"),
                        params.voxels_Edep_bytes);
  get_short_from_pyobject(PyObject_GetAttrString(py_params, "dose_ROI_x_min"),
                          params.dose_ROI_x_min);
  get_short_from_pyobject(PyObject_GetAttrString(py_params, "dose_ROI_x_max"),
                          params.dose_ROI_x_max);
  get_short_from_pyobject(PyObject_GetAttrString(py_params, "dose_ROI_y_min"),
                          params.dose_ROI_y_min);
  get_short_from_pyobject(PyObject_GetAttrString(py_params, "dose_ROI_y_max"),
                          params.dose_ROI_y_max);
  get_short_from_pyobject(PyObject_GetAttrString(py_params, "dose_ROI_z_min"),
                          params.dose_ROI_z_min);
  get_short_from_pyobject(PyObject_GetAttrString(py_params, "dose_ROI_z_max"),
                          params.dose_ROI_z_max);
  get_double_from_pyobject(PyObject_GetAttrString(py_params, "SRotAxisD"),
                           params.SRotAxisD);
  get_double_from_pyobject(
      PyObject_GetAttrString(py_params, "vertical_translation_per_projection"),
      params.vertical_translation_per_projection);
  get_int_from_pyobject(PyObject_GetAttrString(py_params, "flag_material_dose"),
                        params.flag_material_dose);

  return;
}
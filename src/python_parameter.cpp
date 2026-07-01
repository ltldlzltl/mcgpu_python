/*
 * @Author: Tianling Lyu
 * @Date: 2026-06-30 10:14:13
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-06-30 10:22:20
 * @FilePath: /mcgpu_python/src/python_parameter.cpp
 */

#include "python_parameter.h"
#include <stdexcept>

PyObject *GetAttr(PyObject *obj, const char *attr_name) {
  PyObject *attr = nullptr;
  if (PyDict_Check(obj)) {
    // PyDict_GetItemString returns a borrowed reference.
    attr = PyDict_GetItemString(obj, attr_name);
    if (attr) {
      Py_INCREF(attr);
    }
  } else {
    attr = PyObject_GetAttrString(obj, attr_name);
  }
  if (!attr) {
    throw std::runtime_error(std::string("Failed to get attribute: ") +
                             attr_name);
  }
  return attr;
}

void ParamAdapter::convert(PyObject *py_params, ParamStruct &params) {
  try {
    // Extract values from the Python object and populate the C++ structure
    params.total_histories = get_unsigned_long_long_from_pyobject(
        GetAttr(py_params, "total_histories"));
    printf("total_histories: %llu\n", params.total_histories);
    params.seed_input = get_int_from_pyobject(GetAttr(py_params, "seed_input"));
    printf("seed_input: %d\n", params.seed_input);
    params.gpu_id = get_int_from_pyobject(GetAttr(py_params, "gpu_id"));
    printf("gpu_id: %d\n", params.gpu_id);
    params.num_threads_per_block =
        get_int_from_pyobject(GetAttr(py_params, "num_threads_per_block"));
    printf("num_threads_per_block: %d\n", params.num_threads_per_block);
    params.histories_per_thread =
        get_int_from_pyobject(GetAttr(py_params, "histories_per_thread"));
    printf("histories_per_thread: %d\n", params.histories_per_thread);

    // Extract file names
    get_string_from_pyobject(GetAttr(py_params, "file_name_voxels"),
                             params.file_name_voxels,
                             sizeof(params.file_name_voxels));
    printf("file_name_voxels: %s\n", params.file_name_voxels);
    get_string_from_pyobject(GetAttr(py_params, "file_name_output"),
                             params.file_name_output,
                             sizeof(params.file_name_output));
    printf("file_name_output: %s\n", params.file_name_output);
    get_string_from_pyobject(GetAttr(py_params, "file_name_espc"),
                             params.file_name_espc,
                             sizeof(params.file_name_espc));
    printf("file_name_espc: %s\n", params.file_name_espc);
    get_string_from_pyobject(GetAttr(py_params, "file_dose_output"),
                             params.file_dose_output,
                             sizeof(params.file_dose_output));
    printf("file_dose_output: %s\n", params.file_dose_output);
    auto py_file_name_materials = GetAttr(py_params, "file_name_materials");
    if (PyList_Check(py_file_name_materials)) {
      int num_materials = PyList_Size(py_file_name_materials);
      for (int i = 0; i < num_materials && i < MAX_MATERIALS; ++i) {
        PyObject *py_material_name = PyList_GetItem(py_file_name_materials, i);
        get_string_from_pyobject(py_material_name,
                                 params.file_name_materials[i],
                                 sizeof(params.file_name_materials[i]));
        printf("file_name_materials[%d]: %s\n", i,
               params.file_name_materials[i]);
      }
    }

    // Extract other parameters
    params.output_proj_type =
        get_int_from_pyobject(GetAttr(py_params, "output_proj_type"));
    printf("output_proj_type: %d\n", params.output_proj_type);
    params.num_projections =
        get_int_from_pyobject(GetAttr(py_params, "num_projections"));
    printf("num_projections: %d\n", params.num_projections);
    params.D_angle = get_double_from_pyobject(GetAttr(py_params, "D_angle"));
    printf("D_angle: %f\n", params.D_angle);
    params.angularROI_0 =
        get_double_from_pyobject(GetAttr(py_params, "angularROI_0"));
    printf("angularROI_0: %f\n", params.angularROI_0);
    params.angularROI_1 =
        get_double_from_pyobject(GetAttr(py_params, "angularROI_1"));
    printf("angularROI_1: %f\n", params.angularROI_1);
    params.initial_angle =
        get_double_from_pyobject(GetAttr(py_params, "initial_angle"));
    printf("initial_angle: %f\n", params.initial_angle);
    params.dose_ROI_x_min =
        get_short_from_pyobject(GetAttr(py_params, "dose_ROI_x_min"));
    printf("dose_ROI_x_min: %d\n", params.dose_ROI_x_min);
    params.dose_ROI_x_max =
        get_short_from_pyobject(GetAttr(py_params, "dose_ROI_x_max"));
    printf("dose_ROI_x_max: %d\n", params.dose_ROI_x_max);
    params.dose_ROI_y_min =
        get_short_from_pyobject(GetAttr(py_params, "dose_ROI_y_min"));
    printf("dose_ROI_y_min: %d\n", params.dose_ROI_y_min);
    params.dose_ROI_y_max =
        get_short_from_pyobject(GetAttr(py_params, "dose_ROI_y_max"));
    printf("dose_ROI_y_max: %d\n", params.dose_ROI_y_max);
    params.dose_ROI_z_min =
        get_short_from_pyobject(GetAttr(py_params, "dose_ROI_z_min"));
    printf("dose_ROI_z_min: %d\n", params.dose_ROI_z_min);
    params.dose_ROI_z_max =
        get_short_from_pyobject(GetAttr(py_params, "dose_ROI_z_max"));
    printf("dose_ROI_z_max: %d\n", params.dose_ROI_z_max);
    params.SRotAxisD =
        get_double_from_pyobject(GetAttr(py_params, "SRotAxisD"));
    printf("SRotAxisD: %f\n", params.SRotAxisD);
    params.vertical_translation_per_projection = get_double_from_pyobject(
        GetAttr(py_params, "vertical_translation_per_projection"));
    printf("vertical_translation_per_projection: %f\n",
           params.vertical_translation_per_projection);
    params.flag_material_dose =
        get_int_from_pyobject(GetAttr(py_params, "flag_material_dose"));
    printf("flag_material_dose: %d\n", params.flag_material_dose);

    // Extract detector and source data
    if (params.num_projections == 1) {
      get_detector_struct_from_pyobject(GetAttr(py_params, "detector_data"),
                                        params.detector_data[0]);
      get_source_struct_from_pyobject(GetAttr(py_params, "source_data"),
                                      params.source_data[0]);
    } else {
      auto py_detector_data = GetAttr(py_params, "detector_data");
      if (PyList_Check(py_detector_data)) {
        int num_detectors = PyList_Size(py_detector_data);
        for (int i = 0; i < num_detectors && i < MAX_NUM_PROJECTIONS; ++i) {
          PyObject *py_detector = PyList_GetItem(py_detector_data, i);
          get_detector_struct_from_pyobject(py_detector,
                                            params.detector_data[i]);
        }
      }

      auto py_source_data = GetAttr(py_params, "source_data");
      if (PyList_Check(py_source_data)) {
        int num_sources = PyList_Size(py_source_data);
        for (int i = 0; i < num_sources && i < MAX_NUM_PROJECTIONS; ++i) {
          PyObject *py_source = PyList_GetItem(py_source_data, i);
          get_source_struct_from_pyobject(py_source, params.source_data[i]);
        }
      }
    }
  } catch (const std::exception &e) {
    printf("Error converting Python parameters to C++ structure: %s\n",
           e.what());
    throw; // Rethrow the exception to propagate it further
  }

  return;
}

void ParamAdapter::get_string_from_pyobject(PyObject *py_obj, char *dest,
                                            size_t dest_size) {
  if (PyUnicode_Check(py_obj)) {
    Py_ssize_t size;
    const char *str = PyUnicode_AsUTF8AndSize(py_obj, &size);
    if (str != nullptr) {
      strncpy(dest, str, dest_size - 1);
      dest[dest_size - 1] = '\0'; // Ensure null-termination
    }
  } else {
    throw std::runtime_error("Expected a Python string object.");
  }
}

double ParamAdapter::get_double_from_pyobject(PyObject *py_obj) {
  double dest;
  if (PyFloat_Check(py_obj)) {
    dest = PyFloat_AsDouble(py_obj);
  } else if (PyLong_Check(py_obj)) {
    dest = static_cast<double>(PyLong_AsLong(py_obj));
  } else {
    throw std::runtime_error("Expected a Python float or int object.");
  }
  return dest;
}

int ParamAdapter::get_int_from_pyobject(PyObject *py_obj) {
  int dest;
  if (PyLong_Check(py_obj)) {
    dest = static_cast<int>(PyLong_AsLong(py_obj));
  } else {
    throw std::runtime_error("Expected a Python int object.");
  }
  return dest;
}

unsigned long long int
ParamAdapter::get_unsigned_long_long_from_pyobject(PyObject *py_obj) {
  unsigned long long int dest;
  if (PyLong_Check(py_obj)) {
    dest =
        static_cast<unsigned long long int>(PyLong_AsUnsignedLongLong(py_obj));
  } else {
    throw std::runtime_error("Expected a Python int object.");
  }
  return dest;
}

short ParamAdapter::get_short_from_pyobject(PyObject *py_obj) {
  short dest;
  if (PyLong_Check(py_obj)) {
    dest = static_cast<short>(PyLong_AsLong(py_obj));
  } else {
    throw std::runtime_error("Expected a Python int object.");
  }
  return dest;
}

void ParamAdapter::get_detector_struct_from_pyobject(PyObject *py_obj,
                                                     detector_struct &dest) {
  if (PyDict_Check(py_obj)) {
    dest.sdd = get_double_from_pyobject(GetAttr(py_obj, "sdd"));
    auto coner_min_rotated_obj = GetAttr(py_obj, "corner_min_rotated_to_Y");
    if (PyList_Check(coner_min_rotated_obj) &&
        PyList_Size(coner_min_rotated_obj) == 3) {
      dest.corner_min_rotated_to_Y.x =
          get_double_from_pyobject(PyList_GetItem(coner_min_rotated_obj, 0));
      dest.corner_min_rotated_to_Y.y =
          get_double_from_pyobject(PyList_GetItem(coner_min_rotated_obj, 1));
      dest.corner_min_rotated_to_Y.z =
          get_double_from_pyobject(PyList_GetItem(coner_min_rotated_obj, 2));
    } else {
      throw std::runtime_error(
          "Expected a list of size 3 for corner_min_rotated_to_Y.");
    }
    auto center_obj = GetAttr(py_obj, "center");
    if (PyList_Check(center_obj) && PyList_Size(center_obj) == 3) {
      dest.center.x = get_double_from_pyobject(PyList_GetItem(center_obj, 0));
      dest.center.y = get_double_from_pyobject(PyList_GetItem(center_obj, 1));
      dest.center.z = get_double_from_pyobject(PyList_GetItem(center_obj, 2));
    } else {
      throw std::runtime_error("Expected a list of size 3 for center.");
    }
    auto rot_inv_obj = GetAttr(py_obj, "rot_inv");
    if (PyList_Check(rot_inv_obj) && PyList_Size(rot_inv_obj) == 9) {
      for (int i = 0; i < 9; ++i) {
        dest.rot_inv[i] =
            get_double_from_pyobject(PyList_GetItem(rot_inv_obj, i));
      }
    } else {
      throw std::runtime_error("Expected a list of size 9 for rot_inv.");
    }
    dest.width_X = get_double_from_pyobject(GetAttr(py_obj, "width_X"));
    dest.height_Z = get_double_from_pyobject(GetAttr(py_obj, "height_Z"));
    dest.inv_pixel_size_X =
        get_double_from_pyobject(GetAttr(py_obj, "inv_pixel_size_X"));
    dest.inv_pixel_size_Z =
        get_double_from_pyobject(GetAttr(py_obj, "inv_pixel_size_Z"));
    auto num_pixels_obj = GetAttr(py_obj, "num_pixels");
    if (PyList_Check(num_pixels_obj) && PyList_Size(num_pixels_obj) == 2) {
      dest.num_pixels.x =
          get_int_from_pyobject(PyList_GetItem(num_pixels_obj, 0));
      dest.num_pixels.y =
          get_int_from_pyobject(PyList_GetItem(num_pixels_obj, 1));
    } else {
      throw std::runtime_error("Expected a list of size 2 for num_pixels.");
    }
    dest.total_num_pixels = dest.num_pixels.x * dest.num_pixels.y;
    dest.rotation_flag =
        get_int_from_pyobject(GetAttr(py_obj, "rotation_flag"));
  } else {
    throw std::runtime_error(
        "Expected a Python dict object for detector_struct.");
  }
}

void ParamAdapter::get_source_struct_from_pyobject(PyObject *py_obj,
                                                   source_struct &dest) {
  if (PyDict_Check(py_obj)) {
    auto position_obj = GetAttr(py_obj, "position");
    if (PyList_Check(position_obj) && PyList_Size(position_obj) == 3) {
      dest.position.x =
          get_double_from_pyobject(PyList_GetItem(position_obj, 0));
      dest.position.y =
          get_double_from_pyobject(PyList_GetItem(position_obj, 1));
      dest.position.z =
          get_double_from_pyobject(PyList_GetItem(position_obj, 2));
    } else {
      throw std::runtime_error("Expected a list of size 3 for position.");
    }
    auto direction_obj = GetAttr(py_obj, "direction");
    if (PyList_Check(direction_obj) && PyList_Size(direction_obj) == 3) {
      dest.direction.x =
          get_double_from_pyobject(PyList_GetItem(direction_obj, 0));
      dest.direction.y =
          get_double_from_pyobject(PyList_GetItem(direction_obj, 1));
      dest.direction.z =
          get_double_from_pyobject(PyList_GetItem(direction_obj, 2));
    } else {
      throw std::runtime_error("Expected a list of size 3 for direction.");
    }
    auto rot_fan_obj = GetAttr(py_obj, "rot_fan");
    if (PyList_Check(rot_fan_obj) && PyList_Size(rot_fan_obj) == 9) {
      for (int i = 0; i < 9; ++i) {
        dest.rot_fan[i] =
            get_double_from_pyobject(PyList_GetItem(rot_fan_obj, i));
      }
    } else {
      throw std::runtime_error("Expected a list of size 9 for rot_fan.");
    }
    dest.cos_theta_low =
        get_double_from_pyobject(GetAttr(py_obj, "cos_theta_low"));
    dest.phi_low = get_double_from_pyobject(GetAttr(py_obj, "phi_low"));
    dest.D_cos_theta = get_double_from_pyobject(GetAttr(py_obj, "D_cos_theta"));
    dest.D_phi = get_double_from_pyobject(GetAttr(py_obj, "D_phi"));
    dest.max_height_at_y1cm =
        get_double_from_pyobject(GetAttr(py_obj, "max_height_at_y1cm"));
  } else {
    throw std::runtime_error(
        "Expected a Python dict object for source_struct.");
  }
}
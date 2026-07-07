/*
 * @Author: Tianling Lyu
 * @Date: 2026-06-30 10:14:13
 * @LastEditors: Tianling Lyu
 * @LastEditTime: 2026-06-30 10:22:20
 * @FilePath: /mcgpu_python/src/python_parameter.cpp
 */

#include "python_parameter.h"
#include <cstring>
#include <numpy/arrayobject.h>
#include <stdexcept>


namespace {
bool ensure_numpy_initialized() {
  static bool initialized = false;
  if (!initialized) {
    import_array1(false);
    initialized = true;
  }
  return initialized;
}
} // namespace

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

void ParamAdapter::convert_param(PyObject *py_params, ParamStruct &params) {
  try {
    // Extract values from the Python object and populate the C++ structure
    params.total_histories = get_unsigned_long_long_from_pyobject(
        GetAttr(py_params, "total_histories"));
    params.seed_input = get_int_from_pyobject(GetAttr(py_params, "seed_input"));
    params.gpu_id = get_int_from_pyobject(GetAttr(py_params, "gpu_id"));
    params.num_threads_per_block =
        get_int_from_pyobject(GetAttr(py_params, "num_threads_per_block"));
    params.histories_per_thread =
        get_int_from_pyobject(GetAttr(py_params, "histories_per_thread"));

    // Extract file names
    get_string_from_pyobject(GetAttr(py_params, "file_name_voxels"),
                             params.file_name_voxels,
                             sizeof(params.file_name_voxels));
    get_string_from_pyobject(GetAttr(py_params, "file_name_output"),
                             params.file_name_output,
                             sizeof(params.file_name_output));
    get_string_from_pyobject(GetAttr(py_params, "file_name_espc"),
                             params.file_name_espc,
                             sizeof(params.file_name_espc));
    get_string_from_pyobject(GetAttr(py_params, "file_dose_output"),
                             params.file_dose_output,
                             sizeof(params.file_dose_output));
    auto py_file_name_materials = GetAttr(py_params, "file_name_materials");
    if (PyList_Check(py_file_name_materials)) {
      int num_materials = PyList_Size(py_file_name_materials);
      for (int i = 0; i < num_materials && i < MAX_MATERIALS; ++i) {
        PyObject *py_material_name = PyList_GetItem(py_file_name_materials, i);
        get_string_from_pyobject(py_material_name,
                                 params.file_name_materials[i],
                                 sizeof(params.file_name_materials[i]));
      }
    }

    // Extract other parameters
    params.output_proj_type =
        get_int_from_pyobject(GetAttr(py_params, "output_proj_type"));
    params.num_projections =
        get_int_from_pyobject(GetAttr(py_params, "num_projections"));
    params.D_angle = get_double_from_pyobject(GetAttr(py_params, "D_angle"));
    params.angularROI_0 =
        get_double_from_pyobject(GetAttr(py_params, "angularROI_0"));
    params.angularROI_1 =
        get_double_from_pyobject(GetAttr(py_params, "angularROI_1"));
    params.initial_angle =
        get_double_from_pyobject(GetAttr(py_params, "initial_angle"));
    params.dose_ROI_x_min =
        get_short_from_pyobject(GetAttr(py_params, "dose_ROI_x_min"));
    params.dose_ROI_x_max =
        get_short_from_pyobject(GetAttr(py_params, "dose_ROI_x_max"));
    params.dose_ROI_y_min =
        get_short_from_pyobject(GetAttr(py_params, "dose_ROI_y_min"));
    params.dose_ROI_y_max =
        get_short_from_pyobject(GetAttr(py_params, "dose_ROI_y_max"));
    params.dose_ROI_z_min =
        get_short_from_pyobject(GetAttr(py_params, "dose_ROI_z_min"));
    params.dose_ROI_z_max =
        get_short_from_pyobject(GetAttr(py_params, "dose_ROI_z_max"));
    params.SRotAxisD =
        get_double_from_pyobject(GetAttr(py_params, "SRotAxisD"));
    params.vertical_translation_per_projection = get_double_from_pyobject(
        GetAttr(py_params, "vertical_translation_per_projection"));
    params.flag_material_dose =
        get_int_from_pyobject(GetAttr(py_params, "flag_material_dose"));

    // Extract detector and source data
    if (params.num_projections == 1) {
      PyObject *py_det = PyList_GetItem(GetAttr(py_params, "detector_data"), 0);
      get_detector_struct_from_pyobject(py_det,
                                        params.detector_data[0]);
      PyObject *py_src = PyList_GetItem(GetAttr(py_params, "source_data"), 0);
      get_source_struct_from_pyobject(py_src,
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
    fprintf(stderr, "Error converting Python parameters to C++ structure: %s\n",
            e.what());
    throw; // Rethrow the exception to propagate it further
  }

  return;
}

void ParamAdapter::convert_input(PyObject *py_input, InputImage &input_image) {
  if (!ensure_numpy_initialized()) {
    throw std::runtime_error("Failed to initialize NumPy C-API.");
  }

  // Implement the conversion logic from Python input to C++ InputImage
  // This is a placeholder implementation; you need to fill in the details
  // based on the structure of InputImage and the expected Python input.
  if (PyDict_Check(py_input)) {
    // Example: Extracting material and density arrays from Python input
    PyObject *py_material = GetAttr(py_input, "material");
    PyObject *py_density = GetAttr(py_input, "density");

    if (PyArray_Check(py_material) && PyArray_Check(py_density)) {
      PyArrayObject *material_array =
          reinterpret_cast<PyArrayObject *>(py_material);
      PyArrayObject *density_array =
          reinterpret_cast<PyArrayObject *>(py_density);

      if (PyArray_TYPE(material_array) != NPY_FLOAT ||
          PyArray_TYPE(density_array) != NPY_FLOAT) {
        throw std::runtime_error(
            "Expected float32 numpy arrays for material and density.");
      }

      if (PyArray_NDIM(material_array) != 3 ||
          PyArray_NDIM(density_array) != 3) {
        throw std::runtime_error(
            "Expected 3D numpy arrays for material and density.");
      }

      if (PyArray_DIM(material_array, 0) != PyArray_DIM(density_array, 0) ||
          PyArray_DIM(material_array, 1) != PyArray_DIM(density_array, 1) ||
          PyArray_DIM(material_array, 2) != PyArray_DIM(density_array, 2)) {
        throw std::runtime_error(
            "Material and density arrays must have the same shape.");
      }

      input_image.material = static_cast<float *>(PyArray_DATA(material_array));
      input_image.density = static_cast<float *>(PyArray_DATA(density_array));

      // Extract dimensions and voxel sizes
      input_image.nx = static_cast<int>(PyArray_DIM(material_array, 2));
      input_image.ny = static_cast<int>(PyArray_DIM(material_array, 1));
      input_image.nz = static_cast<int>(PyArray_DIM(material_array, 0));

      // Assuming voxel sizes are provided as attributes in the Python object
      input_image.dx = get_double_from_pyobject(GetAttr(py_input, "dx"));
      input_image.dy = get_double_from_pyobject(GetAttr(py_input, "dy"));
      input_image.dz = get_double_from_pyobject(GetAttr(py_input, "dz"));
    } else {
      throw std::runtime_error(
          "Expected numpy arrays for material and density.");
    }
  } else {
    throw std::runtime_error("Expected a Python dict object for InputImage.");
  }
}

void ParamAdapter::convert_output(PyObject *py_output, ScatterImage &output) {
  // Implement the conversion logic from C++ ScatterImage to Python output
  // This is a placeholder implementation; you need to fill in the details
  // based on the structure of ScatterImage and the expected Python output.
  if (PyDict_Check(py_output)) {
    npy_intp output_dimensions[3] = {output.nz, output.ny,
                                     output.nx}; // Note the order
    const size_t output_size = static_cast<size_t>(output.nx) *
                               static_cast<size_t>(output.ny) *
                               static_cast<size_t>(output.nz);

    if (output_size > 0 &&
        (output.noScatter == nullptr || output.compton == nullptr ||
         output.rayleigh == nullptr || output.multiscatter == nullptr)) {
      throw std::runtime_error("ScatterImage buffers are not allocated.");
    }

    PyObject *py_noScatter = PyArray_SimpleNew(3, output_dimensions, NPY_FLOAT);
    PyObject *py_compton = PyArray_SimpleNew(3, output_dimensions, NPY_FLOAT);
    PyObject *py_rayleigh = PyArray_SimpleNew(3, output_dimensions, NPY_FLOAT);
    PyObject *py_multiscatter =
        PyArray_SimpleNew(3, output_dimensions, NPY_FLOAT);

    if (!py_noScatter || !py_compton || !py_rayleigh || !py_multiscatter) {
      Py_XDECREF(py_noScatter);
      Py_XDECREF(py_compton);
      Py_XDECREF(py_rayleigh);
      Py_XDECREF(py_multiscatter);
      throw std::runtime_error("Failed to allocate NumPy output arrays.");
    }

    if (output_size > 0) {
      std::memcpy(PyArray_DATA(reinterpret_cast<PyArrayObject *>(py_noScatter)),
                  output.noScatter, output_size * sizeof(float));
      std::memcpy(PyArray_DATA(reinterpret_cast<PyArrayObject *>(py_compton)),
                  output.compton, output_size * sizeof(float));
      std::memcpy(PyArray_DATA(reinterpret_cast<PyArrayObject *>(py_rayleigh)),
                  output.rayleigh, output_size * sizeof(float));
      std::memcpy(
          PyArray_DATA(reinterpret_cast<PyArrayObject *>(py_multiscatter)),
          output.multiscatter, output_size * sizeof(float));
    }

    PyDict_SetItemString(py_output, "noScatter", py_noScatter);
    PyDict_SetItemString(py_output, "compton", py_compton);
    PyDict_SetItemString(py_output, "rayleigh", py_rayleigh);
    PyDict_SetItemString(py_output, "multiscatter", py_multiscatter);
    // Decrease reference counts for the arrays since PyDict_SetItemString
    // increases the reference count.
    Py_DECREF(py_noScatter);
    Py_DECREF(py_compton);
    Py_DECREF(py_rayleigh);
    Py_DECREF(py_multiscatter);
  } else {
    throw std::runtime_error("Expected a Python dict object for ScatterImage.");
  }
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
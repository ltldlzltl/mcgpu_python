"""
 @Author: Tianling Lyu
 @Date: 2026-07-01 14:03:12
 @LastEditors: Tianling Lyu
 @LastEditTime: 2026-07-02 11:06:00
 @FilePath: /mcgpu_python/mcgpu_python/tests/test_io_interface.py
"""
import ctypes
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from pymcgpu.clib import (
    default_extension_base_path,
    find_symbol,
    load_extension,
    read_exports,
    resolve_extension_path,
)
from pymcgpu.param_parser import read_param


EXTENSION_BASE_PATH = default_extension_base_path()

def _bind_pyobject_function(dll: ctypes.PyDLL, symbol: str):
    function = getattr(dll, symbol)
    function.argtypes = [ctypes.py_object]
    function.restype = None
    return function


def _test_read_param(dll: ctypes.PyDLL, symbol: str, filepath: str) -> None:
    test_read_param = _bind_pyobject_function(dll, symbol)
    params = read_param(filepath)
    test_read_param(params)


def _test_read_input(dll: ctypes.PyDLL, symbol: str) -> None:
    # build test object
    input_image = {}
    input_image["material"] = np.arange(12).reshape((3, 2, 2)).astype(np.float32)
    input_image["density"] = np.arange(12).reshape((3, 2, 2)).astype(np.float32) + 12
    input_image["dx"] = 0.5
    input_image["dy"] = 0.6
    input_image["dz"] = 0.7
    test_read_input = _bind_pyobject_function(dll, symbol)
    test_read_input(input_image)

def _test_get_output(dll: ctypes.PyDLL, symbol: str) -> None:
    output = {}
    test_get_output = _bind_pyobject_function(dll, symbol)
    test_get_output(output)

    noScatter = np.arange(1000).reshape((10, 10, 10)).astype(np.float32)
    compton = np.arange(1000).reshape((10, 10, 10)).astype(np.float32) + 1
    rayleigh = np.arange(1000).reshape((10, 10, 10)).astype(np.float32) + 2
    multiscatter = np.arange(1000).reshape((10, 10, 10)).astype(np.float32) + 3
    if not np.array_equal(output["noScatter"], noScatter):
        raise AssertionError("noScatter output does not match expected values.")
    if not np.array_equal(output["compton"], compton):
        raise AssertionError("compton output does not match expected values.")
    if not np.array_equal(output["rayleigh"], rayleigh):
        raise AssertionError("rayleigh output does not match expected values.")
    if not np.array_equal(output["multiscatter"], multiscatter):
        raise AssertionError("multiscatter output does not match expected values.")

def run_tests() -> None:
    library_path = resolve_extension_path(EXTENSION_BASE_PATH)

    exports = read_exports(library_path)
    dll = load_extension(library_path)

    # test read param
    test_read_param_sym = find_symbol(exports, "test_read_param")
    print("Found symbol: test_read_param")
    file_path = "test/110kVp_water15cm.in"
    _test_read_param(dll, test_read_param_sym, file_path)
    print("test_read_param passed.")

    # test read input
    test_read_input_sym = find_symbol(exports, "test_read_input")
    print("Found symbol: test_read_input")
    _test_read_input(dll, test_read_input_sym)
    print("test_read_input passed.")

    # test get output
    test_get_output_sym = find_symbol(exports, "test_get_output")
    print("Found symbol: test_get_output")
    _test_get_output(dll, test_get_output_sym)
    print("test_get_output passed.")

    print("All pyd function smoke tests passed.")
    print(f"Tested symbols from: {library_path}")


if __name__ == "__main__":
    run_tests()

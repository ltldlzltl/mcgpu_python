"""
 @Author: Tianling Lyu
 @Date: 2026-07-01 14:03:12
 @LastEditors: Tianling Lyu
 @LastEditTime: 2026-07-02 11:01:50
 @FilePath: /mcgpu_python/mcgpu_python/tests/test_io_interface.py
"""
import ctypes
import sys
import subprocess
from pathlib import Path
from types import SimpleNamespace
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from mcgpu_python.param_parser import read_param


PYD_PATH = ROOT / "bin" / "Release" / "mcgpu_python.pyd"


def _read_exports(pyd_path: Path) -> list[str]:
    cmd = ["dumpbin", "/exports", str(pyd_path)]
    result = subprocess.run(cmd, capture_output=True, text=True, check=True)
    exports = []
    in_table = False
    for line in result.stdout.splitlines():
        if "ordinal" in line and "name" in line:
            in_table = True
            continue
        if not in_table:
            continue
        parts = line.strip().split()
        if len(parts) >= 4 and parts[0].isdigit():
            exports.append(parts[3])
    return exports


def _find_symbol(exports: list[str], needle: str) -> str:
    for symbol in exports:
        if needle in symbol:
            return symbol
    raise RuntimeError(f"Cannot find export containing '{needle}'.")

def _test_read_param(dll: ctypes.PyDLL, symbol: str, filepath: str) -> None:
    test_read_param = getattr(dll, symbol)
    test_read_param.argtypes = [ctypes.py_object]
    test_read_param.restype = None
    params = read_param(filepath)
    test_read_param(params)
    return

def _test_read_input(dll: ctypes.PyDLL, symbol: str) -> None:
    # build test object
    input = {}
    input["material"] = np.arange(12).reshape((3, 2, 2)).astype(np.float32)
    input["density"] = np.arange(12).reshape((3, 2, 2)).astype(np.float32) + 12
    input["dx"] = 0.5
    input["dy"] = 0.6
    input["dz"] = 0.7
    test_read_input = getattr(dll, symbol)
    test_read_input.argtypes = [ctypes.py_object]
    test_read_input.restype = None
    test_read_input(input)
    return

def _test_get_output(dll: ctypes.PyDLL, symbol: str) -> None:
    output = {}
    test_get_output = getattr(dll, symbol)
    test_get_output.argtypes = [ctypes.py_object]
    test_get_output.restype = None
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
    return

def run_tests(run_convert: bool = True) -> None:
    if not PYD_PATH.exists():
        raise FileNotFoundError(f"Missing pyd file: {PYD_PATH}")

    exports = _read_exports(PYD_PATH)
    dll = ctypes.PyDLL(str(PYD_PATH))

    # test read param
    test_read_param_sym = _find_symbol(exports, "test_read_param")
    print("Found symbol: test_read_param")
    file_path = "test/110kVp_water15cm.in"
    _test_read_param(dll, test_read_param_sym, file_path)
    print("test_read_param passed.")

    # test read input
    test_read_input_sym = _find_symbol(exports, "test_read_input")
    print("Found symbol: test_read_input")
    _test_read_input(dll, test_read_input_sym)
    print("test_read_input passed.")

    # test get output
    test_get_output_sym = _find_symbol(exports, "test_get_output")
    print("Found symbol: test_get_output")
    _test_get_output(dll, test_get_output_sym)
    print("test_get_output passed.")

    print("All pyd function smoke tests passed.")
    print(f"Tested symbols from: {PYD_PATH}")


if __name__ == "__main__":
    run_tests()

"""
 @Author: Tianling Lyu
 @Date: 2026-07-01 14:03:12
 @LastEditors: Tianling Lyu
 @LastEditTime: 2026-07-01 15:15:01
 @FilePath: /mcgpu_python/mcgpu_python/tests/test_mcgpu_pyd.py
"""
import ctypes
import sys
import subprocess
from pathlib import Path
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from mcgpu_python.param_parser import read_input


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

def run_tests(run_convert: bool = True) -> None:
    if not PYD_PATH.exists():
        raise FileNotFoundError(f"Missing pyd file: {PYD_PATH}")

    exports = _read_exports(PYD_PATH)
    dll = ctypes.PyDLL(str(PYD_PATH))
    test_read_input_sym = _find_symbol(exports, "test_read_input")

    file_path = "test/110kVp_water15cm.in"
    params = read_input(file_path)

    if run_convert:
        # WARNING: current C++ bridge may crash due to dict attribute access in
        # get_detector_struct_from_pyobject/get_source_struct_from_pyobject.
        test_read_input = getattr(dll, test_read_input_sym)
        test_read_input.argtypes = [ctypes.py_object]
        test_read_input.restype = None
        test_read_input(params)

    print("All pyd function smoke tests passed.")
    print(f"Tested symbols from: {PYD_PATH}")
    print("Found symbol: test_read_input")
    if not run_convert:
        print("Skipped calling test_read_input (use --run-convert to force).")


if __name__ == "__main__":
    run_tests()

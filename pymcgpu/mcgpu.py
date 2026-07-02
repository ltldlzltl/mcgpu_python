import ctypes
import sys
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from .clib import (
    find_symbol,
    load_extension,
    read_exports,
    resolve_extension_path,
)

EXTENSION_BASE_PATH = ROOT / "bin" / "Release" / "mcgpu_python"

class MCGPU:
    def __init__(self, params: dict):
        self.extension_path = resolve_extension_path(EXTENSION_BASE_PATH)
        self.exports = read_exports(self.extension_path)
        self.dll = load_extension(self.extension_path)
        self.params = params
        self.input = {}

    def _set_input(self, material: np.ndarray, density: np.ndarray, dx: float, dy: float, dz: float):
        self.input["material"] = material
        self.input["density"] = density
        self.input["dx"] = dx
        self.input["dy"] = dy
        self.input["dz"] = dz

    def run(self, material: np.ndarray, density: np.ndarray, dx: float, dy: float, dz: float):
        self._set_input(material, density, dx, dy, dz)
        # Find the run_mcgpu symbol
        run_mcgpu_symbol = find_symbol(self.exports, "run_mcgpu")
        output_image = {}

        # Call the run_mcgpu function
        run_mcgpu_func = getattr(self.dll, run_mcgpu_symbol)
        run_mcgpu_func.argtypes = [ctypes.py_object, ctypes.py_object, ctypes.py_object]
        run_mcgpu_func.restype = ctypes.c_bool
        success = run_mcgpu_func(self.params, self.input, output_image)

        if not success:
            raise RuntimeError("run_mcgpu failed.")

        return output_image
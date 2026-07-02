"""
 @Author: Tianling Lyu
 @Date: 2026-07-02 11:25:51
 @LastEditors: Tianling Lyu
 @LastEditTime: 2026-07-02 12:37:47
 @FilePath: /mcgpu_python/pymcgpu/tests/test_mcgpu.py
"""
import ctypes
import os
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from pymcgpu.clib import (
    find_symbol,
    load_extension,
    read_exports,
    resolve_extension_path,
)
from pymcgpu.param_parser import read_param
from pymcgpu.mcgpu import MCGPU

def _test_run_mcgpu(filepath, materialpath, densitypath, targetpath):
    params = read_param(filepath)
    mcgpu = MCGPU(params)
    material = np.fromfile(materialpath, dtype=np.float32).reshape((300, 300, 300))
    density = np.fromfile(densitypath, dtype=np.float32).reshape((300, 300, 300))
    output_image = mcgpu.run(material, density, 0.1, 0.1, 0.1)
    
    # check results
    targetpath = Path(targetpath)
    noScatter = np.fromfile(targetpath / "noScatter.raw", dtype=np.float32).reshape((2, 256, 256))
    compton = np.fromfile(targetpath / "compton.raw", dtype=np.float32).reshape((2, 256, 256))
    rayleigh = np.fromfile(targetpath / "rayleigh.raw", dtype=np.float32).reshape((2, 256, 256))
    multiscatter = np.fromfile(targetpath / "multiscatter.raw", dtype=np.float32).reshape((2, 256, 256))
    if not np.array_equal(output_image["noScatter"], noScatter):
        raise AssertionError("noScatter output does not match expected values.")
    if not np.array_equal(output_image["compton"], compton):
        raise AssertionError("compton output does not match expected values.")
    if not np.array_equal(output_image["rayleigh"], rayleigh):
        raise AssertionError("rayleigh output does not match expected values.")
    if not np.array_equal(output_image["multiscatter"], multiscatter):
        raise AssertionError("multiscatter output does not match expected values.")
    return

if __name__ == "__main__":
    filepath = "test/110kVp_water15cm.in"
    materialpath = "test/column_15cm_material.raw"
    densitypath = "test/column_15cm_density.raw"
    targetpath = ROOT / "output"
    _test_run_mcgpu(filepath, materialpath, densitypath, targetpath)
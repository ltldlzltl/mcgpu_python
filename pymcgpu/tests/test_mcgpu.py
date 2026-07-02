"""
 @Author: Tianling Lyu
 @Date: 2026-07-02 11:25:51
 @LastEditors: Tianling Lyu
 @LastEditTime: 2026-07-02 12:58:08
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
    default_extension_base_path,
)
from pymcgpu.param_parser import read_param
from pymcgpu.mcgpu import MCGPU

def _test_run_mcgpu(filepath, materialpath, densitypath):
    params = read_param(filepath)
    mcgpu = MCGPU(params)
    material = np.fromfile(materialpath, dtype=np.float32).reshape((300, 300, 300))
    density = np.fromfile(densitypath, dtype=np.float32).reshape((300, 300, 300))
    output_image = mcgpu.run(material, density, 0.1, 0.1, 0.1)
    return

if __name__ == "__main__":
    filepath = "test/110kVp_water15cm.in"
    materialpath = "test/column_15cm_material.raw"
    densitypath = "test/column_15cm_density.raw"
    targetpath = ROOT / "output"
    _test_run_mcgpu(filepath, materialpath, densitypath)
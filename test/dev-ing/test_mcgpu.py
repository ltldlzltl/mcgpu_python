"""
 @Author: Tianling Lyu
 @Date: 2026-07-02 11:25:51
 @LastEditors: Tianling Lyu
 @LastEditTime: 2026-07-02 12:58:08
 @FilePath: /mcgpu_python/pymcgpu/tests/test_mcgpu.py
"""
import sys

sys.path.insert(0, "/home/shen/ALL/Project/A_A_LIB/MCGPU_PYTHON")

from pymcgpu.param_parser import read_param
from pymcgpu.mcgpu import MCGPU
from pymcgpu.vox_parser import read_vox

DATA_DIR = "/home/shen/ALL/Project/py/20260707py/data"

def _test_run_mcgpu(filepath, voxfile):
    params = read_param(filepath)
    mcgpu = MCGPU(params)
    vox_data = read_vox(voxfile)
    output_image = mcgpu.run(
        vox_data["material"],
        vox_data["density"],
        vox_data["dx"],
        vox_data["dy"],
        vox_data["dz"],
    )
    return

if __name__ == "__main__":
    filepath = f"{DATA_DIR}/110kVp_mix_attenuated_photon.in"
    voxfile = f"{DATA_DIR}/my_mix_0_1_16.vox"
    _test_run_mcgpu(filepath, voxfile)
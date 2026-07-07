import sys

sys.path.insert(0, "/home/shen/ALL/Project/A_A_LIB/MCGPU_PYTHON")

from pymcgpu.tests.mcgpu_basic_test import test

# # ===== 用户配置 =====
# gpu_id = 0
# param_file = "/home/shen/ALL/Project/py/20260707py/data/110kVp_test.in"
# vox_file = None
# material_files = None
# out_dir = None

# test(
#     gpu_id=gpu_id,
#     param_file=param_file,
#     vox_file=vox_file,
#     material_files=material_files,
#     out_dir=out_dir,
# )

# ===== 用户配置 =====
gpu_id = 0
param_file = "/home/shen/ALL/Project/py/20260707py/data2/a1.in"
vox_file = "/home/shen/ALL/Project/py/20260707py/data2/a2.vox"
material_files = None
out_dir = "/home/shen/ALL/Project/py/20260707py/data2/output"

test(
    gpu_id=gpu_id,
    param_file=param_file,
    vox_file=vox_file,
    material_files=material_files,
    out_dir=out_dir,
)
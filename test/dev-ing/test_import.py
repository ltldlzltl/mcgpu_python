#!/usr/bin/env python3
"""最简单的测试：检查 mcgpu_python.so 能否正常加载"""

import sys

sys.path.insert(0, "/home/shen/ALL/Project/A_A_LIB/MCGPU_PYTHON")

# from pymcgpu.clib import (
#     load_extension,
#     default_extension_base_path,
#     read_exports,
#     find_symbol,
# )

# base = default_extension_base_path()
# print(f"[1/3] 扩展路径: {base}")

# dll = load_extension(base)
# print(f"[2/3] 加载成功!")

# # 用 read_exports + find_symbol 找到实际导出的 C++ 函数
# exports = read_exports(base)
# print(f"[3/3] 查找关键函数:")

# func_names = ["test_read_param", "test_read_input", "run_mcgpu", "GetAttr"]
# for name in func_names:
#     try:
#         symbol = find_symbol(exports, name)
#         print(f"      ✅ {name} → {symbol}")
#     except RuntimeError:
#         print(f"      ❌ {name}（找不到）")


from pymcgpu.mcgpu import MCGPU

mcgpu = MCGPU()
mcgpu.read_params("test/110kVp_water15cm.in")
mcgpu.load_input(material, density)
mcgpu.run()
output = mcgpu.get_output()
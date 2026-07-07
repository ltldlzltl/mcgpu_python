from pymcgpu.param_parser import read_param
from pymcgpu.mcgpu import MCGPU
from pymcgpu.clib import find_symbol
from pymcgpu.vox_parser import read_vox

import os


def test(gpu_id: int, param_file: str, vox_file: str | None = None,
         material_files: list | None = None, out_dir: str | None = None):
    """
    运行一次完整的 MCGPU 仿真测试。

    参数:
        gpu_id:         使用的 GPU 编号
        param_file:     .in 参数文件路径（必须）
        vox_file:       .vox 体素文件路径。为 None 时从 .in 文件的 file_name_voxels 读取。
        material_files: 材料文件路径列表（.mcgpu），最多 20 个。
                       None 时使用 .in 文件中的路径。
        out_dir:        结果输出目录。为 None 时自动生成到 param_file 同级的 output/
    """

    # ============================================================
    # 1. 读取参数文件
    # ============================================================

    print("====================== 读取参数文件 =====================")

    print("[1/5] 读取 .in 参数文件 ...")
    params = read_param(param_file)

    print("[2/5] 读取 GPUID ...")
    params["gpu_id"] = gpu_id

    print("[3/5] 读取体素文件 ...")
    if vox_file:
        params["file_name_voxels"] = vox_file
        vox_data = read_vox(vox_file)
    else:
        vox_file = params.get("file_name_voxels", "")
        if not vox_file:
            raise ValueError(".in 文件中 file_name_voxels 为空，且未传入 vox_file。")
        vox_data = read_vox(vox_file)

    print("[4/5] 读取材料文件 ...")
    if material_files:
        params["file_name_materials"] = material_files

    print("[5/5] 读取输出路径 ...")
    if out_dir:
        OUT_DIR = out_dir
    else:
        fname_out = params.get("file_name_output", "")
        if not fname_out:
            raise ValueError(".in 文件中 file_name_output 为空，且未传入 out_dir。")
        OUT_DIR = os.path.dirname(fname_out)
    print("结果如下：")
    print(f"      GPU ID: {params['gpu_id']}")
    print(f"      参数文件: {param_file}")
    print(f"        总历史粒子数: {params['total_histories']}")
    print(f"      体素文件: {vox_file}")
    print(f"        材料: {vox_data['material'].shape}")
    print(f"        密度: {vox_data['density'].shape}")
    print(f"        体素大小: {vox_data['dx']} x {vox_data['dy']} x {vox_data['dz']}")
    print(f"      材料文件: {params['file_name_materials']}")
    print(f"      输出目录: {OUT_DIR}")

    # ============================================================
    # 2. 创建 MCGPU 实例
    # ============================================================

    print("==================== 创建 MCGPU 实例 ====================")
    mcgpu = MCGPU(params)
    print(f"      扩展路径: {mcgpu.extension_path}")
    print(f"      导出符号: {len(mcgpu.exports)} 个") 

    print("======================= 开始仿真 =======================")
    print(f"      正在运行仿真，请稍候...")
    output = mcgpu.run(
        vox_data["material"],
        vox_data["density"],
        vox_data["dx"],
        vox_data["dy"],
        vox_data["dz"],
    )
    print(f"      ✅ 仿真完成!")
    print(f"      输出键: {list(output.keys())}")

    # 保存结果为 .raw 文件
    os.makedirs(OUT_DIR, exist_ok=True)
    for key, data in output.items():
        filepath = os.path.join(OUT_DIR, f"{key}.raw")
        data.tofile(filepath)
        print(f"      💾 已保存: {filepath}  ({len(data)} 个 float32)")

    print("======================= 仿真结束 =======================")

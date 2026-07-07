# pymcgpu

Python wrapper for MC-GPU (C++/CUDA core + Python interface).

本项目提供了一个 Python 包 [pymcgpu](pymcgpu)，用于：
- 解析 MC-GPU 输入参数文件（`.in`）
- 读取体素数据文件（`.vox`）
- 通过 Python 调用 MC-GPU 动态库执行蒙特卡洛仿真

## 项目结构

- [pymcgpu](pymcgpu) — Python API 与解析工具
- [pymcgpu/native](pymcgpu/native) — 编译好的 `.so` 扩展库
- [src](src) — C++/CUDA 源码
- [3rdparty](3rdparty) — CUDA Samples 辅助头文件
- [test](test) — 测试脚本

## 环境要求

- Linux (x86_64)
- Python >= 3.9
- CMake >= 3.25
- CUDA Toolkit >= 11.1
- GPU: NVIDIA (Compute Capability 7.5+)
- zlib（系统库）

## 安装

### 1. 克隆项目

```bash
git clone <repo_url>
cd MCGPU_PYTHON
```

### 2. 一键配置（推荐）

```bash
bash setup_env.sh              # 默认环境名 mcgpu
bash setup_env.sh my_env       # 自定义环境名
```

### 3. 或手动创建 conda 环境

```bash
conda create -n mcgpu python=3.13
conda activate mcgpu
conda install zlib cmake
pip install numpy

mkdir -p build && cd build
cmake .. && make -j$(nproc)
cd ..
pip install .
```

### 4. 在已有 conda 环境中安装

如果已有 conda 环境，直接安装依赖并编译：

```bash
conda install zlib cmake
pip install numpy

mkdir -p build && cd build
cmake .. && make -j$(nproc)
cd ..
pip install .
```

编译前可按你的 GPU 型号修改 `CMakeLists.txt` 中的 `CMAKE_CUDA_ARCHITECTURES`。当前默认值 `75;80;86;89;90;120` 覆盖 RTX 20xx ~ 50xx 全系列。

## 卸载

### 卸载 Python 包

```bash
pip uninstall pymcgpu -y
```

### 删除 conda 环境

```bash
conda env remove -n mcgpu          # 默认环境名
conda env remove -n my_env         # 自定义环境名
```

### 清除编译产物

```bash
rm -rf build
rm -f pymcgpu/native/mcgpu_python.so
```

项目源码不受影响，可重新编译。

## 快速开始

### 读取参数文件

```python
from pymcgpu.param_parser import read_param

params = read_param("path/to/your_file.in")
print(params["total_histories"], params["gpu_id"])
```

### 读取体素文件

```python
from pymcgpu.vox_parser import read_vox

vox = read_vox("path/to/your_file.vox")
material = vox["material"]   # numpy 数组
density = vox["density"]     # numpy 数组
dx, dy, dz = vox["dx"], vox["dy"], vox["dz"]
```

### 运行仿真

```python
from pymcgpu.mcgpu import MCGPU
from pymcgpu.param_parser import read_param
from pymcgpu.vox_parser import read_vox

params = read_param("path/to/config.in")
vox = read_vox("path/to/data.vox")

runner = MCGPU(params)
output = runner.run(
    vox["material"],
    vox["density"],
    vox["dx"],
    vox["dy"],
    vox["dz"],
)

print(output.keys())
# dict_keys(['noScatter', 'compton', 'rayleigh', 'multiscatter'])
```

### 运行测试

编辑 [test/main_test.py](test/main_test.py)，

如果未使用安装模式，请修改项目引用文件夹路径，

随后修改脚本 MCGPU 参数文件路径并执行：

```bash
python test/main_test.py
```

## 说明

- 本项目基于 [DIDSR/MCGPU](https://github.com/DIDSR/MCGPU) 实现
- 体素数据（`.vox`）和材料数据（`.mcgpu`）需用户自行准备
- 可通过 `params["file_name_materials"]` 在 Python 中动态指定材料文件路径

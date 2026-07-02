# pymcgpu

Python wrapper for MC-GPU (C++/CUDA core + Python interface).

本项目提供了一个 Python 包 [pymcgpu](pymcgpu)，用于：
- 解析 MC-GPU 输入参数文件（`.in`）
- 读取体素数据文件（`.vox` / `.vox.gz`）
- 通过 Python 调用MCGPU动态库执行仿真

## 1. 项目结构

核心目录如下：
- [pymcgpu](pymcgpu): Python API 与解析工具
- [pymcgpu/native](pymcgpu/native): Python 扩展与运行时动态库（安装后包含 `.pyd/.dll`）
- [src](src): C++/CUDA 源码（`mcgpu` 与 `PythonInterface`）

## 2. 环境要求

- Python >= 3.9
- CMake >= 3.25
- NumPy
- CUDA Toolkit >= 11.1（项目当前配置支持多架构）
- Windows + MSVC（当前仓库已按该链路验证，Linux链路尚未验证）

依赖声明见 [pyproject.toml](pyproject.toml)。

## 3. 安装

### 3.1 推荐方式（普通安装）

在项目根目录执行：

```bash
python -m pip install . --no-build-isolation
```
或直接
```bash
pip install .
```

安装过程会：
1. 调用 CMake 配置与构建 `PythonInterface`
2. 生成 `mcgpu_python.pyd` 和依赖运行时库（如 `mcgpu.dll`）
3. 自动拷贝到包目录 `pymcgpu/native`
4. 打包进 wheel 并安装

### 3.2 开发构建（不安装）

```bash
python setup.py build_ext
```

构建产物会出现在 `build/lib.../pymcgpu/native`。

## 4. 快速开始

### 4.1 读取参数文件

```python
from pymcgpu.param_parser import read_param

params = read_param("test/110kVp_water15cm.in")
print(params["total_histories"], params["gpu_id"])
```

### 4.2 读取体素文件

```python
from pymcgpu.vox_parser import read_vox

vox = read_vox("test/column_15cm.vox")
material = vox["material"]
density = vox["density"]
dx, dy, dz = vox["dx"], vox["dy"], vox["dz"]
```

### 4.3 运行 MCGPU

```python
from pymcgpu.mcgpu import MCGPU
from pymcgpu.param_parser import read_param
from pymcgpu.vox_parser import read_vox

params = read_param("test/110kVp_water15cm.in")
vox = read_vox("path_to_your_vox_file")

runner = MCGPU(params)
output = runner.run(
    vox["material"],
    vox["density"],
    vox["dx"],
    vox["dy"],
    vox["dz"],
)

print(output.keys())
```

`output` 是输出结果的 Python 字典，包含`noScatter`, `compton`, `rayleigh`和`multiscatter`四项，分别为无散射、康普顿散射、瑞利散射和混合散射的仿真结果。

MCGPU类的仿真并不强制依赖`.in`文件以及`.vox`文件读取，用户可自行构建输入参数的dict以及仿真输入的三维体数据。

## 8. 说明

- 当前仅以 Windows + MSVC + CUDA 为主线验证。
- 本项目基于[DIDSR/MCGPU](https://github.com/DIDSR/MCGPU)实现。
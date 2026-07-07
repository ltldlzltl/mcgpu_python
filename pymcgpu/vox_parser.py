"""
 @Author: Tianling Lyu
 @Date: 2026-07-02 12:24:37
 @LastEditors: Tianling Lyu
 @LastEditTime: 2026-07-02 14:27:03
 @FilePath: /mcgpu_python/pymcgpu/vox_parser.py
"""
import gzip
from pathlib import Path

import numpy as np


MAX_MATERIALS = 20


def _open_vox(path: Path):
	if path.suffix == ".zip":
		raise ValueError("Only uncompressed .vox or gzip-compressed .vox.gz files are supported.")
	if path.suffix == ".gz":
		return gzip.open(path, "rt", encoding="utf-8", newline="")
	return path.open("r", encoding="utf-8", newline="")

def read_vox(filename: str):
    path = Path(filename)
    if not path.exists():
        raise FileNotFoundError(f"Voxel file does not exist: {path}")

    with _open_vox(path) as handle:
        for line in handle:
            if "[SECTION VOXELS" in line:
                break
        else:
            raise ValueError("Invalid voxel file format: missing [SECTION VOXELS ...] header.")

        dims_line = handle.readline()
        size_line = handle.readline()
        if not dims_line or not size_line:
            raise ValueError("Invalid voxel file format: incomplete voxel header.")

        nx, ny, nz = map(int, dims_line.split()[:3])
        dx, dy, dz = map(float, size_line.split()[:3])

        for line in handle:
            if "[END OF VXH SECTION" in line:
                break
        else:
            raise ValueError("Invalid voxel file format: missing [END OF VXH SECTION].")

        # 读取剩余数据行，用 numpy 批量解析
        total_voxels = nx * ny * nz
        raw = np.loadtxt(handle, max_rows=total_voxels)
        if raw.ndim != 2 or raw.shape[1] < 2:
            raise ValueError(f"Unexpected voxel data shape: {raw.shape}")

        material = raw[:, 0].astype(np.float32)
        density = raw[:, 1].astype(np.float32)

        # 数据空间校验
        if len(density) != total_voxels:
            raise ValueError(
                f"Voxel file ended early: expected {total_voxels} voxels, read {len(density)}."
            )
        if len(material) != total_voxels:
            raise ValueError(
                f"Voxel file ended early: expected {total_voxels} voxels, read {len(material)}."
            )

        # 校验数据合法性（向量化操作，无 Python 循环）
        if np.any(material < 1) or np.any(material > MAX_MATERIALS):
            raise ValueError(
                f"Invalid material ID in voxel data. "
                f"Expected range [1, {MAX_MATERIALS}], "
                f"got [{material.min()}, {material.max()}]."
            )
        if np.any(density < 1.0e-9):
            invalid_idx = np.argwhere(density < 1.0e-9).flatten()[:5]
            raise ValueError(
                f"Invalid voxel density at index {invalid_idx}: "
                f"values must be >= 1.0e-9."
            )

    return {
        "material": material.reshape((nz, ny, nx)),
        "density": density.reshape((nz, ny, nx)),
        "dx": float(dx),
        "dy": float(dy),
        "dz": float(dz),
    }


"""
 @Author: Tianling Lyu
 @Date: 2026-07-02 12:24:37
 @LastEditors: Tianling Lyu
 @LastEditTime: 2026-07-02 12:44:29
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


def _iter_data_lines(handle):
	for line in handle:
		stripped = line.strip()
		if not stripped or stripped.startswith("#"):
			continue
		yield stripped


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

		total_voxels = nx * ny * nz
		material = np.empty(total_voxels, dtype=np.float32)
		density = np.empty(total_voxels, dtype=np.float32)
		density_max = np.full(MAX_MATERIALS, -999.0, dtype=np.float32)

		index = 0
		for line in _iter_data_lines(handle):
			parts = line.split()
			if len(parts) < 2:
				continue

			material_id = int(parts[0])
			voxel_density = float(parts[1])

			if material_id < 1:
				raise ValueError(f"Invalid voxel material number at voxel {index + 1}: {material_id}")
			if material_id > MAX_MATERIALS:
				raise ValueError(
					f"Voxel material number too high at voxel {index + 1}: {material_id} > {MAX_MATERIALS}"
				)
			if voxel_density < 1.0e-9:
				raise ValueError(
					f"Invalid voxel density at voxel {index + 1}: {voxel_density}"
				)
			if index >= total_voxels:
				raise ValueError("Voxel file contains more data rows than declared in the header.")

			material[index] = np.float32(material_id)
			density[index] = np.float32(voxel_density)
			density_max[material_id - 1] = max(density_max[material_id - 1], voxel_density)
			index += 1

		if index != total_voxels:
			raise ValueError(
				f"Voxel file ended early: expected {total_voxels} voxels, read {index}."
			)

	return {
		"material": material.reshape((nz, ny, nx)),
		"density": density.reshape((nz, ny, nx)),
		"dx": float(dx),
		"dy": float(dy),
		"dz": float(dz),
	}
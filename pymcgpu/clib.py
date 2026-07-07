from __future__ import annotations

import ctypes
import importlib.machinery
import platform
import subprocess
from pathlib import Path
from typing import Iterable


def default_extension_base_path() -> Path:
	"""Return the preferred extension-module base path.

	When the package is installed, the native library is expected under
	``pymcgpu/native``. In the source tree, fall back to the repository build
	output under ``bin/Release``.
	"""
	package_root = Path(__file__).resolve().parent
	installed_base = package_root / "native" / "mcgpu_python"
	if _has_extension_candidate(installed_base):
		return installed_base

	repo_root = package_root.parent
	repo_base = repo_root / "bin" / "Release" / "mcgpu_python"
	if _has_extension_candidate(repo_base):
		return repo_base

	return installed_base


def _has_extension_candidate(base_path: Path) -> bool:
	if base_path.exists():
		return True
	if base_path.suffix:
		return False
	for suffix in importlib.machinery.EXTENSION_SUFFIXES:
		if base_path.with_name(base_path.name + suffix).exists():
			return True
	if base_path.with_suffix(".pyd").exists():
		return True
	if base_path.with_suffix(".so").exists():
		return True
	if base_path.with_suffix(".dll").exists():
		return True
	return False


def _candidate_tool_commands() -> list[list[str]]:
	if platform.system() == "Windows":
		return [["dumpbin", "/exports"]]
	return [["nm", "-D", "--defined-only"], ["objdump", "-T"]]


def resolve_extension_path(base_path: Path | str) -> Path:
	"""Resolve an extension module path across platforms.

	If *base_path* already points to an existing file, it is returned as-is.
	Otherwise, the function tries common extension suffixes for the current
	platform, including ``.pyd`` on Windows and shared-object suffixes on Unix.
	"""
	path = Path(base_path)
	if path.exists():
		return path

	if path.suffix:
		candidates = [path]
	else:
		candidates = []
		for suffix in importlib.machinery.EXTENSION_SUFFIXES:
			candidates.append(path.with_name(path.name + suffix))
		candidates.append(path.with_suffix(".pyd"))
		candidates.append(path.with_suffix(".so"))
		candidates.append(path.with_suffix(".dll"))

	for candidate in candidates:
		if candidate.exists():
			return candidate

	raise FileNotFoundError(f"Cannot resolve extension module path for: {path}")


def read_exports(library_path: Path | str) -> list[str]:
	"""Return exported symbol names for a native extension library.

	Windows uses ``dumpbin /exports`` when available. POSIX platforms first try
	``nm -D --defined-only`` and then fall back to ``objdump -T``.
	"""
	path = resolve_extension_path(library_path)
	last_error: Exception | None = None

	for command in _candidate_tool_commands():
		cmd = command + [str(path)]
		try:
			result = subprocess.run(cmd, capture_output=True, text=True, check=True)
		except (FileNotFoundError, subprocess.CalledProcessError) as exc:
			last_error = exc
			continue
		exports = _parse_export_text(result.stdout)
		if exports:
			return exports

	if last_error is not None:
		raise RuntimeError(f"Failed to read exports for {path}: {last_error}") from last_error
	raise RuntimeError(f"Failed to read exports for {path}")


def _parse_export_text(text: str) -> list[str]:
	exports: list[str] = []
	for line in text.splitlines():
		parts = line.strip().split()
		if not parts:
			continue

		# dumpbin /exports
		if len(parts) >= 4 and parts[0].isdigit() and parts[1].isdigit():
			exports.append(parts[-1])
			continue

		# nm -D --defined-only: last token is usually the symbol name
		if len(parts) >= 2 and parts[0] in {"T", "t", "B", "b", "D", "d", "R", "r", "W", "w"}:
			exports.append(parts[-1])
			continue

		# objdump -T: symbol is commonly in the last column
		if " ." in line or "\t" in line:
			exports.append(parts[-1])

	# Remove obvious headers / placeholders and duplicates while keeping order.
	seen: set[str] = set()
	filtered: list[str] = []
	for symbol in exports:
		if not symbol or symbol in seen:
			continue
		if symbol.lower() in {"name", "ordinal", "exports"}:
			continue
		seen.add(symbol)
		filtered.append(symbol)
	return filtered


def find_symbol(exports: Iterable[str], needle: str) -> str:
	for symbol in exports:
		if needle in symbol:
			return symbol
	raise RuntimeError(f"Cannot find export containing '{needle}'.")


def load_extension(library_path: Path | str) -> ctypes.CDLL:
	"""Load a Python extension module with the GIL preserved."""
	path = resolve_extension_path(library_path)
	return ctypes.PyDLL(str(path))

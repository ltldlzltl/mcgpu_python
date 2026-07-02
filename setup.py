from __future__ import annotations

import os
import shutil
import subprocess
import sys
from pathlib import Path

from setuptools import Extension, find_packages, setup
from setuptools.command.build_ext import build_ext as _build_ext


ROOT = Path(__file__).resolve().parent


class CMakeExtension(Extension):
    def __init__(self, name: str, sourcedir: str = "") -> None:
        super().__init__(name, sources=[])
        self.sourcedir = Path(sourcedir or ROOT).resolve()


class build_ext(_build_ext):
    def _copy_native_artifacts(self, build_dir: Path, extdir: Path) -> None:
        """Copy required native runtime artifacts next to the extension module."""
        extdir.mkdir(parents=True, exist_ok=True)

        patterns = [
            "mcgpu.dll",
            "mcgpu*.dll",
            "mcgpu_python*.pyd",
            "*.pyd",
            "*.dll",
        ]

        copied: set[Path] = set()

        for pattern in patterns:
            for src in build_dir.rglob(pattern):
                if not src.is_file():
                    continue

                # Skip obvious non-runtime files from Visual Studio projects.
                if src.suffix.lower() in {".lib", ".exp", ".pdb", ".obj"}:
                    continue

                dst = extdir / src.name
                if dst in copied:
                    continue

                shutil.copy2(src, dst)
                copied.add(dst)

    def build_extension(self, ext: Extension) -> None:
        if not isinstance(ext, CMakeExtension):
            super().build_extension(ext)
            return

        ext_fullpath = Path(self.get_ext_fullpath(ext.name))
        extdir = ext_fullpath.parent
        extdir.mkdir(parents=True, exist_ok=True)

        build_dir = Path(self.build_temp) / ext.name.replace(".", "_")
        # A copied source tree can contain a stale CMake cache from another path.
        if (build_dir / "CMakeCache.txt").exists():
            shutil.rmtree(build_dir, ignore_errors=True)
        build_dir.mkdir(parents=True, exist_ok=True)

        configure_args = [
            "cmake",
            "-S",
            str(ext.sourcedir),
            "-B",
            str(build_dir),
            f"-DPython3_EXECUTABLE={sys.executable}",
            f"-DCMAKE_LIBRARY_OUTPUT_DIRECTORY={extdir}",
            f"-DCMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE={extdir}",
            f"-DCMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG={extdir}",
            f"-DCMAKE_RUNTIME_OUTPUT_DIRECTORY={extdir}",
            f"-DCMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE={extdir}",
            f"-DCMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG={extdir}",
            f"-DCMAKE_ARCHIVE_OUTPUT_DIRECTORY={build_dir / 'lib'}",
            "-DCMAKE_BUILD_TYPE=Release",
        ]

        env = os.environ.copy()
        subprocess.check_call(configure_args, cwd=ROOT, env=env)
        subprocess.check_call(
            [
                "cmake",
                "--build",
                str(build_dir),
                "--config",
                "Release",
                "--target",
                "PythonInterface",
            ],
            cwd=ROOT,
            env=env,
        )

        self._copy_native_artifacts(build_dir, extdir)


setup(
    packages=find_packages(include=["pymcgpu", "pymcgpu.*"]),
    include_package_data=True,
    package_data={"pymcgpu.native": ["*.pyd", "*.dll", "*.so", "*.dylib"]},
    ext_modules=[CMakeExtension("pymcgpu.native.mcgpu_python")],
    cmdclass={"build_ext": build_ext},
)
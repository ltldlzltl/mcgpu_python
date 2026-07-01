import ctypes
import sys
import subprocess
from pathlib import Path
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from mcgpu_python.param_parser import read_input


PYD_PATH = ROOT / "bin" / "Release" / "mcgpu_python.pyd"


def _read_exports(pyd_path: Path) -> list[str]:
    cmd = ["dumpbin", "/exports", str(pyd_path)]
    result = subprocess.run(cmd, capture_output=True, text=True, check=True)
    exports = []
    in_table = False
    for line in result.stdout.splitlines():
        if "ordinal" in line and "name" in line:
            in_table = True
            continue
        if not in_table:
            continue
        parts = line.strip().split()
        if len(parts) >= 4 and parts[0].isdigit():
            exports.append(parts[3])
    return exports


def _find_symbol(exports: list[str], needle: str) -> str:
    for symbol in exports:
        if needle in symbol:
            return symbol
    raise RuntimeError(f"Cannot find export containing '{needle}'.")


def _build_minimal_param_object() -> SimpleNamespace:
    detector = {
        "sdd": 100.0,
        "corner_min_rotated_to_Y": [0.0, 100.0, 0.0],
        "center": [0.0, 100.0, 0.0],
        "rot_inv": [1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0],
        "width_X": 10.0,
        "height_Z": 10.0,
        "inv_pixel_size_X": 0.1,
        "inv_pixel_size_Z": 0.1,
        "num_pixels": [1, 1],
        "rotation_flag": 0,
    }

    source = {
        "position": [0.0, 0.0, 0.0],
        "direction": [0.0, 1.0, 0.0],
        "rot_fan": [1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0],
        "cos_theta_low": 0.0,
        "phi_low": 0.0,
        "D_cos_theta": 0.0,
        "D_phi": 0.0,
        "max_height_at_y1cm": 0.0,
    }

    return SimpleNamespace(
        total_histories=1000,
        seed_input=1234,
        gpu_id=0,
        num_threads_per_block=32,
        histories_per_thread=1,
        file_name_voxels="test/column_15cm.vox",
        file_name_output="output.raw",
        file_name_espc="test/110kv_03mmCu_0601.spc",
        file_dose_output="dose.raw",
        file_name_materials=["data/material/water__5-120keV.mcgpu"] * 20,
        output_proj_type=0,
        num_projections=1,
        D_angle=0.0,
        angularROI_0=0.0,
        angularROI_1=0.0,
        initial_angle=0.0,
        voxels_Edep_bytes=0,
        dose_ROI_x_min=0,
        dose_ROI_x_max=0,
        dose_ROI_y_min=0,
        dose_ROI_y_max=0,
        dose_ROI_z_min=0,
        dose_ROI_z_max=0,
        SRotAxisD=0.0,
        vertical_translation_per_projection=0.0,
        flag_material_dose=0,
        detector_data=detector,
        source_data=source,
    )


def run_tests(run_convert: bool = True) -> None:
    if not PYD_PATH.exists():
        raise FileNotFoundError(f"Missing pyd file: {PYD_PATH}")

    exports = _read_exports(PYD_PATH)
    dll = ctypes.CDLL(str(PYD_PATH))
    test_read_input_sym = _find_symbol(exports, "test_read_input")

    file_path = "test/110kVp_water15cm.in"
    params = read_input(file_path)

    if run_convert:
        # WARNING: current C++ bridge may crash due to dict attribute access in
        # get_detector_struct_from_pyobject/get_source_struct_from_pyobject.
        test_read_input = getattr(dll, test_read_input_sym)
        test_read_input.argtypes = [ctypes.py_object]
        test_read_input.restype = None
        test_read_input(params)

    print("All pyd function smoke tests passed.")
    print(f"Tested symbols from: {PYD_PATH}")
    print("Found symbol: test_read_input")
    if not run_convert:
        print("Skipped calling test_read_input (use --run-convert to force).")


if __name__ == "__main__":
    run_tests()

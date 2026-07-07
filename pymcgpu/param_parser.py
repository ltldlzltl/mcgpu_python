import math


MAX_NUM_PROJECTIONS = 720
MAX_MATERIALS = 20
PI = math.pi
RAD2DEG = 180.0 / PI
DEG2RAD = PI / 180.0


def _trim_name(line: str) -> str:
	i = 0
	n = len(line)
	while i < n and line[i] == " ":
		i += 1

	out = []
	while i < n and line[i] not in (" ", "#", "\n", "\r"):
		out.append(line[i])
		i += 1
	return "".join(out)


def _next_trimmed_line(fp):
	while True:
		line = fp.readline()
		if line == "":
			return None

		a = 0
		n = len(line)
		while a < n and line[a] == " ":
			a += 1

		b = a
		while b < n and line[b] not in ("\n", "#"):
			b += 1

		trimmed = line[a:b]
		if trimmed != "":
			return trimmed


def _seek_section(fp, section_text: str, err_msg: str) -> None:
	while True:
		line = fp.readline()
		if line == "":
			raise ValueError(err_msg)
		if section_text in line:
			return


def _parse_yes_no(value: str, err_msg: str) -> bool:
	low = value[:2].lower()
	if low == "ye":
		return True
	if low == "no":
		return False
	raise ValueError(err_msg)


def _normalize3(x: float, y: float, z: float):
	inv = 1.0 / math.sqrt(x * x + y * y + z * z)
	return x * inv, y * inv, z * inv


def read_param(file_path: str) -> dict:
	params = {
		"total_histories": 0,
		"seed_input": 0,
		"gpu_id": 0,
		"num_threads_per_block": 0,
		"histories_per_thread": 0,
		"file_name_espc": "",
		"source_data": [
			{
				"position": [0.0, 0.0, 0.0],
				"direction": [0.0, 1.0, 0.0],
				"rot_fan": [0.0] * 9,
				"cos_theta_low": 0.0,
				"phi_low": 0.0,
				"D_cos_theta": 0.0,
				"D_phi": 0.0,
				"max_height_at_y1cm": 0.0,
			}
		],
		"output_proj_type": 0,
		"file_name_output": "",
		"detector_data": [
			{
				"num_pixels": [0, 0],
				"total_num_pixels": 0,
				"width_X": 0.0,
				"height_Z": 0.0,
				"inv_pixel_size_X": 0.0,
				"inv_pixel_size_Z": 0.0,
				"sdd": 0.0,
				"rot_inv": [0.0] * 9,
				"rotation_flag": 0,
				"corner_min_rotated_to_Y": [0.0, 0.0, 0.0],
				"center": [0.0, 0.0, 0.0],
			}
		],
		"num_projections": 0,
		"D_angle": -1.0,
		"angularROI_0": 0.0,
		"angularROI_1": 0.0,
		"initial_angle": 0.0,
		"SRotAxisD": -1.0,
		"vertical_translation_per_projection": 0.0,
		"flag_material_dose": 0,
		"file_dose_output": "",
		"dose_ROI_x_min": -1,
		"dose_ROI_x_max": -1,
		"dose_ROI_y_min": -1,
		"dose_ROI_y_max": -1,
		"dose_ROI_z_min": -1,
		"dose_ROI_z_max": -1,
		"file_name_voxels": "",
		"file_name_materials": [""] * MAX_MATERIALS,
	}

	with open(file_path, "r", encoding="utf-8") as fp:
		_seek_section(
			fp,
			"SECTION SIMULATION CONFIG v.2009-05-12",
			"Input file is not readable or missing SECTION SIMULATION CONFIG v.2009-05-12.",
		)
		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing total histories.")
		params["total_histories"] = int(float(line) + 0.0001)

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing seed input.")
		params["seed_input"] = int(line.split()[0])

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing GPU id.")
		params["gpu_id"] = int(line.split()[0])

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing threads per block.")
		params["num_threads_per_block"] = int(line.split()[0])
		if params["num_threads_per_block"] % 32 != 0:
			raise ValueError(
				"The input number of GPU threads per CUDA block must be a multiple of 32."
			)

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing histories per thread.")
		params["histories_per_thread"] = int(line.split()[0])

		_seek_section(
			fp,
			"SECTION SOURCE v.2011-07-12",
			"Input file is not readable or missing SECTION SOURCE v.2011-07-12.",
		)

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing energy spectrum file.")
		params["file_name_espc"] = _trim_name(line)

		src = params["source_data"][0]
		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing source position.")
		x, y, z = map(float, line.split()[:3])
		src["position"] = [x, y, z]

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing source direction.")
		u, v, w = map(float, line.split()[:3])
		u, v, w = _normalize3(u, v, w)
		src["direction"] = [u, v, w]

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing source aperture angles.")
		phi_aperture, theta_aperture = map(float, line.split()[:2])

		if theta_aperture > 180.0:
			raise ValueError("Input polar aperture must be in [0,180] degrees.")
		if phi_aperture > 360.0:
			raise ValueError("Input azimuthal aperture must be in [0,360] degrees.")

		src["cos_theta_low"] = math.cos((90.0 - 0.5 * theta_aperture) * DEG2RAD)
		src["D_cos_theta"] = -2.0 * src["cos_theta_low"]
		src["phi_low"] = (90.0 - 0.5 * phi_aperture) * DEG2RAD
		src["D_phi"] = phi_aperture * DEG2RAD
		src["max_height_at_y1cm"] = math.tan(0.5 * theta_aperture * DEG2RAD)

		if abs(theta_aperture) < 1.0e-7:
			theta_aperture = 1.0e-7
			src["cos_theta_low"] = 0.0
			src["D_cos_theta"] = 0.0
			src["max_height_at_y1cm"] = 0.0
		if abs(phi_aperture) < 1.0e-7:
			phi_aperture = 1.0e-7
			src["phi_low"] = 90.0 * DEG2RAD
			src["D_phi"] = 0.0

		_seek_section(
			fp,
			"SECTION IMAGE DETECTOR v.2009-12-02",
			"Input file is not readable or missing SECTION IMAGE DETECTOR v.2009-12-02.",
		)

		det = params["detector_data"][0]

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing output projection type.")
		params["output_proj_type"] = int(line.split()[0])

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing output image file name.")
		params["file_name_output"] = _trim_name(line)

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing detector pixel counts.")
		nx_f, ny_f = map(float, line.split()[:2])
		det["num_pixels"] = [int(nx_f + 0.001), int(ny_f + 0.001)]
		det["total_num_pixels"] = det["num_pixels"][0] * det["num_pixels"][1]

		if det["total_num_pixels"] < 1 or det["total_num_pixels"] > 99999999:
			raise ValueError("Invalid number of pixels in the detector.")

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing detector size.")
		width_x, height_z = map(float, line.split()[:2])
		det["width_X"] = width_x
		det["height_Z"] = height_z
		det["inv_pixel_size_X"] = det["num_pixels"][0] / det["width_X"]
		det["inv_pixel_size_Z"] = det["num_pixels"][1] / det["height_Z"]

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing source-to-detector distance.")
		det["sdd"] = float(line.split()[0])
		if det["sdd"] < 1.0e-6:
			raise ValueError("The source-to-detector distance must be positive.")

		detector_center = [
			src["position"][0] + src["direction"][0] * det["sdd"],
			src["position"][1] + src["direction"][1] * det["sdd"],
			src["position"][2] + src["direction"][2] * det["sdd"],
		]

		if theta_aperture < -1.0e-7 or phi_aperture < -1.0e-7:
			theta_aperture = 2.0 * math.atan(0.5 * det["height_Z"] / det["sdd"]) * RAD2DEG
			phi_aperture = 2.0 * math.atan(0.5 * det["width_X"] / det["sdd"]) * RAD2DEG
			src["cos_theta_low"] = math.cos((90.0 - 0.5 * theta_aperture) * DEG2RAD)
			src["D_cos_theta"] = -2.0 * src["cos_theta_low"]
			src["phi_low"] = (90.0 - 0.5 * phi_aperture) * DEG2RAD
			src["D_phi"] = phi_aperture * DEG2RAD
			src["max_height_at_y1cm"] = math.tan(0.5 * theta_aperture * DEG2RAD)

		_seek_section(
			fp,
			"SECTION CT SCAN TRAJECTORY v.2011-10-25",
			"Input file is not readable or missing SECTION CT SCAN TRAJECTORY v.2011-10-25.",
		)

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing number of projections.")
		params["num_projections"] = int(line.split()[0])
		if params["num_projections"] == 0:
			params["num_projections"] = 1

		if abs(params["num_projections"]) > 1 and abs(src["direction"][2]) > 0.00001:
			raise ValueError(
				"CT scan simulation requires source direction perpendicular to Z axis (w=0)."
			)
		if abs(params["num_projections"]) > MAX_NUM_PROJECTIONS:
			raise ValueError(
				"Invalid number of projections. Increase MAX_NUM_PROJECTIONS in code if needed."
			)

		if params["num_projections"] != 1:
			line = _next_trimmed_line(fp)
			if line is None:
				raise ValueError("Missing angle between projections.")
			params["D_angle"] = float(line.split()[0]) * DEG2RAD

			initial_angle = math.acos(src["direction"][0])
			if src["direction"][1] < 0:
				initial_angle = -initial_angle
			if initial_angle < 0.0:
				initial_angle += 2.0 * PI
			initial_angle -= PI
			if initial_angle < 0.0:
				initial_angle += 2.0 * PI
			params["initial_angle"] = initial_angle

			line = _next_trimmed_line(fp)
			if line is None:
				raise ValueError("Missing angular ROI.")
			a0, a1 = map(float, line.split()[:2])
			params["angularROI_0"] = (a0 - 0.00001) * DEG2RAD
			params["angularROI_1"] = (a1 + 0.00001) * DEG2RAD

			line = _next_trimmed_line(fp)
			if line is None:
				raise ValueError("Missing source-to-rotation axis distance.")
			params["SRotAxisD"] = float(line.split()[0])
			if params["SRotAxisD"] < 0.0 or params["SRotAxisD"] > det["sdd"]:
				raise ValueError("Invalid source-to-rotation axis distance.")

			line = _next_trimmed_line(fp)
			if line is None:
				raise ValueError("Missing vertical translation per projection.")
			params["vertical_translation_per_projection"] = float(line.split()[0])

		while True:
			line = fp.readline()
			if line == "":
				raise ValueError(
					"Input file is not readable or missing SECTION DOSE DEPOSITION v.2012-12-12."
				)
			if "SECTION DOSE DEPOSITION v.2011-02-18" in line:
				raise ValueError("Please update input file to DOSE DEPOSITION v.2012-12-12.")
			if "SECTION DOSE DEPOSITION v.2012-12-12" in line:
				break

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing material dose tally flag.")
		params["flag_material_dose"] = 1 if _parse_yes_no(
			line,
			"Answer YES or NO in SECTION DOSE DEPOSITION.",
		) else 0

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing voxel dose tally flag.")
		voxel_dose_on = _parse_yes_no(line, "Answer YES or NO in SECTION DOSE DEPOSITION.")

		if voxel_dose_on:
			line = _next_trimmed_line(fp)
			if line is None:
				raise ValueError("Missing dose output file name.")
			params["file_dose_output"] = _trim_name(line)

			line = _next_trimmed_line(fp)
			if line is None:
				raise ValueError("Missing X dose ROI.")
			x_min, x_max = map(int, line.split()[:2])
			line = _next_trimmed_line(fp)
			if line is None:
				raise ValueError("Missing Y dose ROI.")
			y_min, y_max = map(int, line.split()[:2])
			line = _next_trimmed_line(fp)
			if line is None:
				raise ValueError("Missing Z dose ROI.")
			z_min, z_max = map(int, line.split()[:2])

			params["dose_ROI_x_min"] = x_min - 1
			params["dose_ROI_x_max"] = x_max - 1
			params["dose_ROI_y_min"] = y_min - 1
			params["dose_ROI_y_max"] = y_max - 1
			params["dose_ROI_z_min"] = z_min - 1
			params["dose_ROI_z_max"] = z_max - 1

			if (
				params["dose_ROI_x_min"] > params["dose_ROI_x_max"]
				or params["dose_ROI_y_min"] > params["dose_ROI_y_max"]
				or params["dose_ROI_z_min"] > params["dose_ROI_z_max"]
				or params["dose_ROI_x_min"] < 0
				or params["dose_ROI_y_min"] < 0
				or params["dose_ROI_z_min"] < 0
			):
				raise ValueError("Invalid region-of-interest for dose deposition.")
		else:
			params["dose_ROI_x_min"] = 32500
			params["dose_ROI_x_max"] = -32500
			params["dose_ROI_y_min"] = 32500
			params["dose_ROI_y_max"] = -32500
			params["dose_ROI_z_min"] = 32500
			params["dose_ROI_z_max"] = -32500

		_seek_section(
			fp,
			"SECTION VOXELIZED GEOMETRY FILE v.2009-11-30",
			"Input file is not readable or missing SECTION VOXELIZED GEOMETRY FILE v.2009-11-30.",
		)

		line = _next_trimmed_line(fp)
		if line is None:
			raise ValueError("Missing voxel geometry file name.")
		params["file_name_voxels"] = _trim_name(line)

		_seek_section(
			fp,
			"SECTION MATERIAL",
			"Input file is not readable or missing SECTION MATERIAL FILE LIST.",
		)

		for i in range(MAX_MATERIALS):
			line = _next_trimmed_line(fp)
			if line is None:
				params["file_name_materials"][i] = ""
			else:
				params["file_name_materials"][i] = _trim_name(line)

	sx = src["direction"][0]
	sy = src["direction"][1]
	sz = src["direction"][2]

	rot_x = math.acos(sz) - 0.5 * PI
	if sx * sx + sy * sy > 1.0e-8:
		denom = math.sqrt(sx * sx + sy * sy)
		if sy >= 0.0:
			rot_z = 0.5 * PI - math.acos(sx / denom)
		else:
			rot_z = 0.5 * PI - (-math.acos(sx / denom))
	else:
		rot_z = 0.0

	cos_rx = math.cos(rot_x)
	cos_rz = math.cos(rot_z)
	sin_rx = math.sin(rot_x)
	sin_rz = math.sin(rot_z)

	det["rot_inv"] = [
		cos_rz,
		-sin_rz,
		0.0,
		cos_rx * sin_rz,
		cos_rx * cos_rz,
		-sin_rx,
		sin_rx * sin_rz,
		sin_rx * cos_rz,
		cos_rx,
	]

	if sy > 0.99999 and params["num_projections"] == 1:
		det["rotation_flag"] = 0
		det["corner_min_rotated_to_Y"] = [
			detector_center[0], # x
			detector_center[1], # y
			detector_center[2] # z
		]
	else:
		det["rotation_flag"] = 1
		det["corner_min_rotated_to_Y"] = [
			detector_center[0] * det["rot_inv"][0]
			+ detector_center[1] * det["rot_inv"][1]
			+ detector_center[2] * det["rot_inv"][2],
			detector_center[0] * det["rot_inv"][3]
			+ detector_center[1] * det["rot_inv"][4]
			+ detector_center[2] * det["rot_inv"][5],
			detector_center[0] * det["rot_inv"][6]
			+ detector_center[1] * det["rot_inv"][7]
			+ detector_center[2] * det["rot_inv"][8],
        ]

	det["corner_min_rotated_to_Y"][0] -= 0.5 * det["width_X"]
	det["corner_min_rotated_to_Y"][2] -= 0.5 * det["height_Z"]

	det["center"] = [
		src["position"][0] + sx * det["sdd"],
		src["position"][1] + sy * det["sdd"],
		src["position"][2] + sz * det["sdd"],
    ]

	if det["rotation_flag"] == 1:
		rot_x = 0.5 * PI - math.acos(sz)
		rot_z = math.atan2(sy, sx) - 0.5 * PI
		cos_rx = math.cos(rot_x)
		cos_rz = math.cos(rot_z)
		sin_rx = math.sin(rot_x)
		sin_rz = math.sin(rot_z)
		src["rot_fan"] = [
			cos_rz,
			-cos_rx * sin_rz,
			sin_rx * sin_rz,
			sin_rz,
			cos_rx * cos_rz,
			-sin_rx * cos_rz,
			0.0,
			sin_rx,
			cos_rx,
		]

	return params


if __name__ == "__main__":
	file_path = "../test/110kVp_water15cm.in"
	params = read_param(file_path)
	print(params)
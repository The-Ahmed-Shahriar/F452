import csv
from pathlib import Path
from typing import Callable


# ================== #
# ===== Config ===== #
# ================== #

OUTPUT_FILE = "train_data.h"
FLOAT_TYPE_NAME = "Float"

VELOCITIES_ARRAY_NAME = "VELOCITIES"
ACCELERATIONS_ARRAY_NAME = "ACCELERATIONS"
STOPDIST_ARRAY_NAME = "STOPDIST"

tracks = ['c', 'd']
trains = [13, 14, 15, 17, 18, 55]
speeds = [6, 8, 10, 12, 14]
speed_pairs = [(6,10),(6,14),(10,6),(10,14),(14,6),(14,10)]
SHIFT = 16

VelocitiesStruct = list[list[list[float]]]
AccelerationsStruct = list[list[list[float]]]
StopdistsStruct = list[int]
DataWrapper = Callable[[int,any],int]

C_RESET = "\033[0m"
C_RED = "\033[31m"
C_GREEN = "\033[32m"
C_YELLOW = "\033[33m"
C_BLUE = "\033[34m"


# ==================== #
# ===== Velocity ===== #
# ==================== #

def average_velocity_from_csv(csv_path: Path) -> float:
	distance = 0
	time = 0

	# format: ID, Timestamp, SrcSensor, DstSensor, Distance, Interval, Velocity
	with open(csv_path, newline="") as f:
		reader = csv.reader(f)
		next(reader)  # skip header
		for row in reader:
			if not row: continue
			distance += int(row[4])
			time += int(row[5])

	if time == 0: return 0.0
	return float(distance) / float(time)

def compute_velocities_from_csv_fleet(precision: int=3) -> VelocitiesStruct:
	velocities = [[[0.0 for _ in speeds] for _ in trains] for _ in tracks]

	# Compute averages into organized arrays
	for i,track in enumerate(tracks):
		for j,train in enumerate(trains):
			for k,speed in enumerate(speeds):
				csv_file = Path(f"train_{train}/velocity_{track}_{speed}.csv")
				if not csv_file.exists():
					raise FileNotFoundError(csv_file)
				avg = average_velocity_from_csv(csv_file)
				velocities[i][j][k] = avg
				print(f"\t{csv_file}: {velocities[i][j][k]:.{precision}f}")

	return velocities


# ======================== #
# ===== Acceleration ===== #
# ======================== #

def average_acceleration_from_csv(csv_path: Path, velocity1: float, velocity2: float) -> float:
	dvsum = 0
	dtsum = 0
	dv = velocity2-velocity1

	# format: ID, Timestamp, Speed1, Speed2, Velocity1, Velocity2, AvgVelocity, Distance,
	#         Interval, Velocity, Acceleration
	with open(csv_path, newline="") as f:
		reader = csv.reader(f)
		next(reader)  # skip header
		for row in reader:
			if not row: continue
			t, v, va = int(row[8]), int(row[7])/int(row[8]), float(row[6])
			if v > va:
				dvsum += dv
				dtsum += 2*t*(velocity2-v)/dv
			else:
				dvsum += 2*v - velocity1
				dtsum += t

	if dtsum == 0: return 0.0
	return float(dvsum) / float(dtsum)

def compute_accelerations_from_csv_fleet(velocities: VelocitiesStruct, precision: int=5) -> AccelerationsStruct:
	accelerations = [[[0.0 for _ in speed_pairs] for _ in trains] for _ in tracks]

	# Compute averages into organized arrays
	for i,track in enumerate(tracks):
		for j,train in enumerate(trains):
			for k,(speed1,speed2) in enumerate(speed_pairs):
				csv_file = Path(f"train_{train}/acceleration_{track}_{speed1}_{speed2}.csv")
				if not csv_file.exists():
					raise FileNotFoundError(csv_file)
				avg = average_acceleration_from_csv(csv_file, velocities[i][j][speeds.index(speed1)], velocities[i][j][speeds.index(speed2)])
				accelerations[i][j][k] = avg
				print(f"\t{csv_file}: {accelerations[i][j][k]:.{precision}f}")

	return accelerations


# ============================= #
# ===== Stopping Distance ===== #
# ============================= #

def average_stopdist_from_csv(csv_path: Path) -> int:
	sdsum = 0
	sdcnt = 0

	# format: ID,Timestamp,SensDist,StopDist
	with open(csv_path, newline="") as f:
		reader = csv.reader(f)
		next(reader)  # skip header
		for row in reader:
			if not row: continue
			sdsum += int(row[3])
			sdcnt += 1

	if sdcnt == 0: return 0
	return sdsum // sdcnt

def compute_stopdists_from_csv_fleet() -> StopdistsStruct:
	stopdists = [0 for _ in speeds]

	# Compute averages into organized arrays
	for k,speed in enumerate(speeds):
		csv_file = Path(f"stopdist/stopping_d_{speed}.csv")
		if not csv_file.exists():
			raise FileNotFoundError(csv_file)
		avg = average_stopdist_from_csv(csv_file)
		stopdists[k] = avg
		print(f"\t{csv_file}: {stopdists[k]}")

	return stopdists


# ==================================== #
# ===== Header Generator Helpers ===== #
# ==================================== #

def float_to_fixed_fraction_raw(value: float, shift: int=SHIFT) -> int:
	"""
	Convert a float into numerator/denominator form
	compatible with your float_t(numerator, denominator).
	"""
	scale = 1 << shift
	raw = int(round(value * scale))
	return raw

# --- Prologue --- #
def generate_prologue(out) -> None:
	print(f"\t prologue ...")
	out.write("/* THIS FILE IS GENERATED CODE -- DO NOT EDIT */\n\n")
	out.write("#pragma once\n\n")
	out.write('#include "types/float.h"\n')
	out.write('#include "__compiler_flags.h"\n')
	out.write('#include "commands.h"\n')
	out.write('#include "meta.h"\n\n')
	out.write("static constexpr const int TRAIN_LENGTH = 200;	// 20cm, 200mm\n\n\n")

# --- Speeds array and mapping --- #
def generate_speed_mapping(out) -> None:
	print(f"\t speed mapping ...")
	out.write("// =========================== //\n")
	out.write("// === Speed Level Mapping === //\n")
	out.write("// =========================== //\n\n")

	out.write("// speed level mapping for velocities\n")
	out.write(f"static constexpr const int NUM_SPEEDS = {len(speeds)};\n")
	out.write("static constexpr const int SPEEDS[NUM_SPEEDS] = { ")
	out.write(", ".join(str(speed) for speed in speeds))
	out.write(" };\n\n")

	out.write("// speed level mapping pairs for acceleration\n")
	out.write(f"static constexpr const int NUM_SPEED_PAIRS = {len(speed_pairs)};\n")
	out.write("static constexpr const int SPEED_PAIRS[NUM_SPEED_PAIRS][2] = {\n")
	for i,(v1,v2) in enumerate(speed_pairs):
		out.write(f"\t{{{v1}, {v2}}}")
		out.write(",\n" if i < len(speed_pairs)-1 else "\n")
	out.write("};\n\n")

	out.write("// inverse mapping for velocities\n")
	out.write("constexpr inline int SPEED_ID(uint32_t speed) {\n")
	out.write("\tswitch (speed) {\n")
	for k,speed in enumerate(speeds):
		out.write(f"\t\tcase {speed}: return {k};\n")
	out.write("\t\tdefault: return NUM_SPEEDS;  // invalid\n")
	out.write("\t}\n")
	out.write("}\n\n\n")

# --- Velocity Data --- #
def generate_velocity_data(out, velocities: VelocitiesStruct) -> None:
	print(f"\t velocity data ...")

	out.write("// ===================== //\n")
	out.write("// === Velocity Data === //\n")
	out.write("// ===================== //\n\n")

	for i,track in enumerate(tracks):
		out.write("#if" if i == 0 else "#elif")
		out.write(f" __TRACK == TRACK_{track.upper()}\n")

		out.write(f"static const {FLOAT_TYPE_NAME} {VELOCITIES_ARRAY_NAME}[NUM_TRAINS][NUM_SPEEDS] = {{\n")
		for j in range(len(trains)):
			out.write("\t{ ")
			for k in range(len(speeds)):
				raw = float_to_fixed_fraction_raw(velocities[i][j][k])
				out.write(f"{FLOAT_TYPE_NAME}::fromRaw({raw})")
				out.write(", " if k < len(speeds)-1 else " }")
			out.write(",\n" if j < len(trains)-1 else "\n")
		out.write("};\n\n")

	out.write('#else\n')
	out.write('#error "No track recognition provided"\n')
	out.write('#endif\n\n\n')

# --- Acceleration Data --- #
def generate_acceleration_data(out, acceleration: AccelerationsStruct) -> None:
	print(f"\t acceleration data ...")

	out.write("// ========================= //\n")
	out.write("// === Acceleration Data === //\n")
	out.write("// ========================= //\n\n")

	for i,track in enumerate(tracks):
		out.write("#if" if i == 0 else "#elif")
		out.write(f" __TRACK == TRACK_{track.upper()}\n")

		out.write(f"static const {FLOAT_TYPE_NAME} {ACCELERATIONS_ARRAY_NAME}[NUM_TRAINS][NUM_SPEED_PAIRS] = {{\n")
		for j in range(len(trains)):
			out.write("\t{ ")
			for k in range(len(speed_pairs)):
				raw = float_to_fixed_fraction_raw(acceleration[i][j][k])
				out.write(f"{FLOAT_TYPE_NAME}::fromRaw({raw})")
				out.write(", " if k < len(speed_pairs)-1 else " }")
			out.write(",\n" if j < len(trains)-1 else "\n")
		out.write("};\n\n")

	out.write('#else\n')
	out.write('#error "No track recognition provided"\n')
	out.write('#endif\n\n\n')

# --- Stop Distance Data --- #
def generate_stop_distance_data(out, stopdists: StopdistsStruct) -> None:
	print(f"\t stopping distance data ...")

	out.write("// ============================== //\n")
	out.write("// === Stopping Distance Data === //\n")
	out.write("// ============================== //\n\n")

	out.write(f"static const int {STOPDIST_ARRAY_NAME}[NUM_SPEEDS] = {{ ")
	out.write(", ".join(str(sd) for sd in stopdists))
	out.write(" };\n\n\n")


# --- Data Accessors --- #
def generate_data_accessors(out) -> None:
	print(f"\t data accessors ...")

	out.write("// ====================== //\n")
	out.write("// === Data Accessors === //\n")
	out.write("// ====================== //\n\n")

	out.write("Float static_velocity(uint32_t train, mrk_step_t step);\n")
	out.write("Float static_acceleration(uint32_t train, mrk_step_t step1, mrk_step_t step2);\n")
	out.write("int static_stopdist(uint32_t train, mrk_step_t step);\n\n")


def generate_header(velocities: VelocitiesStruct, accelerations: AccelerationsStruct, stopdists: StopdistsStruct) -> None:
	with open(OUTPUT_FILE, "w", newline="\n") as out:
		generate_prologue(out)
		generate_speed_mapping(out)
		
		generate_velocity_data(out, velocities)
		generate_acceleration_data(out, accelerations)
		generate_stop_distance_data(out, stopdists)

		generate_data_accessors(out)


# ========================= #
# ===== Script Driver ===== #
# ========================= #

def main():
	# compute velocity averages
	print(f"{C_YELLOW}Computing{C_RESET} velocity averages ...")
	velocities = compute_velocities_from_csv_fleet()
	print(f"{C_GREEN}Computed{C_RESET} velocity averages\n")

	# compute acceleration averages
	print(f"{C_YELLOW}Computing{C_RESET} acceleration averages ...")
	accelerations = compute_accelerations_from_csv_fleet(velocities)
	print(f"{C_GREEN}Computed{C_RESET} acceleration averages\n")

	# compute stopping distance averages
	print(f"{C_YELLOW}Computing{C_RESET} stopping distance averages ...")
	stopdists = compute_stopdists_from_csv_fleet()
	print(f"{C_GREEN}Computed{C_RESET} stopping distance averages\n")

	# generate header with all compiled data and accessor inline functions
	print(f"{C_YELLOW}Generating{C_RESET} C++ header <{OUTPUT_FILE}>")
	generate_header(velocities, accelerations, stopdists)
	print(f"{C_GREEN}Generated{C_RESET} C++ header <{OUTPUT_FILE}>\n")

if __name__ == "__main__":
	main()

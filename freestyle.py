import os

import numpy as np
import pandas as pd

# ============================================================
# Display / viewing geometry
# ============================================================

WIDTH_PX = 2560
HEIGHT_PX = 1440

DIAG_INCHES = 27
DIAG_PX = np.sqrt(WIDTH_PX**2 + HEIGHT_PX**2)
DIAG_MM = DIAG_INCHES * 25.4

DISTANCE_MM = 600.0

SCREEN_WIDTH_MM = DIAG_MM * (WIDTH_PX / DIAG_PX)
SCREEN_HEIGHT_MM = DIAG_MM * (HEIGHT_PX / DIAG_PX)


# ============================================================
# Loading
# ============================================================


def load_frame_log(frame_log_path):
    df = pd.read_csv(frame_log_path)
    df.columns = [c.strip() for c in df.columns]

    required_columns = [
        "timestamp",
        "phase",
        "target_x",
        "target_y",
        "raw_gaze_x",
        "raw_gaze_y",
        "current_gaze_pf_x",
        "current_gaze_pf_y",
        "current_radius",
        "error",
        "delta_error",
    ]

    for col in required_columns:
        if col not in df.columns:
            raise ValueError(f"Missing required column: {col}")

    # Normalize types
    df["timestamp"] = pd.to_numeric(df["timestamp"], errors="coerce")

    df["phase"] = df["phase"].astype(str).str.strip()

    numeric_columns = [
        "target_x",
        "target_y",
        "raw_gaze_x",
        "raw_gaze_y",
        "current_gaze_pf_x",
        "current_gaze_pf_y",
        "current_radius",
        "error",
        "delta_error",
    ]

    for col in numeric_columns:
        df[col] = pd.to_numeric(df[col], errors="coerce")

    df = df.dropna(
        subset=[
            "timestamp",
            "target_x",
            "target_y",
            "current_gaze_pf_x",
            "current_gaze_pf_y",
        ]
    )

    return df.sort_values("timestamp").reset_index(drop=True)


def distance_in_dva(x1, y1, x2, y2):

    dx_mm = (x1 - x2) * SCREEN_WIDTH_MM

    dy_mm = (y1 - y2) * SCREEN_HEIGHT_MM

    angle_x = np.arctan2(dx_mm, DISTANCE_MM)

    angle_y = np.arctan2(dy_mm, DISTANCE_MM)

    return np.degrees(np.sqrt(angle_x**2 + angle_y**2))


def distance_delta_in_dva(dx, dy):

    dx_mm = dx * SCREEN_WIDTH_MM
    dy_mm = dy * SCREEN_HEIGHT_MM

    angle_x = np.arctan2(dx_mm, DISTANCE_MM)

    angle_y = np.arctan2(dy_mm, DISTANCE_MM)

    return np.degrees(np.sqrt(angle_x**2 + angle_y**2))


def add_distances(df):
    df = df.copy()

    # Raw gaze -> target
    df["raw_target_distance_dva"] = distance_in_dva(
        df["raw_gaze_x"],
        df["raw_gaze_y"],
        df["target_x"],
        df["target_y"],
    )

    # PF gaze -> target
    df["pf_target_distance_dva"] = distance_in_dva(
        df["current_gaze_pf_x"],
        df["current_gaze_pf_y"],
        df["target_x"],
        df["target_y"],
    )

    # Raw gaze -> PF gaze
    df["raw_pf_distance_dva"] = distance_in_dva(
        df["raw_gaze_x"],
        df["raw_gaze_y"],
        df["current_gaze_pf_x"],
        df["current_gaze_pf_y"],
    )

    return df

def add_velocity_and_saccades(
    df,
    velocity_threshold=80.0,
):
    df = df.copy()

    dx = df["current_gaze_pf_x"].diff()

    dy = df["current_gaze_pf_y"].diff()

    dt = df["timestamp"].diff()

    df["velocity_dva"] = distance_delta_in_dva(dx, dy) / dt

    # Remove invalid velocities
    df.loc[dt <= 0, "velocity_dva"] = np.nan

    # High velocity
    df["velocity_spike"] = df["velocity_dva"] > velocity_threshold

    # Require two consecutive high-velocity samples
    df["saccade_candidate"] = df["velocity_spike"] & df["velocity_spike"].shift(
        -1
    ).fillna(False)

    return df


def get_stable_periods(df: pd.DataFrame) -> pd.DataFrame:
    df = df.copy().sort_values("timestamp").reset_index(drop=True)

    # Detect target movement whenever either coordinate changes.
    target_moved = (
        df["target_x"].ne(df["target_x"].shift()) |
        df["target_y"].ne(df["target_y"].shift())
    )

    target_moved.iloc[0] = False
    move_indices = df.index[target_moved]

    stable_windows = []

    # Each pair of consecutive target movements defines one fixation interval.
    for i in range(len(move_indices) - 1):
        start_idx = move_indices[i]
        end_idx = move_indices[i + 1]

        t_start = df.loc[start_idx, "timestamp"]
        t_end = df.loc[end_idx, "timestamp"]

        duration = t_end - t_start

        if duration <= 0:
            continue

        # Keep the middle 50% of the fixation interval.
        stable_start = t_start + 0.25 * duration
        stable_end = t_start + 0.75 * duration

        window = df[
            (df["timestamp"] >= stable_start) &
            (df["timestamp"] < stable_end)
        ].copy()

        if not window.empty:
            stable_windows.append(window)

    if not stable_windows:
        return df.iloc[0:0].copy()

    return pd.concat(
        stable_windows,
        ignore_index=True
    )

def pf_summary(df):

    df = add_distances(df)
    df = add_velocity_and_saccades(df, velocity_threshold=80.0)

    # --------------------------------------------------------
    # Stable / fixation period
    # --------------------------------------------------------

    stable_df = get_stable_periods(df)
    raw_mean_fix = stable_df["raw_target_distance_dva"].mean()
    pf_mean_fix = stable_df["pf_target_distance_dva"].mean()
    raw_std_fix = stable_df["raw_target_distance_dva"].std()
    pf_std_fix = stable_df["pf_target_distance_dva"].std()

    if raw_std_fix > 0:
        fixation_std_reduction = (1.0 - pf_std_fix / raw_std_fix) * 100.0
    else:
        fixation_std_reduction = np.nan

    return pd.DataFrame(
        {
            "raw_fixation_mean_dva": [raw_mean_fix],
            "pf_fixation_mean_dva": [pf_mean_fix],
            "raw_fixation_std_dva": [raw_std_fix],
            "pf_fixation_std_dva": [pf_std_fix],
            "fixation_std_reduction_percent": [fixation_std_reduction],
        }
    )

def foveaflex_summary(df):
    fovea = df[df["phase"].str.lower().eq("foveaflex")].copy()

    if fovea.empty:
        return pd.DataFrame(
            {
                "avg_radius_dva": [np.nan],
                "avg_radius_after_saccade_dva": [np.nan],
                "avg_prediction_error_dva": [np.nan],
                "avg_prediction_error_after_saccade_dva": [np.nan],
            }
        )
    df = add_velocity_and_saccades(df, velocity_threshold=80.0)

    return pd.DataFrame(
        {
            "avg_radius_dva": [fovea["current_radius"].mean()],
            "avg_prediction_error_dva": [fovea["error"].mean()],
        }
    )

def frame_to_frame_movement(df):
    df = df.copy()

    dx = df["current_gaze_pf_x"].diff()
    dy = df["current_gaze_pf_y"].diff()

    dx_raw = df["raw_gaze_x"].diff()
    dy_raw = df["raw_gaze_y"].diff()

    df["pf_frame_to_frame_dva"] = distance_delta_in_dva(dx, dy)
    df["raw_frame_to_frame_dva"] = distance_delta_in_dva(dx_raw, dy_raw)

    print("Average PF frame-to-frame movement (dva):", df["pf_frame_to_frame_dva"].mean())
    print("Average raw frame-to-frame movement (dva):", df["raw_frame_to_frame_dva"].mean())

    reduc_pct = df["pf_frame_to_frame_dva"].mean() / df["raw_frame_to_frame_dva"].mean()  * 100.0

    print(f"Reduction  in frame-to-frame movement (dva): {reduc_pct:.2f}")
    return df


# ============================================================
# Main
# ============================================================


def main():

    args = os.sys.argv[1:]

    if len(args) == 0:
        print("Usage: python freestyle.py <subject_number>")
        return

    subject_number = int(args[0])

    current_directory = os.getcwd()

    subject_directory = os.path.join(
        current_directory, f"build/Debug/results/subject_{subject_number}"
    )

    if not os.path.exists(subject_directory):
        print(f"Results directory not found: " f"{subject_directory}")
        return

    frame_log_path = os.path.join(subject_directory, "frame_log.csv")

    if not os.path.exists(frame_log_path):
        print("frame_log.csv not found.")
        return

    frame_df = load_frame_log(frame_log_path)
    pf_results = pf_summary(frame_df)

    print("\n=== Particle Filter ===")

    print(pf_results.to_string(index=False, float_format=lambda x: f"{x:.4f}"))

    pf_results.to_csv(os.path.join(subject_directory, "pf_summary.csv"), index=False)

    frame_df = frame_to_frame_movement(frame_df)

    foveaflex_results = foveaflex_summary(frame_df)

    print("\n=== FoveaFlex ===")

    print(foveaflex_results.to_string(index=False, float_format=lambda x: f"{x:.4f}"))

    foveaflex_results.to_csv(
        os.path.join(subject_directory, "foveaflex_summary.csv"), index=False
    )


if __name__ == "__main__":
    main()

import os
import pandas as pd


def load_frame_log(frame_log_path):
    df = pd.read_csv(frame_log_path)
    df.columns = [c.strip() for c in df.columns]

    if "current_radius" not in df.columns:
        raise ValueError("No current_radius column found in frame_log.csv")

    df["phase"] = df["phase"].astype(str).str.strip()
    df["radius"] = pd.to_numeric(df["radius"], errors="coerce")
    df["dropoff"] = pd.to_numeric(df["dropoff"], errors="coerce")
    df["current_radius"] = pd.to_numeric(df["current_radius"], errors="coerce")
    df["error"] = pd.to_numeric(df["error"], errors="coerce")
    df["delta_error"] = pd.to_numeric(df["delta_error"], errors="coerce")

    return df

def radius_summary(frame_df: pd.DataFrame) -> pd.DataFrame:
    frames = frame_df[frame_df["phase"].str.lower().eq("foveaflex")].copy()

    for col in ["current_radius", "error", "delta_error"]:
        if col in frames.columns:
            frames[col] = pd.to_numeric(frames[col], errors="coerce")

    frames = frames.dropna(subset=["current_radius"])

    agg = {
        "avg_foveaflex_radius": ("current_radius", "mean"),
        "min_foveaflex_radius": ("current_radius", "min"),
        "max_foveaflex_radius": ("current_radius", "max"),
    }
    if "error" in frames.columns:
        agg["avg_error"] = ("error", "mean")
    if "delta_error" in frames.columns:
        agg["avg_delta_error"] = ("delta_error", "mean")
    #return min, max avg raius, error and delta error aggregate
    avg_radius = frames["current_radius"].mean()
    min_radius = frames["current_radius"].min()
    max_radius = frames["current_radius"].max()
    avg_error = frames["error"].mean() if "error" in frames.columns else None
    avg_delta_error = frames["delta_error"].mean() if "delta_error" in frames.columns else None

    after_move_df = get_n_after_target_moved(frames, 0.5)
    avg_radius_after_target_moved = after_move_df["current_radius"].mean()
    avg_error_after_target_moved = after_move_df["error"].mean() if "error" in after_move_df.columns else None
    avg_delta_error_after_target_moved = after_move_df["delta_error"].mean() if "delta_error" in after_move_df.columns else None

    radius_summary_df = pd.DataFrame({
        "avg_foveaflex_radius (dva)": [avg_radius],
        "avg_foveaflex_radius_after_target_moved": [avg_radius_after_target_moved],
        "avg_error": [avg_error],
        "avg_error_after_target_moved": [avg_error_after_target_moved],
        "avg_delta_error": [avg_delta_error],
        "avg_delta_error_after_target_moved": [avg_delta_error_after_target_moved],
        "min_foveaflex_radius": [min_radius],
        "max_foveaflex_radius": [max_radius],
    })
    return radius_summary_df

def distance_summary(frame_df: pd.DataFrame) -> pd.DataFrame:
    #return min, max avg distance between current_gaze_pf and target
    frame_df["distance"] = ((frame_df["current_gaze_pf_x"] - frame_df["target_x"]) ** 2 + (frame_df["current_gaze_pf_y"] - frame_df["target_y"]) ** 2) ** 0.5
    avg_distance = frame_df["distance"].mean()
    min_distance = frame_df["distance"].min()
    max_distance = frame_df["distance"].max()
    std_distance = frame_df["distance"].std()
    variance_distance = frame_df["distance"].var()

    frame_df["target_moved"] = (
        (frame_df["target_x"] != frame_df["target_x"].shift()) |
        (frame_df["target_y"] != frame_df["target_y"].shift())
    )

    after_move_df = get_n_after_target_moved(frame_df, 0.5)
    avg_distance_after_target_moved = after_move_df["distance"].mean()
    min_distance_after_target_moved = after_move_df["distance"].min()
    max_distance_after_target_moved = after_move_df["distance"].max()
    std_distance_after_target_moved = after_move_df["distance"].std()
    variance_distance_after_target_moved = after_move_df["distance"].var()

    return pd.DataFrame({
        "avg_distance (norm space)": [avg_distance],
        "avg_distance_after_target_moved ": [avg_distance_after_target_moved],
        "std_distance": [std_distance],
        "std_distance_after_target_moved": [std_distance_after_target_moved],
        "min_distance": [min_distance],
        "min_distance_after_target_moved": [min_distance_after_target_moved],
        "max_distance": [max_distance],
        "max_distance_after_target_moved": [max_distance_after_target_moved],
        "variance_distance": [variance_distance],
        "variance_distance_after_target_moved": [variance_distance_after_target_moved]


    })

def get_n_after_target_moved(df: pd.DataFrame, n: int) -> pd.DataFrame:
    #copy df
    df = df.copy()
    df["target_moved"] = (
        (df["target_x"] != df["target_x"].shift()) |
        (df["target_y"] != df["target_y"].shift())
    )
    move_indices = df.index[df["target_moved"]]
    windows = []
    for idx in move_indices:
        t0 = df.loc[idx, "timestamp"]
        window = df[
            (df["timestamp"] >= t0) &
            (df["timestamp"] < t0 + n)
        ]

        windows.append(window)

    after_move_df = pd.concat(windows)
    return after_move_df

def main():
    args = os.sys.argv[1:]
    if len(args) <= 0:
        print("Please provide the subject number as an argument.")
        return
    subject_number = int(args[0])
    current_directory = os.getcwd()
    results_dir = f"build/Debug/results/subject_{subject_number}"
    subject_directory = os.path.join(current_directory, results_dir)
    if not os.path.exists(subject_directory):
        print(f"Results directory not found for subject {subject_number}: {results_dir}")
        return
    frame_log_path = os.path.join(subject_directory, "frame_log.csv")

    has_frame_log = os.path.exists(frame_log_path)
        
    if has_frame_log:
        frame_df = load_frame_log(frame_log_path)
        radius_summary_df = radius_summary(frame_df)
        print(radius_summary_df)
        #Save summary to CSV
        radius_summary_path = os.path.join(subject_directory, "radius_summary.csv")
        radius_summary_df.to_csv(radius_summary_path, index=False)

        distance_summary_df = distance_summary(frame_df)
        print(distance_summary_df)
        #Save summary to CSV
        distance_summary_path = os.path.join(subject_directory, "distance_summary.csv")
        distance_summary_df.to_csv(distance_summary_path, index=False)

if __name__ == "__main__":
    main()
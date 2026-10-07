import os

import pandas as pd


def load_results(results_path):
    df = pd.read_csv(results_path)
    df.columns = df.columns.str.strip()
    df["chosen"] = df["chosen"].astype(str).str.strip().str.upper()
    return df


def load_frame_log(frame_log_path):
    df = pd.read_csv(frame_log_path)
    df.columns = [c.strip() for c in df.columns]

    if "current_radius" not in df.columns:
        raise ValueError("No current_radius column found in frame_log.csv")

    df["phase"] = df["phase"].astype(str).str.strip()
    df["radius"] = pd.to_numeric(df["radius"], errors="coerce")
    df["mode"] = df["mode"].astype(str).str.strip()
    df["current_radius"] = pd.to_numeric(df["current_radius"], errors="coerce")
    df["error"] = pd.to_numeric(df["error"], errors="coerce")
    df["delta_error"] = pd.to_numeric(df["delta_error"], errors="coerce")

    df["target_x"] = pd.to_numeric(df["target_x"], errors="coerce")
    df["target_y"] = pd.to_numeric(df["target_y"], errors="coerce")
    df["raw_gaze_x"] = pd.to_numeric(df["raw_gaze_x"], errors="coerce")
    df["raw_gaze_y"] = pd.to_numeric(df["raw_gaze_y"], errors="coerce")
    df["pf_gaze_x"] = pd.to_numeric(df["pf_gaze_x"], errors="coerce")
    df["pf_gaze_y"] = pd.to_numeric(df["pf_gaze_y"], errors="coerce")

    return df


def load_pilot_results(pilot_results_path):
    df = pd.read_csv(pilot_results_path)
    df.columns = [c.strip() for c in df.columns]
    df["chosen"] = df["chosen"].astype(str).str.strip().str.upper()
    return df


def load_frame_pilot_log(frame_pilot_log_path):
    df = pd.read_csv(frame_pilot_log_path)
    df.columns = [c.strip() for c in df.columns]

    df["phase"] = df["phase"].astype(str).str.strip()
    df["radius"] = pd.to_numeric(df["radius"], errors="coerce")

    df["target_x"] = pd.to_numeric(df["target_x"], errors="coerce")
    df["target_y"] = pd.to_numeric(df["target_y"], errors="coerce")
    df["raw_gaze_x"] = pd.to_numeric(df["raw_gaze_x"], errors="coerce")
    df["raw_gaze_y"] = pd.to_numeric(df["raw_gaze_y"], errors="coerce")
    df["pf_gaze_x"] = pd.to_numeric(df["pf_gaze_x"], errors="coerce")
    df["pf_gaze_y"] = pd.to_numeric(df["pf_gaze_y"], errors="coerce")

    return df


def load_tracking_error_log(tracking_error_log_path):
    df = pd.read_csv(tracking_error_log_path)
    df.columns = [c.strip() for c in df.columns]
    df["error"] = (
        (df["pf_gaze_x"] - df["target_x"]) ** 2
        + (df["pf_gaze_y"] - df["target_y"]) ** 2
    ) ** 0.5
    df["error_raw"] = (
        (df["raw_gaze_x"] - df["target_x"]) ** 2
        + (df["raw_gaze_y"] - df["target_y"]) ** 2
    ) ** 0.5

    return df


def tracking_error_summary(tracking_error_df):
    error_summary = (
        tracking_error_df.groupby(["target_x", "target_y"])
        .agg(
            avg_error=("error", "mean"),
            avg_error_raw=("error_raw", "mean"),
            std_error=("error", "std"),
            std_error_raw=("error_raw", "std"),
        )
        .reset_index()
    )
    # add a row for overall average and std
    overall_avg_error = tracking_error_df["error"].mean()
    overall_std_error = tracking_error_df["error"].std()
    overall_avg_error_raw = tracking_error_df["error_raw"].mean()
    overall_std_error_raw = tracking_error_df["error_raw"].std()
    overall_row = pd.DataFrame(
        {
            "target_x": ["Overall"],
            "target_y": ["Overall"],
            "avg_error": [overall_avg_error],
            "std_error": [overall_std_error],
            "avg_error_raw": [overall_avg_error_raw],
            "std_error_raw": [overall_std_error_raw],
        }
    )
    error_summary = pd.concat([error_summary, overall_row], ignore_index=True)

    return error_summary


def build_results_summary(
    results_df: pd.DataFrame, group_cols: list[str]
) -> pd.DataFrame:

    choice = (
        results_df.groupby(group_cols + ["chosen"])
        .size()
        .unstack(fill_value=0)
        .reindex(columns=["NOT_FOVEATED", "FOVEATED"], fill_value=0)
    )

    choice.columns.name = None

    choice["total"] = choice["NOT_FOVEATED"] + choice["FOVEATED"]
    choice["detectability"] = choice["FOVEATED"] / choice["total"]

    return choice.reset_index()


def build_foveaflex_summary(
    frame_df: pd.DataFrame, group_cols: list[str]
) -> pd.DataFrame:

    frames = frame_df[
        frame_df["mode"].astype(str).str.strip().str.upper().eq("FOVEAFLEX") & frame_df["phase"].astype(str).str.strip().str.upper().eq("FOVEAFLEX")
    ].copy()

    for col in ["current_radius", "error", "delta_error"]:
        if col in frames.columns:
            frames[col] = pd.to_numeric(frames[col], errors="coerce")

    frames = frames.dropna(subset=["current_radius"])

    agg = {
        "avg_radius": ("current_radius", "mean"),
        "min_radius": ("current_radius", "min"),
        "max_radius": ("current_radius", "max"),
        "std_radius": ("current_radius", "std"),
    }

    if "error" in frames.columns:
        agg["avg_error"] = ("error", "mean")

    if "delta_error" in frames.columns:
        agg["avg_delta_error"] = ("delta_error", "mean")

    return frames.groupby(group_cols, dropna=False).agg(**agg).reset_index()


def build_pilot_summary(results_df: pd.DataFrame, group_cols):
    choice = (
        results_df.groupby(group_cols + ["chosen"])
        .size()
        .unstack(fill_value=0)
        .reindex(columns=["FIXED", "NOT_FOVEATED"], fill_value=0)
    )
    choice.columns.name = "n"

    choice["total"] = choice["FIXED"] + choice["NOT_FOVEATED"]

    choice["detectability"] = choice["FIXED"] / choice["total"]

    return choice.reset_index()


def build_distance_summary(frame_df: pd.DataFrame) -> pd.DataFrame:
    # Frame summary from foveaflex or fixed
    frames = frame_df[frame_df["phase"].str.lower().isin(["foveaflex", "fixed"])].copy()
    frames["distance_to_target_raw"] = (
        (frames["raw_gaze_x"] - frames["target_x"]) ** 2
        + (frames["raw_gaze_y"] - frames["target_y"]) ** 2
    ) ** 0.5
    frames["distance_to_target_pf"] = (
        (frames["pf_gaze_x"] - frames["target_x"]) ** 2
        + (frames["pf_gaze_y"] - frames["target_y"]) ** 2
    ) ** 0.5

    # mean and std distance to target
    avg_distance_summary = frames["distance_to_target_raw"].mean()
    std_distance_summary = frames["distance_to_target_raw"].std()

    avg_distance_summary_pf = frames["distance_to_target_pf"].mean()
    std_distance_summary_pf = frames["distance_to_target_pf"].std()

    print(
        f"Average distance to target (raw): {avg_distance_summary:.4f}, PF: {avg_distance_summary_pf:.4f}"
    )
    print(
        f"Standard deviation of distance to target (raw): {std_distance_summary:.4f}, PF: {std_distance_summary_pf:.4f}"
    )


def main():
    args = os.sys.argv[1:]
    if len(args) <= 0:
        print("Please provide the subject number as an argument.")
        return
    has_end_error = False
    subject_number = int(args[0])
    current_directory = os.getcwd()
    results_dir = f"build/Debug/results/subject_{subject_number}"
    subject_directory = os.path.join(current_directory, results_dir)
    if not os.path.exists(subject_directory):
        print(
            f"Results directory not found for subject {subject_number}: {results_dir}"
        )
        return
    results_file_path = os.path.join(subject_directory, "results.csv")
    results_pilot_file_path = os.path.join(subject_directory, "results_pilot.csv")
    frame_log_path = os.path.join(subject_directory, "frame_log.csv")
    frame_pilot_log_path = os.path.join(subject_directory, "frame_pilot_log.csv")
    tracking_error_log_init_path = os.path.join(
        subject_directory, "tracking_error_log_init.csv"
    )
    tracking_error_log_end_path = os.path.join(
        subject_directory, "tracking_error_log_end.csv"
    )

    has_init_error = os.path.exists(tracking_error_log_init_path)
    has_end_error = os.path.exists(tracking_error_log_end_path)
    has_frame_log = os.path.exists(frame_log_path)
    has_results = os.path.exists(results_file_path)
    has_pilot_results = os.path.exists(results_pilot_file_path)
    has_pilot_frame_log = os.path.exists(frame_pilot_log_path)

    # make summary directory if it doesn't exist
    summary_dir = os.path.join(subject_directory, "summary")
    os.makedirs(summary_dir, exist_ok=True)

    if has_results and has_frame_log:
        results_df = load_results(results_file_path)
        frame_df = load_frame_log(frame_log_path)
        results_summary = build_results_summary(results_df, ["mode", "radius"])
        results_summary_saccade = build_results_summary(
            results_df, ["mode", "radius", "saccade_type"]
        )
        foveaflex_summary = build_foveaflex_summary(frame_df, ["radius"])
        foveaflex_summary_saccade = build_foveaflex_summary(
            frame_df, ["radius", "saccade_type"]
        )

        print("\nResults Summary by Mode, Radius, and Saccade Type:")
        print(results_summary.sort_values(["mode", "radius"]))

        print("\nResults Summary by Mode, Radius, and Saccade Type:")
        print(results_summary_saccade.sort_values(["mode", "radius", "saccade_type"]))

        print("\nFoveaflex Summary by Radius and Saccade Type:")
        print(foveaflex_summary.sort_values(["radius"]))

        build_distance_summary(frame_df)
        print("\nFoveaflex Summary by Radius and Saccade Type:")
        print(foveaflex_summary_saccade.sort_values(["radius", "saccade_type"]))

        # Save summary to CSV
        results_summary_path = os.path.join(summary_dir, "summary_results.csv")
        results_summary.to_csv(results_summary_path, index=False)
        results_summary_saccade_path = os.path.join(
            summary_dir, "summary_results_saccade.csv"
        )
        results_summary_saccade.to_csv(results_summary_saccade_path, index=False)
        foveaflex_summary_path = os.path.join(summary_dir, "summary_foveaflex.csv")
        foveaflex_summary.to_csv(foveaflex_summary_path, index=False)
        foveaflex_summary_saccade_path = os.path.join(
            summary_dir, "summary_foveaflex_saccade.csv"
        )
        foveaflex_summary_saccade.to_csv(foveaflex_summary_saccade_path, index=False)
    if has_pilot_results:
        results_pilot_df = load_pilot_results(results_pilot_file_path)
        summary_by_radius = build_pilot_summary(results_pilot_df, ["radius"])
        print("\nPhase 1 Summary by Radius:")
        print(summary_by_radius.sort_values(["radius"]))
        # Save summary to CSV
        summary_by_radius_path = os.path.join(summary_dir, "summary_pilot.csv")
        summary_by_radius.to_csv(summary_by_radius_path, index=False)

        print("\nPhase 1 Summary by Radius and Saccade Type:")
        saccade_order = ["Fixation", "Small", "Medium", "Large"]
        summary_by_saccade_type = build_pilot_summary(
            results_pilot_df, ["radius", "saccade_type"]
        )

        summary_by_saccade_type["saccade_type"] = pd.Categorical(
            summary_by_saccade_type["saccade_type"],
            categories=saccade_order,
            ordered=True,
        )
        print(summary_by_saccade_type.sort_values(["radius", "saccade_type"]))
        # Save summary to CSV
        summary_by_saccade_type_path = os.path.join(
            summary_dir, "summary_pilot_saccade_type.csv"
        )
        summary_by_saccade_type.to_csv(summary_by_saccade_type_path, index=False)

    if has_init_error:
        tracking_error_init_df = load_tracking_error_log(tracking_error_log_init_path)
        init_error_summary = tracking_error_summary(tracking_error_init_df)
        print("\nEye Tracking Error Summary (Init):")
        print(init_error_summary)
        # save error summary to CSV
        error_summary_path = os.path.join(summary_dir, "error_init_summary.csv")
        init_error_summary.to_csv(error_summary_path, index=False)
    if has_end_error:
        tracking_error_end_df = load_tracking_error_log(tracking_error_log_end_path)
        end_error_summary = tracking_error_summary(tracking_error_end_df)
        print("\nEye Tracking Error Summary (End):")
        print(end_error_summary)
        error_summary_path = os.path.join(summary_dir, "error_end_summary.csv")
        end_error_summary.to_csv(error_summary_path, index=False)


if __name__ == "__main__":
    main()

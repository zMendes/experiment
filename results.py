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
    df["dropoff"] = pd.to_numeric(df["dropoff"], errors="coerce")
    df["current_radius"] = pd.to_numeric(df["current_radius"], errors="coerce")
    df["error"] = pd.to_numeric(df["error"], errors="coerce")
    df["delta_error"] = pd.to_numeric(df["delta_error"], errors="coerce")

    return df

def load_tracking_error_log(tracking_error_log_path):
    df = pd.read_csv(tracking_error_log_path)
    df.columns = [c.strip() for c in df.columns]
    df["error"] = ((df["gaze_x"] - df["target_x"]) ** 2 + (df["gaze_y"] - df["target_y"]) ** 2) ** 0.5

    return df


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
        print(f"Results directory not found for subject {subject_number}: {results_dir}")
        return
    results_file_path = os.path.join(subject_directory, "results.csv")
    frame_log_path = os.path.join(subject_directory, "frame_log.csv")
    tracking_error_log_init_path = os.path.join(subject_directory, "tracking_error_log_init.csv")
    tracking_error_log_end_path = os.path.join(subject_directory, "tracking_error_log_end.csv")

    has_init_error = os.path.exists(tracking_error_log_init_path)
    has_end_error = os.path.exists(tracking_error_log_end_path)
    has_frame_log = os.path.exists(frame_log_path)
    has_results = os.path.exists(results_file_path)
    if not os.path.exists(results_file_path):
        print(f"results.csv not found at: {results_file_path}")

    if not os.path.exists(frame_log_path):
        print(f"frame_log.csv not found at: {frame_log_path}")

    if not os.path.exists(tracking_error_log_init_path):
        print(f"tracking_error_log_init.csv not found at: {tracking_error_log_init_path}")

    if not os.path.exists(tracking_error_log_end_path):
        print(f"tracking_error_log_end.csv not found at: {tracking_error_log_end_path}")

    if not has_results and not has_frame_log and not has_init_error:
        print("Missing required files. Exiting.")
        return
        
    if has_results and has_frame_log:
        results_df = load_results(results_file_path)
        frame_df = load_frame_log(frame_log_path)
        choice_summary = pd.crosstab(
            index=[results_df["radius"], results_df["dropoff"]],
            columns=results_df["chosen"]
        )
        choice_summary.index.names = ["radius", "dropoff"]

        if "FIXED" not in choice_summary.columns:
            choice_summary["FIXED"] = 0
        if "FOVEAFLEX" not in choice_summary.columns:
            choice_summary["FOVEAFLEX"] = 0

        choice_summary["total_trials"] = choice_summary["FIXED"] + choice_summary["FOVEAFLEX"]
        choice_summary["foveaflex_ratio"] = choice_summary["FOVEAFLEX"] / choice_summary["total_trials"]

        foveaflex_frames = frame_df[frame_df["phase"].str.lower() == "foveaflex"].copy()

        # Optional cleanup for invalid rows
        for col in ["current_radius", "error", "delta_error"]:
            if col in foveaflex_frames.columns:
                foveaflex_frames[col] = pd.to_numeric(foveaflex_frames[col], errors="coerce")

        foveaflex_frames = foveaflex_frames.dropna(subset=["current_radius"])

        frame_summary = (
            foveaflex_frames.groupby(["radius", "dropoff"])
            .agg(
                avg_foveaflex_radius=("current_radius", "mean"),
                min_foveaflex_radius=("current_radius", "min"),
                max_foveaflex_radius=("current_radius", "max"),
                avg_error=("error", "mean") if "error" in foveaflex_frames.columns else ("current_radius", "mean"),
                avg_delta_error=("delta_error", "mean") if "delta_error" in foveaflex_frames.columns else ("current_radius", "mean"),
            )
            .reset_index()
        )

        # Merge participant choices with frame statistics
        summary = choice_summary.reset_index().merge(
            frame_summary,
            on=["radius", "dropoff"],
            how="left"
        )

        # Print nicely
        cols_to_show = [
            "radius", "dropoff",
            "FIXED", "FOVEAFLEX", 
            "foveaflex_ratio",
            "avg_foveaflex_radius",
            "min_foveaflex_radius",
            "max_foveaflex_radius"
        ]

        cols_to_show = [c for c in cols_to_show if c in summary.columns]
        print(summary[cols_to_show].sort_values(["radius", "dropoff"]))

        out_path = os.path.join(subject_directory, "summary.csv")
        summary.to_csv(out_path, index=False)
        print(f"\nSaved summary to: {out_path}")
    if has_init_error:
        tracking_error_init_df = load_tracking_error_log(tracking_error_log_init_path)
    if has_end_error:
        tracking_error_end_df = load_tracking_error_log(tracking_error_log_end_path)
    if not has_init_error and not has_end_error:
        return
    #Eye tracking error analysis
    error_summary = tracking_error_init_df.groupby(["target_x", "target_y"]).agg(
        avg_error=("error", "mean"),
        std_error=("error", "std")
    ).reset_index()
    #add a row for overall average and std
    overall_avg_error = tracking_error_init_df["error"].mean()
    overall_std_error = tracking_error_init_df["error"].std()
    overall_row = pd.DataFrame({
        "target_x": ["Overall"],
        "target_y": ["Overall"],
        "avg_error": [overall_avg_error],
        "std_error": [overall_std_error]
    })
    error_summary = pd.concat([error_summary, overall_row], ignore_index=True)

    print("\nEye Tracking Error Summary (Init):")
    print(error_summary)

    if has_end_error:
        print("\nEye Tracking Error Summary (End):")
        end_error_summary = tracking_error_end_df.groupby(["target_x", "target_y"]).agg(
            avg_error=("error", "mean"),
            std_error=("error", "std")
        ).reset_index()
        #add a row for overall average and std
        overall_avg_error_end = tracking_error_end_df["error"].mean()
        overall_std_error_end = tracking_error_end_df["error"].std()
        overall_row_end = pd.DataFrame({
            "target_x": ["Overall"],
            "target_y": ["Overall"],
            "avg_error": [overall_avg_error_end],
            "std_error": [overall_std_error_end]
        })
        end_error_summary = pd.concat([end_error_summary, overall_row_end], ignore_index=True)
        print(end_error_summary)

    #save error summary to CSV
    error_summary_path = os.path.join(subject_directory, "error_init_summary.csv")
    error_summary.to_csv(error_summary_path, index=False)

    if has_end_error:
        end_error_summary_path = os.path.join(subject_directory, "error_end_summary.csv")
        end_error_summary.to_csv(end_error_summary_path, index=False)


if __name__ == "__main__":
    main()
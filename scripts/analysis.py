#!/usr/bin/env python3

import sys
import os
import subprocess
import statistics
import argparse
import matplotlib.pyplot as plt
from pathlib import Path

EPSILON = 1e-7
DEFAULT_FUNCTIONS = [1, 2, 3]
THREADS_LIST = list(range(1, 17)) + [100, 1000]


def run_integration(executable: Path, func_id: int, config_file: str, threads: int):
    result = subprocess.run(
        [str(executable), str(func_id), str(config_file), str(threads)],
        capture_output=True,
        text=True,
        check=True
    )

    lines = [ln.strip() for ln in result.stdout.strip().split("\n") if ln.strip()]
    if len(lines) < 4:
        raise RuntimeError(f"Not enough output lines. Got:\n{result.stdout}")

    res_val = float(lines[0])
    abs_err = float(lines[1])
    rel_err = float(lines[2])
    time_ms = int(lines[3])

    return res_val, abs_err, rel_err, time_ms


def save_csv(path: Path, rows, header):
    with path.open("w", encoding="utf-8") as f:
        f.write(",".join(header) + "\n")
        for r in rows:
            f.write(",".join(str(x) for x in r) + "\n")


def plot_with_matplotlib(csv_path: Path, out_png_time: Path, out_png_eff: Path, func_id: int):
    threads = []
    min_times = []
    effs = []

    with csv_path.open("r", encoding="utf-8") as f:
        next(f)
        for line in f:
            t, min_time, avg_time, stdev, speedup, eff = line.strip().split(",")
            threads.append(int(t))
            min_times.append(float(min_time))
            effs.append(float(eff))

    x = list(range(len(threads)))

    # Plot time
    plt.figure()
    plt.plot(x, min_times, marker="o")
    plt.xticks(x, threads)
    plt.xlabel("Threads")
    plt.ylabel("Min time (ms)")
    plt.title(f"Function {func_id}: time vs threads")
    plt.grid(True)
    plt.savefig(out_png_time, dpi=160, bbox_inches="tight")
    plt.close()

    # Plot efficiency
    plt.figure()
    plt.plot(x, effs, marker="o")
    plt.xticks(x, threads)
    plt.xlabel("Threads")
    plt.ylabel("Efficiency E(n)")
    plt.title(f"Function {func_id}: efficiency vs threads")
    plt.grid(True)
    plt.savefig(out_png_eff, dpi=160, bbox_inches="tight")
    plt.close()


def main():
    parser = argparse.ArgumentParser(
        description="Run integrate_parallel for multiple thread counts, compute speedup/efficiency and build plots."
    )
    parser.add_argument("repeats", type=int, help="How many times to repeat each (func,threads) run")
    parser.add_argument("--exec", default="./bin/integrate_parallel",
                        help="Path to integrate_parallel executable")
    parser.add_argument("--func", type=int, choices=[1, 2, 3],
                        help="Run analysis for only one function (1/2/3). If omitted, runs all 3.")
    parser.add_argument("--outdir", default="./analysis_out", help="Output folder for csv/png")

    args = parser.parse_args()

    executable_path = Path(args.exec)
    if os.name == "nt" and not executable_path.suffix:
        executable_path = executable_path.with_suffix(".exe")

    if not executable_path.exists():
        print(f"Executable '{executable_path}' does not exist.")
        sys.exit(1)

    outdir = Path(args.outdir)
    outdir.mkdir(parents=True, exist_ok=True)

    functions = [args.func] if args.func else DEFAULT_FUNCTIONS

    for func_id in functions:
        config_file = f"./config/func{func_id}.cfg"
        if not os.path.exists(config_file):
            print(f"Config file '{config_file}' not found.")
            sys.exit(1)

        rows = []
        L1 = None

        for threads in THREADS_LIST:
            results = [run_integration(executable_path, func_id, config_file, threads)
                       for _ in range(args.repeats)]

            base_res = results[0][0]
            for idx, r in enumerate(results[1:], start=1):
                if abs(r[0] - base_res) > EPSILON:
                    print(f"\nResults mismatch for function {func_id} at threads={threads}! Possible data race.")
                    print(f"Run 0: {base_res}")
                    print(f"Run {idx}: {r[0]}")
                    sys.exit(1)

            times = [r[3] for r in results]
            min_time = min(times)
            avg_time = statistics.mean(times)
            stdev_time = statistics.stdev(times) if len(times) > 1 else 0.0

            if threads == 1:
                L1 = min_time

            speedup = (L1 / min_time) if (L1 is not None and min_time > 0) else 0.0
            efficiency = (speedup / threads) if threads > 0 else 0.0

            rows.append([threads, min_time, avg_time, stdev_time, speedup, efficiency])

        csv_path = outdir / f"func{func_id}_summary.csv"
        save_csv(csv_path, rows, header=["threads", "min_ms", "avg_ms", "stdev_ms", "speedup", "efficiency"])
        print(f"Saved: {csv_path}")

        time_png = outdir / f"func{func_id}_time.png"
        eff_png = outdir / f"func{func_id}_efficiency.png"
        plot_with_matplotlib(csv_path, time_png, eff_png, func_id)
        print(f"Plots: {time_png} and {eff_png}")

    print("\nDone.")


if __name__ == "__main__":
    main()

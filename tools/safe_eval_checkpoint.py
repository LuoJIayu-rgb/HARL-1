#!/usr/bin/env python3
"""Run read-only side evaluation on latest st1v1 checkpoint using CPU only.

This script discovers the newest checkpoint folder under the specified run root,
invokes examples/eval_st1v1.py with --use_cpu and --eval_episodes, then prints
core battle metrics in a terminal table.
"""

from __future__ import annotations

import argparse
import datetime as dt
import json
import os
import subprocess
import sys
from pathlib import Path
from typing import Dict, List, Tuple


DEFAULT_RUN_ROOT = (
    "/home/daji/Luojiayu/HARL-1/results/st1v1/uav_st1v1/happo/happo_st1v1_8M_final"
)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Safe CPU side-evaluation for latest st1v1 checkpoint."
    )
    parser.add_argument(
        "--run-root",
        default=DEFAULT_RUN_ROOT,
        help="Root directory containing timestamped seed run folders.",
    )
    parser.add_argument(
        "--eval-episodes",
        type=int,
        default=20,
        help="Number of evaluation episodes.",
    )
    parser.add_argument(
        "--n-eval-rollout-threads",
        type=int,
        default=1,
        help="Parallel eval env count for side-eval.",
    )
    parser.add_argument(
        "--python",
        default=sys.executable,
        help="Python executable used to run eval_st1v1.py.",
    )
    parser.add_argument(
        "--save-dir",
        default="",
        help="Optional output directory for eval summary/csv.",
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Only print resolved checkpoint and command, do not execute.",
    )
    return parser.parse_args()


def find_latest_model_dir(run_root: Path) -> Path:
    if not run_root.exists():
        raise FileNotFoundError(f"Run root does not exist: {run_root}")

    actor_files = sorted(
        run_root.rglob("actor_agent0.pt"),
        key=lambda p: p.stat().st_mtime,
        reverse=True,
    )
    if not actor_files:
        raise FileNotFoundError(f"No actor_agent0.pt found under {run_root}")

    return actor_files[0].parent.resolve()


def render_table(title: str, rows: List[Tuple[str, str]]) -> str:
    if not rows:
        return f"{title}\n(no data)"

    key_w = max(len("Metric"), max(len(k) for k, _ in rows))
    val_w = max(len("Value"), max(len(v) for _, v in rows))

    sep = "+-" + "-" * key_w + "-+-" + "-" * val_w + "-+"
    out = [title, sep]
    out.append(f"| {'Metric'.ljust(key_w)} | {'Value'.ljust(val_w)} |")
    out.append(sep)
    for k, v in rows:
        out.append(f"| {k.ljust(key_w)} | {v.ljust(val_w)} |")
    out.append(sep)
    return "\n".join(out)


def pct(v: float) -> str:
    return f"{v:.4f} ({v * 100.0:.2f}%)"


def run_eval(
    repo_root: Path,
    python_exe: str,
    model_dir: Path,
    eval_episodes: int,
    n_eval_rollout_threads: int,
    save_dir: Path,
) -> Path:
    timestamp = dt.datetime.now().strftime("%Y%m%d_%H%M%S")
    save_prefix = f"safe_eval_cpu_{timestamp}"
    summary_path = save_dir / f"{save_prefix}_summary.json"

    cmd = [
        python_exe,
        str(repo_root / "examples" / "eval_st1v1.py"),
        "--model_dir",
        str(model_dir),
        "--eval_episodes",
        str(eval_episodes),
        "--n_eval_rollout_threads",
        str(n_eval_rollout_threads),
        "--use_cpu",
        "--save_dir",
        str(save_dir),
        "--save_prefix",
        save_prefix,
    ]

    env = os.environ.copy()
    # Enforce CPU-only side-eval to avoid touching training GPUs.
    env["CUDA_VISIBLE_DEVICES"] = ""

    print("Running side-evaluation command:")
    print(" ".join(cmd))

    proc = subprocess.run(
        cmd,
        cwd=str(repo_root),
        env=env,
        capture_output=True,
        text=True,
        check=False,
    )

    if proc.stdout.strip():
        print("\n=== eval stdout ===")
        print(proc.stdout.strip())
    if proc.stderr.strip():
        print("\n=== eval stderr ===")
        print(proc.stderr.strip())

    if proc.returncode != 0:
        raise RuntimeError(f"eval_st1v1.py failed with return code {proc.returncode}")

    if not summary_path.exists():
        raise FileNotFoundError(f"Expected summary not found: {summary_path}")

    return summary_path


def main() -> None:
    args = parse_args()
    if args.eval_episodes <= 0:
        raise ValueError("--eval-episodes must be > 0")
    if args.n_eval_rollout_threads <= 0:
        raise ValueError("--n-eval-rollout-threads must be > 0")

    repo_root = Path(__file__).resolve().parents[1]
    run_root = Path(args.run_root).expanduser().resolve()
    model_dir = find_latest_model_dir(run_root)
    run_dir = model_dir.parent

    save_dir = (
        Path(args.save_dir).expanduser().resolve()
        if args.save_dir
        else (run_dir / "safe_eval")
    )
    save_dir.mkdir(parents=True, exist_ok=True)

    base_rows = [
        ("run_root", str(run_root)),
        ("latest_model_dir", str(model_dir)),
        ("eval_episodes", str(args.eval_episodes)),
        ("n_eval_rollout_threads", str(args.n_eval_rollout_threads)),
        ("python", str(args.python)),
        ("save_dir", str(save_dir)),
        ("cpu_only", "true (CUDA_VISIBLE_DEVICES is empty + --use_cpu)"),
    ]
    print(render_table("Side-Eval Plan", base_rows))

    if args.dry_run:
        print("\nDry-run mode enabled: no evaluation executed.")
        return

    summary_path = run_eval(
        repo_root=repo_root,
        python_exe=args.python,
        model_dir=model_dir,
        eval_episodes=args.eval_episodes,
        n_eval_rollout_threads=args.n_eval_rollout_threads,
        save_dir=save_dir,
    )

    with open(summary_path, "r", encoding="utf-8") as f:
        summary: Dict[str, object] = json.load(f)

    red = float(summary.get("red_win_rate", 0.0))
    blue = float(summary.get("blue_win_rate", 0.0))
    timeout = float(summary.get("timeout_rate", 0.0))
    avg_ret = float(summary.get("avg_episode_return", 0.0))

    result_rows = [
        ("summary_json", str(summary_path)),
        ("red_win_rate", pct(red)),
        ("blue_win_rate", pct(blue)),
        ("timeout_rate", pct(timeout)),
        ("avg_episode_return", f"{avg_ret:.6f}"),
    ]

    counts = summary.get("counts", {})
    if isinstance(counts, dict):
        for key in ["red_win", "blue_win", "timeout", "draw", "unknown"]:
            if key in counts:
                result_rows.append((f"count_{key}", str(counts[key])))

    print()
    print(render_table("Side-Eval Result", result_rows))


if __name__ == "__main__":
    main()

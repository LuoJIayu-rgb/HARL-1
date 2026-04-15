#!/usr/bin/env python3
"""Read-only monitor for st1v1 training logs.

This script parses the latest happo_st1v1_8M_final log and prints a compact
terminal table with progress and battle-related metrics when available.
"""

from __future__ import annotations

import argparse
import datetime as dt
import glob
import os
import re
from collections import deque
from typing import Dict, Iterable, List, Optional, Tuple

UPDATE_RE = re.compile(
    r"Env\s+(?P<env>\S+)\s+Task\s+(?P<task>\S+)\s+Algo\s+(?P<algo>\S+)\s+"
    r"Exp\s+(?P<exp>\S+)\s+updates\s+(?P<update_cur>\d+)/(?P<update_total>\d+)\s+episodes,\s+"
    r"total num timesteps\s+(?P<step_cur>\d+)/(?P<step_total>\d+),\s+FPS\s+(?P<fps>\d+)\.?"
)
STEP_REWARD_RE = re.compile(r"Average step reward is\s+([+-]?\d+(?:\.\d+)?)")
EPISODE_REWARD_RE = re.compile(
    r"Some episodes done, average episode reward is\s+([+-]?\d+(?:\.\d+)?)"
)
EVAL_AVG_REWARD_RE = re.compile(
    r"Evaluation average episode reward is\s+([+-]?\d+(?:\.\d+)?)"
)
GENERIC_RATE_RE = re.compile(
    r"\b(red_win_rate|blue_win_rate|win_rate|timeout_rate|draw_rate)\b\s*[:=]\s*([+-]?\d+(?:\.\d+)?)",
    re.IGNORECASE,
)
WIN_RATE_COUNT_RE = re.compile(
    r"\bWin Rate:\s*([+-]?\d+(?:\.\d+)?)%\s*\((\d+)/(\d+)\)",
    re.IGNORECASE,
)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Parse latest st1v1 training log and print progress table."
    )
    parser.add_argument(
        "--log-dir",
        default="/home/daji/Luojiayu/HARL-1/train_logs",
        help="Directory containing training logs.",
    )
    parser.add_argument(
        "--pattern",
        default="happo_st1v1_8M_final_*.log",
        help="Glob pattern for training logs.",
    )
    parser.add_argument(
        "--max-lines",
        type=int,
        default=8000,
        help="Only parse the latest N lines for speed.",
    )
    parser.add_argument(
        "--watch",
        action="store_true",
        help="Watch mode: refresh every interval seconds.",
    )
    parser.add_argument(
        "--interval",
        type=int,
        default=20,
        help="Refresh interval in seconds when --watch is enabled.",
    )
    return parser.parse_args()


def find_latest_log(log_dir: str, pattern: str) -> str:
    search_pattern = os.path.join(log_dir, pattern)
    files = glob.glob(search_pattern)
    if not files:
        raise FileNotFoundError(f"No log files matched: {search_pattern}")
    return max(files, key=os.path.getmtime)


def read_recent_lines(path: str, max_lines: int) -> List[str]:
    if max_lines <= 0:
        max_lines = 1
    dq: deque[str] = deque(maxlen=max_lines)
    with open(path, "r", encoding="utf-8", errors="ignore") as f:
        for line in f:
            dq.append(line.rstrip("\n"))
    return list(dq)


def _safe_float(text: str) -> Optional[float]:
    try:
        return float(text)
    except (TypeError, ValueError):
        return None


def parse_lines(lines: Iterable[str]) -> Dict[str, object]:
    latest_update: Dict[str, object] = {}
    latest_step_reward: Optional[float] = None
    latest_episode_reward: Optional[float] = None
    latest_eval_avg_reward: Optional[float] = None
    rate_metrics: Dict[str, float] = {}
    win_rate_count: Optional[Tuple[int, int]] = None

    for line in lines:
        m = UPDATE_RE.search(line)
        if m:
            latest_update = {
                "env": m.group("env"),
                "task": m.group("task"),
                "algo": m.group("algo"),
                "exp": m.group("exp"),
                "update_cur": int(m.group("update_cur")),
                "update_total": int(m.group("update_total")),
                "step_cur": int(m.group("step_cur")),
                "step_total": int(m.group("step_total")),
                "fps": int(m.group("fps")),
            }

        m = STEP_REWARD_RE.search(line)
        if m:
            latest_step_reward = _safe_float(m.group(1))

        m = EPISODE_REWARD_RE.search(line)
        if m:
            latest_episode_reward = _safe_float(m.group(1))

        m = EVAL_AVG_REWARD_RE.search(line)
        if m:
            latest_eval_avg_reward = _safe_float(m.group(1))

        m = GENERIC_RATE_RE.search(line)
        if m:
            key = m.group(1).lower()
            value = _safe_float(m.group(2))
            if value is not None:
                rate_metrics[key] = value

        m = WIN_RATE_COUNT_RE.search(line)
        if m:
            value = _safe_float(m.group(1))
            win = int(m.group(2))
            total = int(m.group(3))
            if value is not None:
                rate_metrics["win_rate"] = value / 100.0
            win_rate_count = (win, total)

    return {
        "latest_update": latest_update,
        "latest_step_reward": latest_step_reward,
        "latest_episode_reward": latest_episode_reward,
        "latest_eval_avg_reward": latest_eval_avg_reward,
        "rate_metrics": rate_metrics,
        "win_rate_count": win_rate_count,
    }


def format_pct(numerator: Optional[int], denominator: Optional[int]) -> str:
    if numerator is None or denominator in (None, 0):
        return "N/A"
    return f"{(numerator / denominator) * 100.0:.2f}%"


def format_float(value: Optional[float]) -> str:
    if value is None:
        return "N/A"
    return f"{value:.6f}"


def format_rate(name: str, value: float) -> str:
    if 0.0 <= value <= 1.0:
        return f"{value:.4f} ({value * 100.0:.2f}%)"
    if name.lower().endswith("_rate") and value > 1.0:
        return f"{value:.4f}%"
    return f"{value:.6f}"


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


def build_rows(log_path: str, parsed: Dict[str, object]) -> Tuple[List[Tuple[str, str]], List[Tuple[str, str]]]:
    log_mtime = dt.datetime.fromtimestamp(os.path.getmtime(log_path)).strftime(
        "%Y-%m-%d %H:%M:%S"
    )

    update = parsed.get("latest_update", {})
    assert isinstance(update, dict)

    update_cur = update.get("update_cur")
    update_total = update.get("update_total")
    step_cur = update.get("step_cur")
    step_total = update.get("step_total")

    core_rows: List[Tuple[str, str]] = [
        ("log_file", log_path),
        ("log_mtime", log_mtime),
        ("env", str(update.get("env", "N/A"))),
        ("task", str(update.get("task", "N/A"))),
        ("algo", str(update.get("algo", "N/A"))),
        ("exp", str(update.get("exp", "N/A"))),
        (
            "update_progress",
            "N/A"
            if update_cur is None or update_total is None
            else f"{update_cur}/{update_total}",
        ),
        (
            "update_percent",
            format_pct(
                int(update_cur) if isinstance(update_cur, int) else None,
                int(update_total) if isinstance(update_total, int) else None,
            ),
        ),
        (
            "timesteps",
            "N/A"
            if step_cur is None or step_total is None
            else f"{step_cur}/{step_total}",
        ),
        (
            "timestep_percent",
            format_pct(
                int(step_cur) if isinstance(step_cur, int) else None,
                int(step_total) if isinstance(step_total, int) else None,
            ),
        ),
        ("fps", str(update.get("fps", "N/A"))),
        (
            "avg_step_reward(last)",
            format_float(parsed.get("latest_step_reward")),
        ),
        (
            "avg_episode_reward(last)",
            format_float(parsed.get("latest_episode_reward")),
        ),
        (
            "eval_avg_episode_reward(last)",
            format_float(parsed.get("latest_eval_avg_reward")),
        ),
    ]

    rate_metrics = parsed.get("rate_metrics", {})
    assert isinstance(rate_metrics, dict)
    battle_rows: List[Tuple[str, str]] = []
    for key in sorted(rate_metrics.keys()):
        value = rate_metrics[key]
        if isinstance(value, (int, float)):
            battle_rows.append((key, format_rate(key, float(value))))

    win_rate_count = parsed.get("win_rate_count")
    if (
        isinstance(win_rate_count, tuple)
        and len(win_rate_count) == 2
        and all(isinstance(x, int) for x in win_rate_count)
    ):
        battle_rows.append(("win_rate_count", f"{win_rate_count[0]}/{win_rate_count[1]}"))

    return core_rows, battle_rows


def run_once(args: argparse.Namespace) -> None:
    latest_log = find_latest_log(args.log_dir, args.pattern)
    lines = read_recent_lines(latest_log, args.max_lines)
    parsed = parse_lines(lines)
    core_rows, battle_rows = build_rows(latest_log, parsed)

    print(render_table("Training Progress", core_rows))
    if battle_rows:
        print()
        print(render_table("Battle Metrics (if available in log)", battle_rows))
    else:
        print()
        print("Battle Metrics (if available in log)")
        print("No win-rate/timeout-rate fields were found in the parsed log segment.")


def main() -> None:
    args = parse_args()
    if not args.watch:
        run_once(args)
        return

    while True:
        os.system("clear")
        print(dt.datetime.now().strftime("%Y-%m-%d %H:%M:%S"))
        print()
        try:
            run_once(args)
        except Exception as exc:  # pylint: disable=broad-except
            print(f"Monitor error: {exc}")
        print()
        print(f"Refreshing in {args.interval}s... (Ctrl+C to stop)")
        try:
            import time

            time.sleep(max(args.interval, 1))
        except KeyboardInterrupt:
            print("\nStopped by user.")
            return


if __name__ == "__main__":
    main()

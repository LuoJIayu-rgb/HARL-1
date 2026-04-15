"""Evaluate trained policy on st1v1 and export summary metrics."""

import argparse
import csv
import json
import os
import sys
import time
from pathlib import Path
from typing import Any, Dict, List, Tuple

import numpy as np
import torch

_THIS_DIR = os.path.dirname(os.path.abspath(__file__))
_REPO_ROOT = os.path.dirname(_THIS_DIR)
if _REPO_ROOT not in sys.path:
    sys.path.insert(0, _REPO_ROOT)

from harl.algorithms.actors import ALGO_REGISTRY
from harl.utils.configs_tools import get_defaults_yaml_args
from harl.utils.envs_tools import get_num_agents, make_eval_env, set_seed
from harl.utils.models_tools import init_device


def parse_args() -> argparse.Namespace:
    """Parse command line arguments."""
    parser = argparse.ArgumentParser(
        formatter_class=argparse.ArgumentDefaultsHelpFormatter
    )
    parser.add_argument(
        "--model_dir",
        type=str,
        required=True,
        help="Checkpoint directory. Accepts either run_dir or run_dir/models.",
    )
    parser.add_argument(
        "--load_config",
        type=str,
        default="",
        help="Path to config.json. If empty, auto-detect from model_dir.",
    )
    parser.add_argument(
        "--algo",
        type=str,
        default=None,
        choices=list(ALGO_REGISTRY.keys()),
        help="Algorithm override. If omitted, uses config.json main_args.algo.",
    )
    parser.add_argument(
        "--env",
        type=str,
        default=None,
        help="Environment override. Must be st1v1 for this script.",
    )
    parser.add_argument(
        "--eval_episodes", type=int, default=50, help="Total evaluation episodes."
    )
    parser.add_argument(
        "--n_eval_rollout_threads",
        type=int,
        default=1,
        help="Number of parallel evaluation environments.",
    )
    parser.add_argument(
        "--seed",
        type=int,
        default=None,
        help="Seed override. If omitted, uses training seed from config.",
    )
    parser.add_argument(
        "--use_cpu",
        action="store_true",
        help="Force evaluation on CPU even if CUDA is available.",
    )
    parser.add_argument(
        "--save_dir",
        type=str,
        default="",
        help="Output directory for JSON and CSV. Defaults to run_dir.",
    )
    parser.add_argument(
        "--save_prefix",
        type=str,
        default="st1v1_eval",
        help="Output file prefix.",
    )
    return parser.parse_args()


def resolve_model_dir(model_dir_arg: str) -> Path:
    """Resolve checkpoint directory that directly contains actor_agent0.pt."""
    raw_path = Path(model_dir_arg).expanduser().resolve()
    if (raw_path / "actor_agent0.pt").exists():
        return raw_path
    candidate = raw_path / "models"
    if (candidate / "actor_agent0.pt").exists():
        return candidate
    raise FileNotFoundError(
        f"Cannot find actor checkpoint under {raw_path}. "
        "Expected actor_agent0.pt in model_dir or model_dir/models."
    )


def resolve_config_path(model_dir: Path, load_config: str) -> Path:
    """Resolve config.json path."""
    if load_config:
        config_path = Path(load_config).expanduser().resolve()
        if not config_path.exists():
            raise FileNotFoundError(f"Config not found: {config_path}")
        return config_path

    candidates = [model_dir / "config.json", model_dir.parent / "config.json"]
    for path in candidates:
        if path.exists():
            return path

    raise FileNotFoundError(
        "Cannot auto-detect config.json. Please pass --load_config explicitly."
    )


def to_numpy(value: Any) -> np.ndarray:
    """Convert tensor/array-like to numpy array."""
    if isinstance(value, torch.Tensor):
        return value.detach().cpu().numpy()
    return np.asarray(value)


def extract_result_code(thread_info: Any) -> int:
    """Extract result_code from vectorized env info entry."""
    info_dict: Any = None

    if isinstance(thread_info, dict):
        info_dict = thread_info
    elif isinstance(thread_info, np.ndarray):
        if thread_info.size > 0:
            info_dict = thread_info.flat[0]
    elif isinstance(thread_info, (list, tuple)):
        if len(thread_info) > 0:
            info_dict = thread_info[0]

    if isinstance(info_dict, dict):
        return int(info_dict.get("result_code", 0))
    return 0


def classify_result(result_code: int) -> str:
    """Map backend result code to outcome label."""
    if result_code == 1:
        return "red_win"
    if result_code == -1:
        return "blue_win"
    if result_code == -2:
        return "draw"
    if result_code in (-3, 0):
        return "timeout"
    return "unknown"


def build_actors(
    algo_name: str,
    algo_args: Dict[str, Any],
    eval_envs: Any,
    num_agents: int,
    device: torch.device,
) -> List[Any]:
    """Create actor objects consistent with the training config."""
    actor_cfg = {**algo_args["model"], **algo_args["algo"]}
    share_param = bool(algo_args["algo"].get("share_param", False))

    if share_param:
        shared_actor = ALGO_REGISTRY[algo_name](
            actor_cfg,
            eval_envs.observation_space[0],
            eval_envs.action_space[0],
            device=device,
        )
        return [shared_actor for _ in range(num_agents)]

    actors = []
    for agent_id in range(num_agents):
        actors.append(
            ALGO_REGISTRY[algo_name](
                actor_cfg,
                eval_envs.observation_space[agent_id],
                eval_envs.action_space[agent_id],
                device=device,
            )
        )
    return actors


def load_actor_checkpoints(
    actors: List[Any], model_dir: Path, num_agents: int, device: torch.device, share_param: bool
) -> None:
    """Load actor checkpoints from model_dir."""
    for agent_id in range(num_agents):
        ckpt_path = model_dir / f"actor_agent{agent_id}.pt"
        if not ckpt_path.exists() and share_param and agent_id > 0:
            continue
        if not ckpt_path.exists():
            raise FileNotFoundError(f"Missing checkpoint: {ckpt_path}")

        state_dict = torch.load(str(ckpt_path), map_location=device)
        actors[agent_id].actor.load_state_dict(state_dict)

    # Keep unique actor instances in eval mode.
    unique_actors = {}
    for actor in actors:
        unique_actors[id(actor)] = actor
    for actor in unique_actors.values():
        actor.prep_rollout()


def main() -> None:
    """Main function."""
    args = parse_args()

    if args.eval_episodes <= 0:
        raise ValueError("--eval_episodes must be > 0")
    if args.n_eval_rollout_threads <= 0:
        raise ValueError("--n_eval_rollout_threads must be > 0")

    model_dir = resolve_model_dir(args.model_dir)
    config_path = resolve_config_path(model_dir, args.load_config)

    with open(config_path, "r", encoding="utf-8") as file:
        all_config = json.load(file)

    main_args = all_config.get("main_args", {})
    algo_args = all_config.get("algo_args")
    env_args = all_config.get("env_args")
    if algo_args is None or env_args is None:
        raise ValueError(f"Invalid config file: {config_path}")

    algo_name = args.algo or main_args.get("algo", "happo")
    env_name = args.env or main_args.get("env", "st1v1")

    if env_name != "st1v1":
        raise ValueError(f"eval_st1v1.py only supports st1v1, got: {env_name}")
    if algo_name not in ALGO_REGISTRY:
        raise ValueError(f"Unsupported algorithm: {algo_name}")

    # If config does not contain algo/env defaults, fallback to yaml defaults.
    if not algo_args or not env_args:
        algo_args, env_args = get_defaults_yaml_args(algo_name, env_name)

    algo_args["train"]["model_dir"] = str(model_dir)
    algo_args["render"]["use_render"] = False
    algo_args["eval"]["use_eval"] = True
    algo_args["eval"]["eval_episodes"] = int(args.eval_episodes)
    algo_args["eval"]["n_eval_rollout_threads"] = int(args.n_eval_rollout_threads)

    if args.seed is not None:
        algo_args["seed"]["seed_specify"] = True
        algo_args["seed"]["seed"] = int(args.seed)

    if args.use_cpu:
        algo_args["device"]["cuda"] = False

    set_seed(algo_args["seed"])
    device = init_device(algo_args["device"])

    eval_envs = make_eval_env(
        env_name,
        algo_args["seed"]["seed"],
        algo_args["eval"]["n_eval_rollout_threads"],
        env_args,
    )

    num_agents = get_num_agents(env_name, env_args, eval_envs)
    actors = build_actors(algo_name, algo_args, eval_envs, num_agents, device)
    share_param = bool(algo_args["algo"].get("share_param", False))
    load_actor_checkpoints(actors, model_dir, num_agents, device, share_param)

    n_threads = algo_args["eval"]["n_eval_rollout_threads"]
    recurrent_n = int(algo_args["model"]["recurrent_n"])
    rnn_hidden_size = int(algo_args["model"]["hidden_sizes"][-1])

    eval_obs, _, eval_available_actions = eval_envs.reset()
    eval_rnn_states = np.zeros(
        (n_threads, num_agents, recurrent_n, rnn_hidden_size), dtype=np.float32
    )
    eval_masks = np.ones((n_threads, num_agents, 1), dtype=np.float32)

    thread_returns = np.zeros(n_threads, dtype=np.float64)
    episode_records: List[Dict[str, Any]] = []

    counts = {
        "red_win": 0,
        "blue_win": 0,
        "timeout": 0,
        "draw": 0,
        "unknown": 0,
    }

    target_episodes = algo_args["eval"]["eval_episodes"]
    eval_episode = 0

    try:
        while eval_episode < target_episodes:
            eval_actions_collector = []
            for agent_id in range(num_agents):
                available_actions = (
                    eval_available_actions[:, agent_id]
                    if eval_available_actions[0] is not None
                    else None
                )
                eval_actions, temp_rnn_state = actors[agent_id].act(
                    eval_obs[:, agent_id],
                    eval_rnn_states[:, agent_id],
                    eval_masks[:, agent_id],
                    available_actions,
                    deterministic=True,
                )
                eval_rnn_states[:, agent_id] = to_numpy(temp_rnn_state)
                eval_actions_collector.append(to_numpy(eval_actions))

            eval_actions = np.array(eval_actions_collector).transpose(1, 0, 2)

            (
                eval_obs,
                _,
                eval_rewards,
                eval_dones,
                eval_infos,
                eval_available_actions,
            ) = eval_envs.step(eval_actions)

            # Team return = mean over agent rewards in each env.
            thread_returns += eval_rewards[:, :, 0].mean(axis=1)
            eval_dones_env = np.all(eval_dones, axis=1)

            if np.any(eval_dones_env):
                eval_rnn_states[eval_dones_env == True] = np.zeros(
                    (
                        (eval_dones_env == True).sum(),
                        num_agents,
                        recurrent_n,
                        rnn_hidden_size,
                    ),
                    dtype=np.float32,
                )

            eval_masks = np.ones((n_threads, num_agents, 1), dtype=np.float32)
            eval_masks[eval_dones_env == True] = np.zeros(
                ((eval_dones_env == True).sum(), num_agents, 1), dtype=np.float32
            )

            for env_i in range(n_threads):
                if not eval_dones_env[env_i]:
                    continue
                if eval_episode >= target_episodes:
                    break

                result_code = extract_result_code(eval_infos[env_i])
                outcome = classify_result(result_code)
                counts[outcome] += 1

                episode_records.append(
                    {
                        "episode": eval_episode + 1,
                        "result_code": int(result_code),
                        "outcome": outcome,
                        "episode_return": float(thread_returns[env_i]),
                    }
                )

                thread_returns[env_i] = 0.0
                eval_episode += 1

    finally:
        eval_envs.close()

    avg_return = (
        float(np.mean([item["episode_return"] for item in episode_records]))
        if episode_records
        else 0.0
    )

    summary = {
        "algo": algo_name,
        "env": env_name,
        "model_dir": str(model_dir),
        "config_path": str(config_path),
        "eval_episodes": int(target_episodes),
        "n_eval_rollout_threads": int(n_threads),
        "seed": int(algo_args["seed"]["seed"]),
        "red_win_rate": counts["red_win"] / float(target_episodes),
        "blue_win_rate": counts["blue_win"] / float(target_episodes),
        "timeout_rate": counts["timeout"] / float(target_episodes),
        "avg_episode_return": avg_return,
        "counts": counts,
        "generated_at": time.strftime("%Y-%m-%d %H:%M:%S", time.localtime()),
    }

    save_dir = (
        Path(args.save_dir).expanduser().resolve()
        if args.save_dir
        else model_dir.parent.resolve()
    )
    save_dir.mkdir(parents=True, exist_ok=True)

    json_path = save_dir / f"{args.save_prefix}_summary.json"
    csv_path = save_dir / f"{args.save_prefix}_episodes.csv"

    with open(json_path, "w", encoding="utf-8") as file:
        json.dump(summary, file, ensure_ascii=False, indent=2)

    with open(csv_path, "w", encoding="utf-8", newline="") as file:
        writer = csv.DictWriter(
            file,
            fieldnames=["episode", "result_code", "outcome", "episode_return"],
        )
        writer.writeheader()
        writer.writerows(episode_records)

    print("Evaluation complete.")
    print(f"red_win_rate: {summary['red_win_rate']:.4f}")
    print(f"blue_win_rate: {summary['blue_win_rate']:.4f}")
    print(f"timeout_rate: {summary['timeout_rate']:.4f}")
    print(f"avg_episode_return: {summary['avg_episode_return']:.4f}")
    print(f"summary_json: {json_path}")
    print(f"episodes_csv: {csv_path}")


if __name__ == "__main__":
    main()

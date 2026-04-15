"""Collect one red-win and one blue-win ACMI replay for a st1v1 checkpoint."""

import argparse
import json
import os
import shutil
import sys
from pathlib import Path
from typing import Any, Dict, List, Optional

import numpy as np
import torch

_THIS_DIR = os.path.dirname(os.path.abspath(__file__))
_REPO_ROOT = os.path.dirname(_THIS_DIR)
if _REPO_ROOT not in sys.path:
    sys.path.insert(0, _REPO_ROOT)

from harl.algorithms.actors import ALGO_REGISTRY
from harl.envs.st1v1_env.env_fp import PettingZooUAVCombatEnv_ST1V1
from harl.utils.configs_tools import get_defaults_yaml_args
from harl.utils.envs_tools import set_seed
from harl.utils.models_tools import init_device


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        formatter_class=argparse.ArgumentDefaultsHelpFormatter
    )
    parser.add_argument(
        "--model_dir",
        type=str,
        required=True,
        help="Checkpoint directory. Accepts run_dir or run_dir/models.",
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
        "--eval_episodes",
        type=int,
        default=50,
        help="Target episodes to run before attempting to stop.",
    )
    parser.add_argument(
        "--max_episodes",
        type=int,
        default=300,
        help="Hard cap to avoid infinite retries if red-win is too rare.",
    )
    parser.add_argument(
        "--seed",
        type=int,
        default=None,
        help="Seed override. If omitted, uses training seed from config.",
    )
    parser.add_argument(
        "--record_dir",
        type=str,
        default="refine_record/st1v1_pick_1m_tmp",
        help="Temporary directory for generated ACMI files.",
    )
    parser.add_argument(
        "--record_prefix",
        type=str,
        default="st1v1_pick1m",
        help="Prefix for temporary ACMI files.",
    )
    parser.add_argument(
        "--output_red",
        type=str,
        default="red_win_1M.acmi",
        help="Output filename for selected red-win replay.",
    )
    parser.add_argument(
        "--output_blue",
        type=str,
        default="blue_win_1M.acmi",
        help="Output filename for selected blue-win replay.",
    )
    parser.add_argument(
        "--keep_temp",
        action="store_true",
        help="Keep temporary replay directory after selection.",
    )
    return parser.parse_args()


def resolve_model_dir(model_dir_arg: str) -> Path:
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
    if isinstance(value, torch.Tensor):
        return value.detach().cpu().numpy()
    return np.asarray(value)


def classify_result(result_code: int) -> str:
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
    obs_spaces: List[Any],
    action_spaces: List[Any],
    num_agents: int,
    device: torch.device,
) -> List[Any]:
    actor_cfg = {**algo_args["model"], **algo_args["algo"]}
    share_param = bool(algo_args["algo"].get("share_param", False))

    if share_param:
        shared_actor = ALGO_REGISTRY[algo_name](
            actor_cfg,
            obs_spaces[0],
            action_spaces[0],
            device=device,
        )
        return [shared_actor for _ in range(num_agents)]

    actors: List[Any] = []
    for agent_id in range(num_agents):
        actors.append(
            ALGO_REGISTRY[algo_name](
                actor_cfg,
                obs_spaces[agent_id],
                action_spaces[agent_id],
                device=device,
            )
        )
    return actors


def load_actor_checkpoints(
    actors: List[Any],
    model_dir: Path,
    num_agents: int,
    device: torch.device,
    share_param: bool,
) -> None:
    for agent_id in range(num_agents):
        ckpt_path = model_dir / f"actor_agent{agent_id}.pt"
        if not ckpt_path.exists() and share_param and agent_id > 0:
            continue
        if not ckpt_path.exists():
            raise FileNotFoundError(f"Missing checkpoint: {ckpt_path}")

        state_dict = torch.load(str(ckpt_path), map_location=device)
        actors[agent_id].actor.load_state_dict(state_dict)

    unique_actors = {}
    for actor in actors:
        unique_actors[id(actor)] = actor
    for actor in unique_actors.values():
        actor.prep_rollout()


def main() -> None:
    args = parse_args()

    if args.eval_episodes <= 0:
        raise ValueError("--eval_episodes must be > 0")
    if args.max_episodes < args.eval_episodes:
        raise ValueError("--max_episodes must be >= --eval_episodes")

    model_dir = resolve_model_dir(args.model_dir)
    config_path = resolve_config_path(model_dir, args.load_config)

    with open(config_path, "r", encoding="utf-8") as file:
        all_config = json.load(file)

    main_args = all_config.get("main_args", {})
    algo_args = all_config.get("algo_args")
    env_args = all_config.get("env_args")

    algo_name = args.algo or main_args.get("algo", "happo")
    env_name = args.env or main_args.get("env", "st1v1")

    if env_name != "st1v1":
        raise ValueError(f"collect_st1v1_win_replays.py only supports st1v1, got: {env_name}")
    if algo_name not in ALGO_REGISTRY:
        raise ValueError(f"Unsupported algorithm: {algo_name}")

    if not algo_args or not env_args:
        algo_args, env_args = get_defaults_yaml_args(algo_name, env_name)

    if args.seed is not None:
        algo_args["seed"]["seed_specify"] = True
        algo_args["seed"]["seed"] = int(args.seed)

    # Replay collection is typically light; keep CPU path stable.
    algo_args["device"]["cuda"] = False

    set_seed(algo_args["seed"])
    device = init_device(algo_args["device"])

    temp_record_dir = Path(args.record_dir).expanduser().resolve()
    if temp_record_dir.exists():
        shutil.rmtree(temp_record_dir)
    temp_record_dir.mkdir(parents=True, exist_ok=True)

    env = PettingZooUAVCombatEnv_ST1V1(
        render_mode=None,
        episode_limit=int(env_args.get("episode_limit", 500)),
        action_repeat=int(env_args.get("action_repeat", 20)),
        record_file=True,
        record_dir=str(temp_record_dir),
        record_prefix=str(args.record_prefix),
        print_episode_result=False,
        backend_print_missile_log=False,
        reward_scale=float(env_args.get("reward_scale", 1.0)),
    )

    agents = list(env.possible_agents)
    num_agents = len(agents)
    obs_spaces = [env.observation_space(agent) for agent in agents]
    action_spaces = [env.action_space(agent) for agent in agents]

    actors = build_actors(algo_name, algo_args, obs_spaces, action_spaces, num_agents, device)
    share_param = bool(algo_args["algo"].get("share_param", False))
    load_actor_checkpoints(actors, model_dir, num_agents, device, share_param)

    recurrent_n = int(algo_args["model"]["recurrent_n"])
    hidden_size = int(algo_args["model"]["hidden_sizes"][-1])

    red_win_path: Optional[Path] = None
    blue_win_path: Optional[Path] = None
    records: List[Dict[str, Any]] = []

    try:
        episode_idx = 0
        while episode_idx < args.max_episodes:
            obs, _ = env.reset()

            rnn_states = {
                agent: np.zeros((1, recurrent_n, hidden_size), dtype=np.float32)
                for agent in agents
            }
            masks = {agent: np.ones((1, 1), dtype=np.float32) for agent in agents}

            episode_return = 0.0
            infos: Dict[str, Dict[str, Any]] = {}
            terminations: Dict[str, bool] = {}
            truncations: Dict[str, bool] = {}

            while env.agents:
                action_dict: Dict[str, np.ndarray] = {}
                for agent_id, agent in enumerate(agents):
                    if agent not in obs:
                        continue
                    action, temp_rnn_state = actors[agent_id].act(
                        np.expand_dims(obs[agent], axis=0),
                        rnn_states[agent],
                        masks[agent],
                        None,
                        deterministic=True,
                    )
                    rnn_states[agent] = to_numpy(temp_rnn_state)
                    action_dict[agent] = to_numpy(action)[0]

                obs, rewards, terminations, truncations, infos = env.step(action_dict)
                for agent in rewards:
                    episode_return += float(rewards[agent])

                for agent in agents:
                    done_flag = bool(
                        terminations.get(agent, False) or truncations.get(agent, False)
                    )
                    if done_flag:
                        rnn_states[agent][:] = 0.0
                        masks[agent][:] = 0.0
                    else:
                        masks[agent][:] = 1.0

            info = infos.get("red_1", {})
            result_code = int(info.get("result_code", 0))
            outcome = classify_result(result_code)

            record_file = str(info.get("record_file", ""))
            if not record_file:
                record_file = str(getattr(env, "last_record_path", ""))
            record_path = Path(record_file).expanduser().resolve() if record_file else None

            records.append(
                {
                    "episode": episode_idx + 1,
                    "result_code": result_code,
                    "outcome": outcome,
                    "episode_return": episode_return,
                    "record_file": str(record_path) if record_path is not None else "",
                }
            )

            if (
                outcome == "red_win"
                and red_win_path is None
                and record_path is not None
                and record_path.exists()
            ):
                red_win_path = record_path

            if (
                outcome == "blue_win"
                and blue_win_path is None
                and record_path is not None
                and record_path.exists()
            ):
                blue_win_path = record_path

            episode_idx += 1
            if episode_idx % 10 == 0:
                print(
                    f"progress: episode={episode_idx}, red_found={red_win_path is not None}, "
                    f"blue_found={blue_win_path is not None}"
                )

            if episode_idx >= args.eval_episodes and red_win_path and blue_win_path:
                break

    finally:
        env.close()

    counts = {"red_win": 0, "blue_win": 0, "draw": 0, "timeout": 0, "unknown": 0}
    for item in records:
        counts[item["outcome"]] = counts.get(item["outcome"], 0) + 1

    if red_win_path is None or blue_win_path is None:
        raise RuntimeError(
            "Failed to collect both red-win and blue-win replays. "
            f"episodes={len(records)}, counts={counts}, temp_dir={temp_record_dir}"
        )

    output_red = Path(args.output_red)
    if not output_red.is_absolute():
        output_red = Path.cwd() / output_red
    output_blue = Path(args.output_blue)
    if not output_blue.is_absolute():
        output_blue = Path.cwd() / output_blue

    shutil.copy2(red_win_path, output_red)
    shutil.copy2(blue_win_path, output_blue)

    print("selection complete")
    print(f"episodes_run={len(records)}")
    print(f"counts={counts}")
    print(f"red_source={red_win_path}")
    print(f"blue_source={blue_win_path}")
    print(f"red_output={output_red}")
    print(f"blue_output={output_blue}")

    if not args.keep_temp:
        shutil.rmtree(temp_record_dir, ignore_errors=True)
        print(f"temp_dir_removed={temp_record_dir}")
    else:
        print(f"temp_dir_kept={temp_record_dir}")


if __name__ == "__main__":
    main()

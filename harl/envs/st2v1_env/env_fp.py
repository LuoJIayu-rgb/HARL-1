import importlib
import functools
import os
from datetime import datetime, timezone
from typing import Any, Dict, Optional, Tuple

import numpy as np
from gymnasium import spaces
from pettingzoo import ParallelEnv

_BACKEND_IMPORT_ERROR = None
try:
    backend = importlib.import_module("harl.envs.st2v1_env.AirCombat_demo_st2v1_fp")
except ImportError as exc:
    backend = None
    _BACKEND_IMPORT_ERROR = exc


class PettingZooUAVCombatEnv_ST2V1(ParallelEnv):
    """PettingZoo wrapper over state-transition 6v6 backend in 2v1 mode."""

    metadata = {"render_modes": ["human"], "name": "uav_st2v1"}

    def __init__(
        self,
        render_mode=None,
        episode_limit=500,
        action_repeat=20,
        record_file=False,
        record_dir="refine_record/st2v1",
        record_prefix="st2v1",
        print_episode_result=False,
        backend_print_missile_log=False,
        reward_scale=1.0,
    ):
        super().__init__()
        if backend is None:
            raise ImportError(
                "Cannot import `AirCombat_demo_st2v1_fp`. Build the pybind module first. "
                "See `harl/envs/st2v1_env/README.md` for build steps."
            ) from _BACKEND_IMPORT_ERROR

        self.render_mode = render_mode
        self.episode_limit = int(episode_limit)
        self.action_repeat = int(action_repeat)
        self.record_file = bool(record_file)
        self.record_dir = str(record_dir)
        self.record_prefix = str(record_prefix)
        self.print_episode_result = bool(print_episode_result)
        self.backend_print_missile_log = bool(backend_print_missile_log)
        self.reward_scale = float(reward_scale)

        self.possible_agents = ["red_1", "red_2"]
        self.agents = []

        self.obs_dim = int(backend.get_obs_size())
        self.state_dim = int(backend.get_state_size())
        self.step_count = 0
        self.last_result = 0
        self.last_record_path = ""
        self._prev_target_dist: Dict[str, Optional[float]] = {}
        self._prev_warn_cnt: Dict[str, float] = {}
        self._prev_missile_cnt: Dict[str, float] = {}
        self._agent_failed: Dict[str, bool] = {}

        if self.record_file:
            os.makedirs(self.record_dir, exist_ok=True)

    def _make_record_path(self):
        timestamp = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
        filename = f"{self.record_prefix}_{timestamp}.acmi"
        return os.path.join(self.record_dir, filename)

    @functools.lru_cache(maxsize=None)
    def observation_space(self, agent):
        return spaces.Box(low=-np.inf, high=np.inf, shape=(self.obs_dim,), dtype=np.float32)

    @functools.lru_cache(maxsize=None)
    def action_space(self, agent):
        return spaces.Box(low=-1.0, high=1.0, shape=(3,), dtype=np.float32)

    def _unnormalize(self, action):
        # heading: [0, 360], altitude: [3000, 12000], tas: [220, 420]
        h = float(np.clip((action[0] + 1.0) * 180.0, 0.0, 360.0))
        a = float(np.clip(7500.0 + action[1] * 4500.0, 3000.0, 12000.0))
        s = float(np.clip(320.0 + action[2] * 100.0, 220.0, 420.0))
        return h, a, s

    def _build_obs_dict(self, red1_obs, red2_obs):
        return {
            "red_1": np.asarray(red1_obs, dtype=np.float32),
            "red_2": np.asarray(red2_obs, dtype=np.float32),
        }

    def reset(self, seed=None, options=None):
        del seed, options
        self.agents = self.possible_agents[:]
        self.step_count = 0
        self.last_result = 0
        self._prev_target_dist = {agent: None for agent in self.possible_agents}
        self._prev_warn_cnt = {agent: 0.0 for agent in self.possible_agents}
        self._prev_missile_cnt = {agent: 0.0 for agent in self.possible_agents}
        self._agent_failed = {agent: False for agent in self.possible_agents}

        record_path = ""
        if self.record_file:
            record_path = self._make_record_path()
            self.last_record_path = record_path

        if hasattr(backend, "set_missile_log_enabled"):
            backend.set_missile_log_enabled(self.backend_print_missile_log)

        try:
            red1_obs, red2_obs = backend.CEnvInit(self.record_file, record_path)
        except TypeError:
            # Backward compatibility: older compiled module only accepts record_file.
            red1_obs, red2_obs = backend.CEnvInit(self.record_file)
        obs = self._build_obs_dict(red1_obs, red2_obs)

        infos = {agent: {} for agent in self.possible_agents}
        return obs, infos

    def _team_outcome(self, result):
        if result == 1:
            return 10.0
        if result == -1:
            return -10.0
        if result == -3:
            return -20.0
        return 0.0

    def _agent_shaped_reward(self, agent: str, obs: np.ndarray) -> float:
        # Match legacy-style shaping as much as possible with compact st2v1 observations.
        is_alive = float(obs[0]) > 0.5
        target_dist = float(obs[11])
        target_bearing = abs(float(obs[12]))
        warn_cnt = float(obs[16])
        missile_cnt = float(obs[8])

        if not is_alive:
            if not self._agent_failed[agent]:
                self._agent_failed[agent] = True
                return -10.0
            return 0.0

        reward = 0.0

        # Approach/positioning reward (legacy attack-style behavior).
        if target_dist > 0.0:
            if 20000.0 < target_dist < 70000.0:
                reward += 0.10

            prev_dist = self._prev_target_dist[agent]
            if prev_dist is not None:
                if target_dist < prev_dist:
                    reward += 0.05
                else:
                    reward -= 0.02

            if target_bearing < 30.0:
                reward += 0.10
            elif target_bearing > 90.0:
                reward -= 0.05

        # Reward launch events via missile-count decrease.
        prev_msl = self._prev_missile_cnt[agent]
        if prev_msl > 0.0 and missile_cnt < prev_msl:
            reward += 5.0

        # Simple evasion reward proxy from warning count reduction.
        prev_warn = self._prev_warn_cnt[agent]
        if prev_warn > warn_cnt:
            reward += 2.0

        self._prev_target_dist[agent] = target_dist if target_dist > 0.0 else self._prev_target_dist[agent]
        self._prev_warn_cnt[agent] = warn_cnt
        self._prev_missile_cnt[agent] = missile_cnt
        return reward

    def step(self, actions):
        if not self.agents:
            return {}, {}, {}, {}, {}

        a1 = np.asarray(actions.get("red_1", np.zeros(3, dtype=np.float32)), dtype=np.float32)
        a2 = np.asarray(actions.get("red_2", np.zeros(3, dtype=np.float32)), dtype=np.float32)

        h1, alt1, tas1 = self._unnormalize(a1)
        h2, alt2, tas2 = self._unnormalize(a2)

        red1_obs = None
        red2_obs = None
        result = 0
        for _ in range(self.action_repeat):
            red1_obs, red2_obs = backend.step(h1, alt1, tas1, h2, alt2, tas2)
            result = int(backend.get_result())
            if result != 0:
                break

        self.step_count += 1
        self.last_result = result

        obs = self._build_obs_dict(red1_obs, red2_obs)

        team_outcome = self._team_outcome(result)
        r1 = (self._agent_shaped_reward("red_1", obs["red_1"]) + team_outcome) * self.reward_scale
        r2 = (self._agent_shaped_reward("red_2", obs["red_2"]) + team_outcome) * self.reward_scale
        rewards = {"red_1": r1, "red_2": r2}

        terminated = result != 0
        truncated = self.step_count >= self.episode_limit and not terminated

        terminations = {agent: terminated for agent in self.possible_agents}
        truncations = {agent: truncated for agent in self.possible_agents}

        info_red_1: Dict[str, Any] = {"result_code": result}
        info_red_2: Dict[str, Any] = {"result_code": result}
        infos = {"red_1": info_red_1, "red_2": info_red_2}

        if self.record_file and self.last_record_path:
            infos["red_1"]["record_file"] = self.last_record_path
            infos["red_2"]["record_file"] = self.last_record_path

        if terminated or truncated:
            self.agents = []
            if self.print_episode_result:
                print(f"[ST2V1] result={result}, steps={self.step_count}")

        return obs, rewards, terminations, truncations, infos

    def state(self):
        return self.get_state()

    def get_state(self):
        return np.asarray(backend.GetGlobalStateArray(), dtype=np.float32)

    def get_state_size(self):
        return self.state_dim

    def get_avail_agent_actions(self, agent_id):
        del agent_id
        return None

    def render(self):
        return None

    def close(self):
        if backend is not None and hasattr(backend, "close_env"):
            backend.close_env()
        return None


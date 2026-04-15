import gymnasium as gym
import numpy as np

from harl.envs.st2v1_env.env_fp import PettingZooUAVCombatEnv_ST2V1


class HARLST2V1Env:
    def __init__(self, args):
        self.args = args
        self.env = PettingZooUAVCombatEnv_ST2V1(
            render_mode=args.get("render_mode", None),
            episode_limit=args.get("episode_limit", 500),
            action_repeat=args.get("action_repeat", 20),
            record_file=args.get("record_file", False),
            record_dir=args.get("record_dir", "refine_record/st2v1"),
            record_prefix=args.get("record_prefix", "st2v1"),
            print_episode_result=args.get("print_episode_result", False),
            backend_print_missile_log=args.get("backend_print_missile_log", False),
            reward_scale=args.get("reward_scale", 1.0),
        )

        self.n_agents = len(self.env.possible_agents)
        self.agents = list(self.env.possible_agents)

        self.observation_space = [self.env.observation_space(agent) for agent in self.agents]
        self.action_space = [self.env.action_space(agent) for agent in self.agents]

        state_size = self.env.get_state_size()
        self.share_observation_space = [
            gym.spaces.Box(low=-np.inf, high=np.inf, shape=(state_size,), dtype=np.float32)
            for _ in range(self.n_agents)
        ]

    def step(self, actions):
        action_dict = {}
        for i, agent in enumerate(self.agents):
            if isinstance(actions, np.ndarray):
                action_dict[agent] = actions[i]
            elif isinstance(actions, list):
                action_dict[agent] = actions[i]
            else:
                action_dict[agent] = np.asarray(actions[agent], dtype=np.float32)

        obs, rewards, terminations, truncations, infos = self.env.step(action_dict)
        local_obs = [obs[agent] for agent in self.agents]  # type: ignore[index]

        state = self.env.state().astype(np.float32)
        global_state = [state.copy() for _ in range(self.n_agents)]

        rewards_list = [[float(rewards[agent])] for agent in self.agents]
        dones = [bool(terminations[agent] or truncations[agent]) for agent in self.agents]
        infos_list = [infos[agent] for agent in self.agents]

        return local_obs, global_state, rewards_list, dones, infos_list, self.get_avail_actions()

    def reset(self):
        obs, _ = self.env.reset()
        local_obs = [obs[agent] for agent in self.agents]  # type: ignore[index]

        state = self.env.state().astype(np.float32)
        global_state = [state.copy() for _ in range(self.n_agents)]

        return local_obs, global_state, self.get_avail_actions()

    def get_avail_actions(self):
        return None

    def seed(self, seed=None):
        self.env.reset(seed=seed)

    def render(self):
        return self.env.render()

    def close(self):
        self.env.close()


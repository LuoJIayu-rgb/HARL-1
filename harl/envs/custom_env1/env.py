import gymnasium as gym
import numpy as np
from harl.envs.custom_env.env_fp import PettingZooUAVCombatEnv_FP

class HARLUAVEnv:
    def __init__(self, args):
        self.args = args
        # Extract args if available, otherwise use defaults
        render_mode = args.get("render_mode", None)
        record_states = args.get("record_states", False)
        record_dir = args.get("record_dir", "recordings")
        print_episode_result = args.get("print_episode_result", False)
        
        self.env = PettingZooUAVCombatEnv_FP(
            render_mode=render_mode,
            record_states=record_states,
            record_dir=record_dir,
            print_episode_result=print_episode_result
        )
        self.n_agents = len(self.env.possible_agents)
        self.agents = self.env.possible_agents
        
        # Define observation space (assuming homogeneous agents for simplicity, or take the first one)
        # In HARL, usually observation_space is a list of spaces if agents are heterogeneous, 
        # or a single space if homogeneous. PettingZooMPEEnv unwraps it to a list.
        self.observation_space = [self.env.observation_space(agent) for agent in self.agents]
        
        # Define action space
        self.action_space = [self.env.action_space(agent) for agent in self.agents]
        
        # Define share_observation_space
        # The environment has a global state
        state_size = self.env.get_state_size()
        self.share_observation_space = [gym.spaces.Box(
            low=-1.0, high=1.0, shape=(state_size,), dtype=np.float32
        ) for _ in range(self.n_agents)]

    def step(self, actions):
        """
        return local_obs, global_state, rewards, dones, infos, available_actions
        """
        # actions is a list of actions for each agent, or a numpy array
        # PettingZooUAVCombatEnv_FP expects a dictionary {agent_name: action}
        
        # Convert actions to dictionary
        action_dict = {}
        for i, agent in enumerate(self.agents):
            # If actions is a numpy array of shape (n_agents, action_dim)
            if isinstance(actions, np.ndarray):
                action_dict[agent] = actions[i]
            elif isinstance(actions, list):
                action_dict[agent] = actions[i]
        
        obs, rewards, terminations, truncations, infos = self.env.step(action_dict)
        
        # Convert results to lists
        local_obs = [obs[agent] for agent in self.agents]
        
        # Global state
        s = self.env.state()
        global_state = [s for _ in range(self.n_agents)]
        
        # Rewards
        rewards_list = [[rewards[agent]] for agent in self.agents]
        
        # Dones
        dones = [terminations[agent] or truncations[agent] for agent in self.agents]
        
        # Infos
        infos_list = [infos[agent] for agent in self.agents]
        
        # Available actions
        avail_actions = self.get_avail_actions()

        # # 调试输出（谨慎：可能较多）
        # try:
        #     print(
        #         "[DEBUG HARL Env.step]",
        #         "obs_shapes=", [getattr(o, "shape", None) for o in local_obs],
        #         "global_state_shape=", getattr(np.array(global_state), "shape", None),
        #         "rewards=", rewards_list,
        #         "dones=", dones,
        #     )
        # except Exception as debug_e:
        #     print(f"[DEBUG HARL Env.step] print error: {debug_e}")
        
        return (
            local_obs,
            global_state,
            rewards_list,
            dones,
            infos_list,
            avail_actions,
        )

    def reset(self):
        """Returns initial observations and states"""
        obs, infos = self.env.reset()
        
        local_obs = [obs[agent] for agent in self.agents]
        s = self.env.state()
        global_state = [s for _ in range(self.n_agents)]
        avail_actions = self.get_avail_actions()
        
        return local_obs, global_state, avail_actions

    def get_avail_actions(self):
        # For continuous action space, return None
        return None

    def seed(self, seed=None):
        # PettingZooUAVCombatEnv_FP might not implement seed directly in a way gym expects,
        # but we can pass it to reset if needed, or if it has a seed method.
        # The provided code for env_fp.py didn't show a seed method, but reset takes a seed.
        pass

    def render(self):
        return self.env.render()

    def close(self):
        self.env.close()

from custom_env.env import UAVCombatEnv
import time

from stable_baselines3 import PPO, A2C, DQN
from stable_baselines3.common.monitor import Monitor

env = UAVCombatEnv()

epochs = 3
for epoch in range(epochs):
    obs, info = env.reset(options=True)
    ep_reward = 0
    done = False
    while not done:
        action= env.action_space.sample()
        print("Action: ", action)
        obs, reward, done, truncated,  info = env.step(1)
        ep_reward += reward
        env.render()
        # time.sleep(0.1)
        if done:
            print("Done!", "reward=", reward)
    print(f"Episode {epoch+1} 奖励：{ep_reward:.1f}")
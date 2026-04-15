from custom_env.env import UAVCombatEnv

from stable_baselines3 import PPO, A2C, DQN
from stable_baselines3.common.monitor import Monitor
from stable_baselines3.common.callbacks import BaseCallback, CheckpointCallback, CallbackList

# 设置检查点回调（自动保存模型）
checkpoint_callback = CheckpointCallback(
    save_freq=10000,  # 每10000步保存一次
    save_path="./models/",
    name_prefix="ppo5_model"
)

# Train the agent
env = UAVCombatEnv()
model = DQN("MlpPolicy", env, tensorboard_log="./run/logs/", verbose=1).learn(total_timesteps=1e6, callback=checkpoint_callback)

# Test the trained agent
obs, info = env.reset()
n_steps = 20
for step in range(n_steps):
    action, _ = model.predict(obs,  deterministic=True)
    print(f"Step {step + 1}")
    print("Action: ", action)
    obs, reward, done, truncated,  info = env.step(action)
    print("obs=", obs, "reward=", reward, "done=", done)
    env.render()
    if done:
        # Note that the VecEnv resets automatically
        # when a done signal is encountered
        print("Goal reached!", "reward=", reward)
        break
from custom_env.env import UAVCombatEnv
import time

from stable_baselines3 import PPO, A2C, DQN

# 1. 加载模型（无需重新创建策略网络）
loaded_model = DQN.load("./models/ppo5_model_1000000_steps")

# 2. 必须重新创建环境（与训练时相同的环境配置）
env = UAVCombatEnv()  

# 3. 使用模型进行预测
epochs = 1
for epoch in range(epochs):
    obs, info = env.reset(options=True)
    ep_reward = 0
    done = False
    while not done:
        action, _ = loaded_model.predict(obs,  deterministic=True)
        print("Action: ", action+1)
        obs, reward, done, truncated,  info = env.step(action)
        # print("Reward: ", reward)
        ep_reward += reward
        env.render()
        time.sleep(0.01)
        if done:
            print("Done!", "reward=", reward)
    print(f"Episode {epoch+1} 奖励：{ep_reward:.1f}")

# 可能是因为训练和测试环境中使用的是不同版本的 numpy
# 测试版本为(lenovo):1.23.0
# custom_env/__init__.py
from gymnasium.envs.registration import register

register(
    id="uav-combat-v0",
    # 入口点直接指向 EPyMARL 增强后的 PettingZooWrapper
    entry_point="envs.pz_wrapper:PettingZooWrapper",
    # 通过 kwargs 传入您的自定义环境的完整路径
    kwargs={
        "lib_name": "custom",  # 可以是任意占位符
        "env_name": "custom_env.env:PettingZooUAVCombatEnv" # "模块路径:类名"
    }
)
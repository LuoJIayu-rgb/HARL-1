# ST 2v1 Environment

This package connects HARL with the `state-transition 6v6` backend in a 2v1 setup.

## Files

- `env_fp.py`: PettingZoo `ParallelEnv` wrapper.
- `env.py`: HARL adapter (`reset/step` format used by runners).
- `uav_logger.py`: logger hook.
- `test_env_fp.py`: quick smoke test.

## Backend Module

The Python extension must be available as:

- `harl/envs/st2v1_env/AirCombat_demo_st2v1_fp*.pyd` (Windows)
- or `harl/envs/st2v1_env/AirCombat_demo_st2v1_fp*.so` (Linux)

The wrapper expects these functions from the module:

- `CEnvInit(record_file=False)`
- `step(h1, a1, s1, h2, a2, s2)`
- `get_result()`
- `GetGlobalStateArray()`
- `get_obs_size()`
- `get_state_size()`

## Build (Windows / PowerShell)

`state-transition 6v6` now includes a dedicated pybind CMake target that exports
`AirCombat_demo_st2v1_fp` directly into this folder.

```powershell
Push-Location "D:\HARL - 副本\state-transition 6v6"
cmake -S . -B build_pybind -DPython3_EXECUTABLE="<your_python.exe>"
cmake --build build_pybind --config Release
Pop-Location
```

After build, verify the module file exists in `harl/envs/st2v1_env` (for example
`AirCombat_demo_st2v1_fp.cp311-win_amd64.pyd`).


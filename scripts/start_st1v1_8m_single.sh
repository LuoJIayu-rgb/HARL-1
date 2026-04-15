#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

PATTERN="happo-st1v1-happo_st1v1_8M_final"
if pgrep -f "$PATTERN" >/dev/null 2>&1; then
  echo "ERROR: training is already running; refusing to start a duplicate run."
  pgrep -af "$PATTERN" || true
  exit 1
fi

source "$HOME/miniconda3/etc/profile.d/conda.sh"
conda activate harl

mkdir -p train_logs
TS="$(date +%Y%m%d_%H%M%S)"
LOG_FILE="train_logs/happo_st1v1_8M_final_${TS}.log"
RECV_TIMEOUT_S="${HARL_SUBPROC_RECV_TIMEOUT_S:-300}"
ROLLOUT_THREADS="${HARL_N_ROLLOUT_THREADS:-}"

TRAIN_CMD=(
  python examples/train.py
  --algo happo
  --env st1v1
  --exp_name happo_st1v1_8M_final
  --num_env_steps 8000000
  --use_eval True
  --n_eval_rollout_threads 1
  --eval_interval 25
  --eval_episodes 50
  --backend_print_missile_log False
)

if [[ -n "$ROLLOUT_THREADS" ]]; then
  TRAIN_CMD+=(--n_rollout_threads "$ROLLOUT_THREADS")
fi

nohup env HARL_SUBPROC_RECV_TIMEOUT_S="$RECV_TIMEOUT_S" CUDA_VISIBLE_DEVICES=2,3 "${TRAIN_CMD[@]}" \
  > "$LOG_FILE" 2>&1 < /dev/null &

PID=$!
echo "TRAIN_PID=$PID"
echo "TRAIN_LOG=$LOG_FILE"
echo "HARL_SUBPROC_RECV_TIMEOUT_S=$RECV_TIMEOUT_S"
echo "HARL_N_ROLLOUT_THREADS=${ROLLOUT_THREADS:-from_yaml}"
echo "NEXT: ./scripts/check_st1v1_8m_liveness.sh"

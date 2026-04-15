#!/usr/bin/env bash
set -euo pipefail

echo "[GUARD] disabled by operator: exit without restarting training."
exit 0

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

PATTERN="happo-st1v1-happo_st1v1_8M_final"
STATE_FILE="train_logs/st1v1_guard_state.env"
LOCK_DIR="train_logs/.st1v1_guard_lock"
CHECK_INTERVAL_S="${GUARD_CHECK_INTERVAL_S:-60}"
DEFAULT_THREADS="${GUARD_DEFAULT_THREADS:-4}"
FALLBACK_THREADS="${GUARD_FALLBACK_THREADS:-2}"
RECV_TIMEOUT_S="${HARL_SUBPROC_RECV_TIMEOUT_S:-300}"

mkdir -p train_logs

if ! mkdir "$LOCK_DIR" 2>/dev/null; then
  echo "[GUARD] lock exists: another guard is already running: $LOCK_DIR"
  exit 1
fi

cleanup() {
  rmdir "$LOCK_DIR" 2>/dev/null || true
}
trap cleanup EXIT

if [[ -f "$STATE_FILE" ]]; then
  # shellcheck source=/dev/null
  source "$STATE_FILE"
fi

CURRENT_THREADS="${CURRENT_THREADS:-$DEFAULT_THREADS}"

persist_state() {
  cat > "$STATE_FILE" <<EOF
CURRENT_THREADS=$CURRENT_THREADS
LAST_DECISION=$1
LAST_TS=$(date '+%Y-%m-%d %H:%M:%S')
EOF
}

log() {
  echo "[GUARD][$(date '+%Y-%m-%d %H:%M:%S')] $*"
}

latest_log() {
  ls -1t train_logs/happo_st1v1_8M_final_*.log 2>/dev/null | head -n 1 || true
}

has_dead_worker_signature() {
  local lf
  lf="$(latest_log)"
  [[ -n "$lf" ]] || return 1
  tail -n 220 "$lf" | grep -Eq 'dead_workers=\[[^]]*[0-9]|step_wait timed out waiting for worker'
}

stop_training_force() {
  pkill -TERM -f "$PATTERN" || true
  pkill -KILL -f "$PATTERN" || true
}

restart_training() {
  local reason="$1"
  log "restart begin: reason=$reason threads=$CURRENT_THREADS timeout=${RECV_TIMEOUT_S}s"
  stop_training_force
  HARL_SUBPROC_RECV_TIMEOUT_S="$RECV_TIMEOUT_S" HARL_N_ROLLOUT_THREADS="$CURRENT_THREADS" \
    bash scripts/start_st1v1_8m_single.sh
  persist_state "$reason"
  log "restart done"
}

log "guard started: interval=${CHECK_INTERVAL_S}s default_threads=$DEFAULT_THREADS fallback_threads=$FALLBACK_THREADS current_threads=$CURRENT_THREADS"
persist_state "startup"

while true; do
  out="$(bash scripts/check_st1v1_8m_liveness.sh 2>&1 || true)"
  status="$(printf '%s\n' "$out" | awk -F= '/^LIVENESS=/{print $2}' | tail -n 1)"

  case "$status" in
    RUNNING_OR_IDLE)
      # Auto-fallback when the run dies with dead_workers and process already disappeared.
      :
      ;;
    STOPPED)
      if has_dead_worker_signature; then
        if [[ "$CURRENT_THREADS" -gt "$FALLBACK_THREADS" ]]; then
          CURRENT_THREADS="$FALLBACK_THREADS"
          log "dead worker signature found; downgrade rollout threads to $CURRENT_THREADS"
        fi
        restart_training "stopped_after_dead_worker"
      else
        restart_training "stopped"
      fi
      ;;
    LIKELY_HUNG)
      if has_dead_worker_signature && [[ "$CURRENT_THREADS" -gt "$FALLBACK_THREADS" ]]; then
        CURRENT_THREADS="$FALLBACK_THREADS"
        log "hung + dead worker signature; downgrade rollout threads to $CURRENT_THREADS"
      fi
      restart_training "likely_hung"
      ;;
    *)
      log "unexpected liveness output; keep watching"
      ;;
  esac

  sleep "$CHECK_INTERVAL_S"
done

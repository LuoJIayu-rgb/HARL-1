#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

PATTERN="happo-st1v1-happo_st1v1_8M_final"
mapfile -t PIDS < <(pgrep -f "$PATTERN" || true)

if [ "${#PIDS[@]}" -eq 0 ]; then
  echo "LIVENESS=STOPPED"
  exit 0
fi

PID_CSV="$(IFS=,; echo "${PIDS[*]}")"
LOG_FILE="$(ls -1t train_logs/happo_st1v1_8M_final_*.log 2>/dev/null | head -n 1 || true)"
EVENT_ROOT="results/st1v1/uav_st1v1/happo/happo_st1v1_8M_final"

NOW_EPOCH="$(date +%s)"
NOW_HUMAN="$(date '+%Y-%m-%d %H:%M:%S')"

echo "NOW=$NOW_HUMAN"
echo "PIDS=${PIDS[*]}"

echo "PROC_SNAPSHOT_BEGIN"
ps -p "$PID_CSV" -o pid=,ppid=,stat=,%cpu=,etime=,cmd=
echo "PROC_SNAPSHOT_END"

CPU_SUM="$(ps -p "$PID_CSV" -o %cpu= | awk '{s+=$1} END{printf "%.1f", s+0}')"
echo "INSTANT_CPU_SUM=$CPU_SUM"

if [ -n "$LOG_FILE" ]; then
  LOG_EPOCH="$(stat -c '%Y' "$LOG_FILE")"
  LOG_AGE_MIN=$(((NOW_EPOCH - LOG_EPOCH) / 60))
  LAST_UPDATE="$(grep -oE 'updates [0-9]+/5000' "$LOG_FILE" | tail -n 1 || true)"
  echo "LATEST_LOG=$LOG_FILE"
  echo "LOG_AGE_MIN=$LOG_AGE_MIN"
  echo "LAST_UPDATE=${LAST_UPDATE:-N/A}"
else
  LOG_AGE_MIN=9999
  echo "LATEST_LOG=N/A"
  echo "LOG_AGE_MIN=$LOG_AGE_MIN"
  echo "LAST_UPDATE=N/A"
fi

LATEST_EVENT_LINE="$(find "$EVENT_ROOT" -type f -name 'events.out.tfevents*' -printf '%T@ %p\n' 2>/dev/null | sort -n | tail -n 1 || true)"
if [ -n "$LATEST_EVENT_LINE" ]; then
  EVENT_EPOCH_RAW="$(echo "$LATEST_EVENT_LINE" | awk '{print $1}')"
  EVENT_EPOCH="${EVENT_EPOCH_RAW%.*}"
  EVENT_PATH="$(echo "$LATEST_EVENT_LINE" | cut -d' ' -f2-)"
  EVENT_AGE_MIN=$(((NOW_EPOCH - EVENT_EPOCH) / 60))
  EVENT_HUMAN="$(date -d "@$EVENT_EPOCH" '+%Y-%m-%d %H:%M:%S')"
  echo "LAST_EVENT_TIME=$EVENT_HUMAN"
  echo "EVENT_AGE_MIN=$EVENT_AGE_MIN"
  echo "LAST_EVENT_FILE=$EVENT_PATH"
else
  EVENT_AGE_MIN=9999
  echo "LAST_EVENT_TIME=N/A"
  echo "EVENT_AGE_MIN=$EVENT_AGE_MIN"
  echo "LAST_EVENT_FILE=N/A"
fi

if [ "$LOG_AGE_MIN" -ge 15 ] && [ "$EVENT_AGE_MIN" -ge 15 ]; then
  echo "LIVENESS=LIKELY_HUNG"
  exit 2
fi

echo "LIVENESS=RUNNING_OR_IDLE"
exit 0

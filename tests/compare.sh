#!/usr/bin/env bash
set -euo pipefail

SIZE="${1:-3}"
PUZZLE_FILE="${2:-puzzle.txt}"
attempt=0

while true; do
  attempt=$((attempt + 1))
  python -m npuzzle-gen "$SIZE" > "$PUZZLE_FILE"

  astar_out=$(python -m main -i "$PUZZLE_FILE" 2>&1) || continue
  greedy_out=$(python -m bonus_greedy -i "$PUZZLE_FILE" 2>&1) || continue

  if [ "$astar_out" = "$greedy_out" ]; then
    echo "試行 $attempt 回目: 同じ出力"
  else
    echo "試行 $attempt 回目: 異なる出力を発見 ($PUZZLE_FILE)"
    echo "=== 盤面 ==="
    cat "$PUZZLE_FILE"
    echo "=== 差分 (astar vs greedy) ==="
    diff -u <(printf '%s\n' "$astar_out") <(printf '%s\n' "$greedy_out") || true
    break
  fi
done
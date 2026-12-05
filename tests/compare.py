from __future__ import annotations

import contextlib
import io
import itertools
from typing import Any

from srcs.astar import AStar, Greedy
from srcs.generate_snail_goal import generate_snail_goal
from srcs.heuristics.registry import HEURISTICS


def resolve_heuristic(heuristic_name: str) -> Any:
    """HEURISTICS 辞書から指定名に合うヒューリスティッククラスを取得する。"""
    if heuristic_name in HEURISTICS:
        return HEURISTICS[heuristic_name]

    lower_map = {str(k).lower(): v for k, v in HEURISTICS.items()}
    if heuristic_name.lower() in lower_map:
        return lower_map[heuristic_name.lower()]

    for key, val in HEURISTICS.items():
        if heuristic_name.lower() in str(key).lower():
            return val

    raise KeyError(
        f"Heuristic '{heuristic_name}' not found in HEURISTICS. "
        f"Available keys: {list(HEURISTICS.keys())}"
    )


def extract_snapshot(solver: Any, run_result: Any) -> dict[str, Any]:
    """solver の実行結果と主な指標を取り出す。"""
    moves_count: int | None = None
    if hasattr(solver, "g_score") and hasattr(solver, "goal"):
        moves_count = solver.g_score.get(solver.goal)

    total_selected: int | None = None
    if hasattr(solver, "open_set") and hasattr(solver.open_set, "get_total_states_selected"):
        total_selected = solver.open_set.get_total_states_selected()

    path: tuple[Any, ...] | None = None
    if hasattr(solver, "_reconstruct_solvable_path") and moves_count is not None:
        try:
            path = tuple(solver._reconstruct_solvable_path())
        except Exception:
            path = None

    return {
        "return_value": tuple(run_result) if isinstance(run_result, list) else run_result,
        "moves": moves_count,
        "total_states_selected": total_selected,
        "maximum_states": getattr(solver, "maximum_states", None),
        "path": path,
        "g_weight": getattr(solver, "g_weight", None),
        "h_weight": getattr(solver, "h_weight", None),
    }


def run_single(
    start: tuple[int, ...],
    goal: tuple[int, ...],
    heuristic_cls: Any,
    size: int,
) -> tuple[str, dict[str, Any] | None, dict[str, Any] | None, str | None]:
    """1盤面で AStar と Greedy を実行する。

    status:
      - "ok"         : 両方正常完了
      - "unsolvable" : 解けない盤面と判定された
      - "error"      : 例外が発生した
    """
    astar = AStar(start=start, goal=goal, heuristic=heuristic_cls(), size=size)
    greedy = Greedy(start=start, goal=goal, heuristic=heuristic_cls(), size=size)
    greedy._configure_weights()

    if hasattr(astar, "_is_solvable") and not astar._is_solvable():
        return "unsolvable", None, None, None

    stdout_buf = io.StringIO()
    try:
        with contextlib.redirect_stdout(stdout_buf):
            astar_res = astar.run()
            greedy_res = greedy.run()
    except SystemExit:
        return "unsolvable", None, None, None
    except Exception as exc:
        return "error", None, None, f"{type(exc).__name__}: {exc}"

    output_text = stdout_buf.getvalue().lower()
    if "not solvable" in output_text:
        return "unsolvable", None, None, None

    astar_snap = extract_snapshot(astar, astar_res)
    greedy_snap = extract_snapshot(greedy, greedy_res)
    return "ok", astar_snap, greedy_snap, None


def format_compact_snapshot(snap: dict[str, Any]) -> str:
    """差分表示用に主要指標をまとめる。"""
    path = snap.get("path")
    path_len = len(path) if path is not None else None
    return (
        f"moves={snap.get('moves')}, "
        f"time={snap.get('total_states_selected')}, "
        f"size={snap.get('maximum_states')}, "
        f"path_len={path_len}, "
        f"weights=({snap.get('g_weight')}, {snap.get('h_weight')})"
    )


def compare_all_3x3(
    heuristic_name: str = "manhattan",
    max_diffs_to_print: int = 10,
    limit: int | None = None,
) -> None:
    """3x3 の順列で AStar と Greedy を比較する。"""
    size = 3
    goal = generate_snail_goal(size)
    heuristic_cls = resolve_heuristic(heuristic_name)

    permutations = itertools.permutations(range(size * size))
    if limit is not None:
        permutations = itertools.islice(permutations, limit)

    total = 0
    solved_both = 0
    unsolvable_count = 0
    error_count = 0
    diff_count = 0

    for state in permutations:
        if total % 1000 == 0:
            print("total = ",total)
        total += 1
        status, astar_snap, greedy_snap, err = run_single(state, goal, heuristic_cls, size)

        if status == "unsolvable":
            unsolvable_count += 1
            continue

        if status == "error":
            error_count += 1
            if error_count <= 5:
                print(f"[ERROR #{error_count}] state={state} -> {err}")
            continue

        solved_both += 1

        if astar_snap != greedy_snap:
            diff_count += 1
            if diff_count <= max_diffs_to_print:
                print(f"=== DIFF #{diff_count} (total={total}, solved={solved_both}) ===")
                print(f"start : {state}")
                print(f"AStar : {format_compact_snapshot(astar_snap)}")
                print(f"Greedy: {format_compact_snapshot(greedy_snap)}")

    print("-" * 50)
    print(f"チェック数          : {total}")
    print(f"両方とも完走した数  : {solved_both}")
    print(f"解けない盤面数      : {unsolvable_count}")
    print(f"例外発生数          : {error_count}")
    print(f"差が出たパターン数  : {diff_count}")


if __name__ == "__main__":
    # まずは limit=1000 で動作確認し、問題なければ limit=None に変更してください
    compare_all_3x3(heuristic_name="manhattan", max_diffs_to_print=10, limit=1000)
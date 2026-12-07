import argparse
import difflib
import subprocess
import sys


def run_cmd(cmd: list[str], cwd: str | None = None, stdout_file: str | None = None) -> tuple[int, str, str]:
    if stdout_file is not None:
        with open(stdout_file, "w", encoding="utf-8") as f:
            proc = subprocess.run(
                cmd,
                cwd=cwd,
                stdout=f,
                stderr=subprocess.PIPE,
                text=True,
            )
        return proc.returncode, "", proc.stderr

    proc = subprocess.run(
        cmd,
        cwd=cwd,
        capture_output=True,
        text=True,
    )
    return proc.returncode, proc.stdout, proc.stderr


def main() -> int:
    parser = argparse.ArgumentParser(description="Regenerate puzzle and stop on first C++ vs Python diff.")
    parser.add_argument("-n", "--size", type=int, default=3, help="Puzzle size for npuzzle-gen (default: 3)")
    parser.add_argument("-i", "--input", default="puzzle.txt", help="Puzzle file path (default: puzzle.txt)")
    parser.add_argument("-H", "--heuristic", help="Optional heuristic name")
    parser.add_argument("--loops", type=int, default=0, help="Max iterations (0 for infinite until diff/stop)")
    parser.add_argument(
        "--keep-going",
        action="store_true",
        help="Do not stop on diff; continue until loops finish or Ctrl+C",
    )
    parser.add_argument("--cpp-bin", default="cpp/npuzzle", help="Path to C++ binary")
    parser.add_argument("--python-cwd", default=".", help="Working directory for python -m")
    args = parser.parse_args()

    stop_on_diff = not args.keep_going
    extra_args = ["-H", args.heuristic] if args.heuristic else []
    gen_cmd = [sys.executable, "-m", "npuzzle-gen", str(args.size)]
    cpp_cmd = [args.cpp_bin, "-i", args.input, *extra_args]
    py_cmd = [sys.executable, "-m", "main", "-i", args.input, *extra_args]

    diffs_found = 0
    iteration = 0

    try:
        while args.loops == 0 or iteration < args.loops:
            iteration += 1

            gen_rc, _, gen_err = run_cmd(gen_cmd, cwd=args.python_cwd, stdout_file=args.input)
            if gen_rc != 0:
                print(f"[{iteration}] npuzzle-gen failed (rc={gen_rc}): {gen_err.strip()}")
                return 1

            cpp_rc, cpp_out, cpp_err = run_cmd(cpp_cmd, cwd=None)
            py_rc, py_out, py_err = run_cmd(py_cmd, cwd=args.python_cwd)

            same_rc = cpp_rc == py_rc
            same_out = cpp_out == py_out
            same_err = cpp_err == py_err
            is_same = same_rc and same_out and same_err

            if not is_same:
                diffs_found += 1
                print(
                    f"[{iteration}] DIFF -> rc(cpp={cpp_rc}, py={py_rc}) "
                    f"stdout={'SAME' if same_out else 'DIFF'} stderr={'SAME' if same_err else 'DIFF'}"
                )
                if not same_out:
                    print("--- STDOUT DIFF (cpp vs python) ---")
                    sys.stdout.writelines(
                        difflib.unified_diff(
                            cpp_out.splitlines(keepends=True),
                            py_out.splitlines(keepends=True),
                            fromfile="cpp_stdout",
                            tofile="python_stdout",
                        )
                    )
                if not same_err:
                    print("--- STDERR DIFF (cpp vs python) ---")
                    sys.stdout.writelines(
                        difflib.unified_diff(
                            cpp_err.splitlines(keepends=True),
                            py_err.splitlines(keepends=True),
                            fromfile="cpp_stderr",
                            tofile="python_stderr",
                        )
                    )
                if stop_on_diff:
                    with open(args.input, "r", encoding="utf-8") as f:
                        print(f"\n--- Stopped on diff. Saved puzzle ({args.input}) ---")
                        print(f.read(), end="")
                    break
            else:
                print(f"[{iteration}] SAME (rc={cpp_rc})")
    except KeyboardInterrupt:
        print(f"\nStopped at iteration {iteration} (diffs={diffs_found}).")

    print(f"Summary: ran={iteration}, diffs={diffs_found}")
    return 1 if diffs_found > 0 else 0


if __name__ == "__main__":
    raise SystemExit(main())
"""Runs every test: data-structure unit tests, golden scenarios, invariant fuzzing.

usage: python tests/run_tests.py   (after build.ps1)
"""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE = ROOT / "build" / ("enroll.exe" if sys.platform == "win32" else "enroll")
DS = ROOT / "build" / ("ds_tests.exe" if sys.platform == "win32" else "ds_tests")
sys.stdout.reconfigure(encoding="utf-8")


def run(args):
    return subprocess.run(args, capture_output=True, text=True, encoding="utf-8")


def main() -> int:
    failed = 0
    print("== data structures ==")
    r = run([str(DS)])
    print(r.stdout.strip())
    failed += r.returncode != 0

    print("\n== golden scenarios ==")
    with tempfile.TemporaryDirectory() as tmp:
        for case in sorted((ROOT / "tests" / "cases").glob("*.txt")):
            out = Path(tmp) / (case.stem + ".out")
            r = run([str(EXE), str(case), "-m", "silent", "--check", "-o", str(out)])
            expected = (ROOT / "tests" / "expected" / (case.stem + ".log")).read_text(encoding="utf-8").strip().splitlines()
            got = out.read_text(encoding="utf-8").split("\n\n")[0].strip().splitlines() if out.exists() else []
            ok = r.returncode == 0 and got == expected
            print(f"{'PASS' if ok else 'FAIL'}  {case.stem}  ({len(got)} log lines)")
            if not ok:
                failed += 1
                print(r.stderr)
                for i in range(max(len(got), len(expected))):
                    g = got[i] if i < len(got) else "<missing>"
                    e = expected[i] if i < len(expected) else "<missing>"
                    if g != e:
                        print(f"   line {i + 1}: expected '{e}'  got '{g}'")

        print("\n== invariant fuzzing (random inputs, --check after every event) ==")
        fuzz_fail = 0
        seeds = range(1, 61)
        for seed in seeds:
            inp = Path(tmp) / f"fuzz{seed}.txt"
            size = ["--students", "60", "--sections", "20", "--events", "600"] if seed % 3 == 0 else []
            subprocess.run([sys.executable, str(ROOT / "tests" / "gen_random.py"), str(seed), str(inp), *size], check=True)
            r = run([str(EXE), str(inp), "-m", "silent", "--check", "-o", str(Path(tmp) / "fuzz.out")])
            if r.returncode != 0:
                fuzz_fail += 1
                print(f"FAIL  seed {seed}: {r.stderr.strip()}")
        print(f"{'PASS' if fuzz_fail == 0 else 'FAIL'}  {len(seeds) - fuzz_fail}/{len(seeds)} random runs kept every invariant")
        failed += fuzz_fail

        # WebAssembly build (web portal) must match the native engine exactly.
        node_mod = ROOT / "build" / "enroll_node.mjs"
        if node_mod.exists() and shutil.which("node"):
            extra = [str(Path(tmp) / f"fuzz{seed}.txt") for seed in range(1, 21)]
            r = run(["node", str(ROOT / "tests" / "wasm_parity.mjs"), *extra])
            last = r.stdout.strip().splitlines()[-1] if r.stdout.strip() else r.stderr.strip()
            print(f"{'PASS' if r.returncode == 0 else 'FAIL'}  {last}")
            failed += r.returncode != 0
        else:
            print("SKIP  WebAssembly parity (run build_wasm.bat first)")

    print("\nALL TESTS PASSED" if failed == 0 else f"\n{failed} FAILURE(S)")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

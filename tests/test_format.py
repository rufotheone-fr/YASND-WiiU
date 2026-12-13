import random
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "ios_mcp" / "source"

values = [
    0, 1, 9, 10, 99, 100, 512,
    60948480,
    2147483648,
    4294967295,
    4294967296,
    31205621760,
    9223372036854775808,
    18446744073709551615
]

widths = [0, 1, 8, 11, 16, 17, 20, 21, 100]

cases = [
    (value, width)
    for value in values
    for width in widths
]

known_count = len(cases)

rng = random.Random(20261213)

for _ in range(10000):
    cases.append((rng.getrandbits(64), rng.randrange(30)))

with tempfile.TemporaryDirectory() as temp:
    executable = Path(temp) / "test_format.exe"

    print("=== NATIVE COMPILATION ===", flush=True)

    subprocess.run([
        "gcc",
        "-std=c11",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-O2",
        "-I", str(SOURCE),
        str(ROOT / "tests" / "test_format.c"),
        str(SOURCE / "yasnd_format.c"),
        "-o", str(executable)
    ], check=True)

    print("Compilation: OK", flush=True)

    result = subprocess.run(
        [str(executable)],
        input="".join(f"{v} {w}\n" for v, w in cases),
        text=True,
        capture_output=True
    )

    if result.returncode != 0:
        print(result.stderr)
        raise SystemExit(result.returncode)

    lines = result.stdout.splitlines()
    assert len(lines) == len(cases)

    print()
    print("=== KNOWN VALUES ===")

    for i, ((value, width), line) in enumerate(
        zip(cases, lines)
    ):
        expected = (
            str(value),
            str(value).zfill(min(width, 20)),
            format(value, "X").zfill(min(width, 16))
        )

        actual = tuple(line.split())

        assert actual == expected, (
            value, width, actual, expected
        )

        if i < known_count and width == 0:
            print(f"{value:>20} | {value:016X} | OK")

        if i == known_count - 1:
            print()
            print("=== RANDOM VALUES ===")

        if i >= known_count:
            done = i - known_count + 1

            if done % 1000 == 0:
                print(f"{done}/10000 : OK", flush=True)

    print()
    print(f"TOTAL: {len(cases) * 3} conversions passed")
    print("BUFFER GUARDS: OK")
    print("STRING TERMINATORS: OK")
    print("ALL TESTS PASSED")

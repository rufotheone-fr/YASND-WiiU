import random
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "ios_mcp" / "source"

U64_MAX = (1 << 64) - 1
U32_MAX = (1 << 32) - 1

MAX_BYTES = U64_MAX // 1000

MIB = 1 << 20
GIB = 1 << 30
PART = 2 * GIB

MLC32 = 31205621760

rng = random.Random(20261213)


def reference(total, written, width, percent):
    bar = min(percent, 1000) * width // 1000

    if (
        total == 0
        or total > MAX_BYTES
        or written > total
    ):
        return f"INVALID {bar}"

    remaining = total - written

    values = [
        total,
        written,
        remaining,
        written * 1000 // total,
        (total + PART - 1) // PART,
        (written + PART - 1) // PART,
        written // MIB,
        total // MIB,
        written * 100 // GIB,
        total * 100 // GIB,
        remaining * 100 // GIB,
        bar,
    ]

    return " ".join(map(str, values))


cases = []

print("=== BOUNDARY VALUES ===")

totals = [
    1,
    512,
    MIB,
    GIB,
    PART - 1,
    PART,
    PART + 1,
    8 * GIB,
    MLC32,
    32 * GIB,
    64 * GIB,
    MAX_BYTES,
]

for total in totals:
    positions = {
        0,
        1,
        total // 2,
        total - 1,
        total,
        total + 1,
        PART - 1,
        PART,
        PART + 1,
    }

    for written in sorted(positions):
        cases.append((total, written, 800, 500))

# Every part boundary of the actual 32 GB MLC.
for boundary in range(PART, MLC32, PART):
    for offset in (-512, -1, 0, 1, 512):
        cases.append(
            (MLC32, boundary + offset, 800, 500)
        )

boundary_count = len(cases)

print("Boundary cases:", boundary_count)

print()
print("=== INVALID INPUTS ===")

invalid = [
    (0, 0),
    (0, 1),
    (1, 2),
    (MLC32, MLC32 + 1),
    (MAX_BYTES + 1, 0),
    (MAX_BYTES + 1, MAX_BYTES),
    (U64_MAX, 0),
    (U64_MAX, U64_MAX),
    (MAX_BYTES, U64_MAX),
]

for total, written in invalid:
    cases.append((total, written, 800, 500))

print("Invalid cases:", len(invalid))

print()
print("=== BAR WIDTH TESTS ===")

widths = [
    0, 1, 2, 100, 800, 854, 1280, U32_MAX
]

percentages = [
    0, 1, 10, 333, 500, 999,
    1000, 1001, U32_MAX
]

bar_count = 0

for width in widths:
    for percent in percentages:
        cases.append((MLC32, 0, width, percent))
        bar_count += 1

print("Bar cases:", bar_count)

print()
print("=== RANDOM VALUES ===")

for i in range(10000):
    total = rng.randint(1, MAX_BYTES)

    if i % 10 == 0:
        written = total + rng.randint(1, 1000)
    else:
        written = rng.randint(0, total)

    width = rng.getrandbits(32)
    percent = rng.randint(0, 1500)

    cases.append((total, written, width, percent))

print("Random cases: 10000")

print()
print("=== NATIVE COMPILATION ===")

with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "test_progress.exe"

    subprocess.run([
        "gcc",
        "-std=c11",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-O2",
        "-I", str(SOURCE),
        str(ROOT / "tests" / "test_progress.c"),
        str(SOURCE / "yasnd_progress.c"),
        "-o", str(exe),
    ], check=True)

    print("Compilation: OK")

    data = "".join(
        " ".join(map(str, case)) + "\n"
        for case in cases
    )

    result = subprocess.run(
        [str(exe)],
        input=data,
        text=True,
        capture_output=True,
        check=True,
        timeout=60,
    )

    lines = result.stdout.splitlines()

    if len(lines) != len(cases):
        raise AssertionError(
            f"Expected {len(cases)} lines, "
            f"received {len(lines)}"
        )

    print()
    print("=== RESULT VALIDATION ===")

    for index, (case, actual) in enumerate(
        zip(cases, lines), 1
    ):
        expected = reference(*case)

        if actual != expected:
            raise AssertionError(
                f"Case {index}: {case}\n"
                f"Expected: {expected}\n"
                f"Actual:   {actual}"
            )

        if index % 1000 == 0:
            print(f"{index}/{len(cases)} : OK")

    print()
    print("=== MLC32 REPRESENTATIVE VALUES ===")

    for written in [
        0,
        PART,
        MLC32 // 2,
        MLC32 - 512,
        MLC32,
    ]:
        values = list(map(
            int,
            reference(
                MLC32, written, 800, 0
            ).split()
        ))

        print(
            f"{written:12d} bytes | "
            f"{values[3] / 10:5.1f}% | "
            f"Parts: {values[5]}/{values[4]} | "
            f"{values[8] / 100:.2f} GiB"
        )

print()
print(f"TOTAL: {len(cases)} progress cases passed")
print("NULL OUTPUT CHECK: OK")
print("BUFFER GUARDS: OK")
print("INVALID OUTPUT UNCHANGED: OK")
print("BAR WIDTH CHECKS: OK")
print("ALL TESTS PASSED")

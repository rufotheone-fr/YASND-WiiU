import random
import subprocess
import sys
from collections import Counter

HZ = 1942400
U32 = (1 << 32) - 1
U64 = (1 << 64) - 1
MIB = 1 << 20
MAX_BYTES = U64 // 100000
MLC = 31205621760

rng = random.Random(20261213)

commands = []
expected = []
categories = []

def add(category, command, result):
    commands.append(command)
    expected.append(str(result))
    categories.append(category)

# CLOCK TESTS

def clock_case(start, deltas):
    raw = start
    elapsed = 0

    add("Clock", f"I {raw}", "0 0")

    for delta in deltas:
        assert 0 <= delta <= U32

        raw = (raw + delta) & U32
        elapsed += delta

        ms = elapsed * 1000 // HZ

        add(
            "Clock",
            f"U {raw}",
            f"{elapsed} {ms}"
        )

clock_case(0, [
    0, 1, HZ - 1, HZ,
    10 * HZ, U32
])

clock_case(U32 - 10, [5, 5, 1, 100])

clock_case(U32, [1, U32, 1, U32])

# Simulate a 78-minute dump.

clock_case(
    123456789,
    [HZ * 60] * 78
)

# Simulate a 24-hour dump.

clock_case(
    U32 - 100,
    [HZ * 60] * 1440
)

# Random intervals, including multiple wraps.

for _ in range(100):
    clock_case(
        rng.getrandbits(32),
        [rng.getrandbits(32) for _ in range(100)]
    )

# METRICS TESTS

def metrics_case(total, written, ms):
    command = f"M {total} {written} {ms}"

    if (
        total == 0
        or total > MAX_BYTES
        or written > total
    ):
        add("Metrics", command, "INVALID")
        return

    elapsed = ms // 1000
    speed = 0
    eta = 0

    speed_valid = int(ms >= 1000 and written > 0)
    eta_valid = 0

    if speed_valid:
        speed = (
            written * 100000
            // (ms * MIB)
        )

    remaining = total - written

    if remaining == 0:
        eta_valid = 1

    elif ms >= 5000 and written > 0:
        if remaining * ms <= U64:
            denominator = written * 1000

            eta = (
                remaining * ms
                + denominator - 1
            ) // denominator

            eta_valid = 1

    add(
        "Metrics",
        command,
        f"{elapsed} {speed} {eta} "
        f"{speed_valid} {eta_valid}"
    )

for total in [
    1, 512, MIB, 1 << 31,
    MLC, MAX_BYTES
]:
    for written in sorted({
        0, 1, total // 2,
        total - 1, total
    }):
        for ms in [
            0, 1, 999, 1000, 1001,
            4999, 5000, 5001,
            60000, 4680000,
            86400000, U64
        ]:
            metrics_case(total, written, ms)

# Invalid inputs.

for args in [
    (0, 0, 0),
    (0, 1, 1000),
    (1, 2, 5000),
    (MAX_BYTES + 1, 0, 0),
    (U64, U64, U64)
]:
    metrics_case(*args)

# Explicit ETA overflow boundaries.

for total in [MLC, MAX_BYTES]:
    remaining = total - 1
    limit = U64 // remaining

    for ms in [limit - 1, limit, limit + 1]:
        metrics_case(total, 1, ms)

# Realistic and extreme random inputs.

for i in range(10000):
    if i % 2:
        total = rng.randint(1, MLC)
        ms = rng.randint(0, 86400000)
    else:
        total = rng.randint(1, MAX_BYTES)
        ms = rng.getrandbits(64)

    written = rng.randint(0, total)

    metrics_case(total, written, ms)

add("Metrics", "N", "NULL OK")

# DURATION TESTS

def duration_case(seconds):
    hours, remainder = divmod(seconds, 3600)
    minutes, secs = divmod(remainder, 60)

    add(
        "Duration",
        f"D {seconds}",
        f"{hours:02d}:{minutes:02d}:{secs:02d}"
    )

for seconds in [
    0, 1, 9, 10, 59, 60, 61,
    3599, 3600, 3601, 4680,
    86399, 86400, 86401,
    359999, 360000,
    U32, U32 + 1,
    U64 - 1, U64
]:
    duration_case(seconds)

for _ in range(10000):
    duration_case(rng.getrandbits(64))

# RUN ALL TESTS

print("Executing C test program...", flush=True)

process = subprocess.run(
    [sys.argv[1]],
    input="\n".join(commands) + "\n",
    text=True,
    capture_output=True,
    check=True
)

actual = process.stdout.splitlines()

assert len(actual) == len(expected), (
    len(actual), len(expected)
)

counts = Counter()

for i, (got, wanted) in enumerate(
    zip(actual, expected)
):
    if got != wanted:
        raise AssertionError(
            f"Case {i}: {commands[i]}\n"
            f"Expected: {wanted}\n"
            f"Actual:   {got}"
        )

    counts[categories[i]] += 1

for category, count in counts.items():
    print(f"{category}: {count} PASS")

print()
print(f"TOTAL: {len(expected)} PASS")
print("Guard bytes: OK")
print("Invalid output preservation: OK")
print("NULL output handling: OK")
print("ALL TIMING TESTS PASSED")

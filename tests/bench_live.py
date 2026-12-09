"""Exercise the normal native commands on a full reel and a filled register."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import random
import subprocess
import tempfile
import time

from term import PROGRAM, edition

LENGTH = 262144
ROWS = 1600
SPOT = 131072


def reel_data():
    generator = random.Random(1989)
    return bytes(generator.randrange(128) for _ in range(LENGTH))


def write_desk(path, calls):
    generator = random.Random(1921)
    with path.open("w", encoding="ascii") as stream:
        for row in range(calls):
            step = row % 48 + 1
            lo = generator.randrange(65536)
            hi = LENGTH - generator.randrange(65536)
            stream.write(f"sample {step} {lo} {hi} d{row}\n")
        for row in range(ROWS):
            lo = 2 * row
            hi = LENGTH - 3 * row
            stream.write(f"sample 2 {lo} {hi} near{row}\n")
            stream.write(f"sample 2 {lo + 1} {hi} reserve{row}\n")


def measure(program, root, entry, source, name, meter, gnu_time):
    target = root / f"{name}.out"
    rss_file = root / f"{name}.rss"
    command = [program, entry, "source.reel"]
    if meter is not None:
        command = [meter, rss_file, *command]
    elif gnu_time is not None:
        command = [gnu_time, "-f", "%M", "-o", rss_file, *command]
    with source.open("rb") as requests, target.open("wb") as replies:
        start = time.monotonic()
        with subprocess.Popen(command, cwd=root, stdin=requests, stdout=replies) as child:
            _, status, usage = os.wait4(child.pid, 0)
            child.returncode = os.waitstatus_to_exitcode(status)
            elapsed = time.monotonic() - start
            if child.returncode != 0:
                raise RuntimeError(f"{entry} exited with code {child.returncode}")
    peak_rss = int(rss_file.read_text()) if meter is not None or gnu_time is not None else usage.ru_maxrss
    return target, {"elapsed_s": elapsed, "peak_rss_kib": peak_rss, "bytes": target.stat().st_size}


def expected_paper(data, serial, bounds, name, step):
    lo, hi = bounds
    coordinates = range(lo, hi, step)
    codes = (data[i] for i in coordinates)
    ink = 0
    witness = 0
    for location, code in zip(coordinates, codes):
        ink += code
        witness += (location + 1) * code
    prefix = "R1" if step == 1 else "R2"
    text = f"{prefix}:{serial}:{lo}:{hi}:{name}:{ink}:{witness}:0"
    return text if step == 1 else f"{text}:{step}"


def issued(data, path, requests, calls):
    serial = edition(data)
    completed = path.read_text(encoding="ascii").splitlines()
    if len(completed) != calls + 2 * ROWS:
        raise ValueError(f"unexpected desk count {len(completed)}")
    inputs = requests.read_text(encoding="ascii").splitlines()
    examples = set(range(0, calls, max(1, calls // 32)))
    for line, output in enumerate(completed):
        if not output.startswith("receipt ready "):
            raise ValueError(f"unexpected desk reply on {line + 1}: {output}")
        if line in examples or line in (calls, calls + 1, len(completed) - 1):
            _, step, lo, hi, name = inputs[line].split()
            expected = expected_paper(data, serial, (int(lo), int(hi)), name, int(step))
            if output.split()[-1] != expected:
                raise ValueError(f"incorrect proof for {name}")
    return [reply.split()[-1] for reply in completed[calls:]]


def write_counter(root, sheets):
    inbound = root / "handoff.in"
    with inbound.open("w", encoding="ascii") as stream:
        stream.write(f"check before {sheets[0]}\n")
        for i in range(63):
            stream.write(f"hold {i * 2 + 1} {i * 2 + 2}\n")
        stream.write(f"hold {SPOT} {SPOT+1}\n")
        for row in range(ROWS):
            stream.write(f"take item{row:04} first {sheets[2*row]} {sheets[2*row+1]}\n")
        stream.write(f"check sampled-primary {sheets[0]}\n")
        stream.write(f"check selected-reserve {sheets[-1]}\n")
        stream.write("archive trip\n")
    return inbound


def write_reopen(root):
    inbound = root / "reopen.in"
    with inbound.open("w", encoding="ascii") as stream:
        stream.write("restore trip\nhistory before\n")
        for row in range(ROWS - 1, -1, -1):
            stream.write(f"history item{row:04}\n")
        stream.write("history sampled-primary\nhistory selected-reserve\n")
    return inbound


def compare_counter(check, cold, sheets, require):
    received = check.read_text(encoding="ascii").splitlines()
    restored = cold.read_text(encoding="ascii").splitlines()
    before = f"check before accepted 0 {sheets[0]}"
    accepted = held = selected = 0
    if received[0] != before or restored[1] != before:
        raise ValueError("a filed earlier decision has changed")
    if received[-1] != f"archive 64 {ROWS+3} trip" or restored[0] != f"restore 64 {ROWS+3} trip":
        raise ValueError("handoff register count differs")
    for row in range(ROWS):
        index = 65 + row
        result = received[index]
        if restored[2 + ROWS - row - 1] != result:
            raise ValueError(f"the filed result for {row} has changed")
        record, label, state, count, proof = result.split()
        if (record, label, count) != ("check", f"item{row:04}", "64") or state not in ("accepted", "held"):
            raise ValueError(f"wrong check response for {row}: {result}")
        primary, backup = sheets[2*row:2*row+2]
        if proof not in (primary, backup):
            raise ValueError(f"foreign paper selected for {row}")
        accepts = state == "accepted"
        allowed = row >= 63
        correct = (accepts and proof == backup) if allowed else (not accepts and proof == primary)
        accepted += accepts
        held += not accepts
        selected += accepts and proof == backup
        if require and not correct:
            raise ValueError(f"current holds were not reflected in {result}")
    if restored[-2:] != received[-3:-1]:
        raise ValueError("standalone check rows changed during reload")
    if require:
        if received[-3] != f"check sampled-primary held 64 {sheets[0]}":
            raise ValueError("sampled primary touches the late restriction")
        if received[-2] != f"check selected-reserve accepted 64 {sheets[-1]}":
            raise ValueError("the last reserve shares the range and skips its restricted cell")
    return {"accepted": accepted, "held": held, "used_backup": selected}


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def run(program, work, calls, require, meter, gnu_time):
    data = reel_data()
    (work / "source.reel").write_bytes(data)
    desk_input = work / "desk.in"
    write_desk(desk_input, calls)
    desk_out, desk = measure(program, work, "desk", desk_input, "desk", meter, gnu_time)
    papers = issued(data, desk_out, desk_input, calls)
    check_out, check = measure(program, work, "check", write_counter(work, papers), "handoff", meter, gnu_time)
    cold_out, cold = measure(program, work, "check", write_reopen(work), "reopen", meter, gnu_time)
    result = compare_counter(check_out, cold_out, papers, require)
    result.update({
        "desk_requests": calls + 2 * ROWS,
        "desk": desk,
        "check": check,
        "cold": cold,
        "total_s": desk["elapsed_s"] + check["elapsed_s"] + cold["elapsed_s"],
        "peak_rss_kib": max(desk["peak_rss_kib"], check["peak_rss_kib"], cold["peak_rss_kib"]),
        "desk_sha256": digest(desk_out), "check_sha256": digest(check_out), "cold_sha256": digest(cold_out),
        "archive_sha256": digest(work / "trip"),
    })
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, default=PROGRAM)
    parser.add_argument("--calls", type=int, default=48000)
    parser.add_argument("--keep", type=Path)
    meters = parser.add_mutually_exclusive_group()
    meters.add_argument("--meter", type=Path)
    meters.add_argument("--gnu-time", type=Path, help="path to GNU time for exact native RSS")
    parser.add_argument("--require-current-holds", action="store_true")
    args = parser.parse_args()
    if args.calls < 1:
        parser.error("--calls must be positive")
    program = args.exe.resolve()
    meter = args.meter.resolve() if args.meter is not None else None
    gnu_time = args.gnu_time.resolve() if args.gnu_time is not None else None
    if args.keep is None:
        with tempfile.TemporaryDirectory() as location:
            output = run(program, Path(location), args.calls, args.require_current_holds, meter, gnu_time)
    else:
        args.keep.mkdir()
        output = run(program, args.keep, args.calls, args.require_current_holds, meter, gnu_time)
    output["rss_method"] = "native child" if meter or gnu_time else "launcher high-water estimate"
    print(json.dumps(output, indent=2))


if __name__ == "__main__":
    main()

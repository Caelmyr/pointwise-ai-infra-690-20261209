from pathlib import Path
import os
import subprocess
import tempfile
import unittest

BASE = Path(__file__).resolve().parents[1]
PROGRAM = Path(os.environ.get("ROLLRELAY_EXE", BASE / "rollrelay")).resolve()
INVALID = "error invalid command or receipt"
EMPTY = b""


def edition(data):
    value = 14695981039346656037
    for cell in data:
        value = ((value ^ cell) * 1099511628211) & ((1 << 64) - 1)
    return f"{value:016x}"


def paper(data, lo, hi, label, step=1):
    positions = range(lo, hi, step)
    sum_code = sum(data[pos] & 127 for pos in positions)
    weighted = sum((pos + 1) * (data[pos] & 127) for pos in positions)
    restricted = sum(data[pos] >> 7 for pos in positions)
    common = f"{edition(data)}:{lo}:{hi}:{label}:{sum_code}:{weighted}:{restricted}"
    return f"R1:{common}" if step == 1 else f"R2:{common}:{step}"


def verdict(row, accepted, holds, printed):
    status = "accepted" if accepted else "held"
    return f"check {row} {status} {holds} {printed}"


class Terminal(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.data = bytes([3, 4, 137, 12, 15, 52, 0, 54, 23, 127])
        self.reel = self.root / "reel.raw"
        self.reel.write_bytes(self.data)

    def replace(self, data):
        self.data = data
        self.reel.write_bytes(self.data)

    def process(self, entry, text=EMPTY, path=None):
        if isinstance(text, str):
            text = text.encode("ascii")
        return subprocess.run(
            [PROGRAM, entry, self.reel if path is None else path],
            input=text, cwd=self.root, capture_output=True, timeout=10,
        )

    def lines(self, entry, text):
        result = self.process(entry, text)
        self.assertEqual(result.returncode, 0, result.stderr.decode())
        self.assertEqual(result.stderr, EMPTY)
        return result.stdout.decode("ascii").splitlines()

    def desk(self, *requests):
        return self.lines("desk", "\n".join(requests) + "\n")

    def register(self, *requests):
        return self.lines("check", "\n".join(requests) + "\n")

    def emit(self, lo, hi, name, step=1):
        command = f"sample {step} {lo} {hi} {name}"
        (received,) = self.desk(command)
        self.assertTrue(received.startswith("receipt "), received)
        return received.split()[-1]

    def expected(self, lo, hi, name, step=1):
        return paper(self.data, lo, hi, name, step)

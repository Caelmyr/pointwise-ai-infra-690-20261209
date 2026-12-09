import random

from term import INVALID, Terminal


class TestSampling(Terminal):
    def test_neighbor_phases_read_different_original_positions(self):
        left, right = self.desk("sample 2 0 9 even", "sample 2 1 9 odd")
        self.assertEqual(left, "receipt held " + self.expected(0, 9, "even", 2))
        self.assertEqual(right, "receipt ready " + self.expected(1, 9, "odd", 2))

    def test_maximum_step_can_select_one_point(self):
        requests = ("sample 255 3 10 narrow", "sample 255 9 10 edge")
        answers = self.desk(*requests)
        self.assertEqual(answers, [
            "receipt ready " + self.expected(3, 10, "narrow", 255),
            "receipt ready " + self.expected(9, 10, "edge", 255),
        ])

    def test_nonzero_phase_and_short_tail(self):
        self.replace(bytes((i * 19 + 3) % 256 for i in range(513)))
        for lo, hi, step in ((4, 419, 16), (7, 511, 63), (1, 513, 255), (32, 91, 61), (510, 513, 2)):
            with self.subTest(lo=lo, hi=hi, step=step):
                proof = self.emit(lo, hi, "row", step)
                self.assertEqual(proof, self.expected(lo, hi, "row", step))

    def test_unit_step_preserves_legacy_printing(self):
        a, b = self.desk("sample 1 1 4 old", "window 1 4 old")
        self.assertEqual(a, b)
        self.assertTrue(a.startswith("receipt held R1:"))

    def test_step_is_strictly_bounded(self):
        cases = (0, 256, -2, 184467440737095516160)
        self.assertEqual(self.desk(*(f"sample {step} 0 5 t" for step in cases)), [INVALID] * len(cases))

    def test_long_session_matches_independent_selected_cells(self):
        rng = random.Random(1989)
        self.replace(bytes(rng.randrange(256) for _ in range(2119)))
        commands = []
        expected = []
        for index in range(244):
            step = (index % 9) + 1
            lo = rng.randrange(127)
            hi = len(self.data) - rng.randrange(127)
            label = f"t{index}"
            commands.append(f"sample {step} {lo} {hi} {label}")
            state = "held" if any(self.data[i] & 128 for i in range(lo, hi, step)) else "ready"
            expected.append(f"receipt {state} " + self.expected(lo, hi, label, step))
        self.assertEqual(self.desk(*commands), expected)

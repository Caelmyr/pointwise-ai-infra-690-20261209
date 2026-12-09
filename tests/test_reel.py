from term import INVALID, Terminal


class TestReel(Terminal):
    def test_weight_uses_original_position(self):
        a, b = self.desk("window 1 2 x", "window 7 8 y")
        self.assertEqual(a, "receipt ready " + self.expected(1, 2, "x"))
        self.assertEqual(b, "receipt ready " + self.expected(7, 8, "y"))

    def test_zero_is_an_actual_readable_cell(self):
        self.assertEqual(self.desk("window 6 7 quiet"), ["receipt ready " + self.expected(6, 7, "quiet")])
        self.assertTrue(self.expected(6, 7, "quiet").endswith(":0:0:0"))

    def test_high_bit_does_not_add_to_ink(self):
        result = self.desk("window 2 3 blocked")
        self.assertEqual(result, ["receipt held " + self.expected(2, 3, "blocked")])
        self.assertTrue(result[0].endswith(":9:27:1"))

    # TRAP-25: legal bounds are half-open on the last physical cell.
    def test_exclusive_end_does_not_read_next_cell(self):
        self.assertEqual(self.desk("window 0 2 cut"), ["receipt ready " + self.expected(0, 2, "cut")])

    def test_maximum_reel_and_terminal_cell(self):
        self.replace(bytes([127]) * 262144)
        got = self.desk("window 262143 262144 rim", "window 0 262144 all")
        self.assertEqual(got, [
            "receipt ready " + self.expected(262143, 262144, "rim"),
            "receipt ready " + self.expected(0, 262144, "all"),
        ])

    def test_empty_and_excessive_reels_fail_before_commands(self):
        for size in (0, 262145):
            with self.subTest(size=size):
                self.replace(bytes(size))
                result = self.process("desk", "window 0 1 x\n")
                self.assertEqual(result.returncode, 2)
                self.assertEqual(result.stdout, b"")
                self.assertIn(b"original reel", result.stderr)

    def test_rejects_missing_source(self):
        result = self.process("desk", "window 0 1 x\n", self.root / "missing")
        self.assertEqual(result.returncode, 2)
        self.assertEqual(result.stdout, b"")

    def test_invalid_edges_keep_followup_request(self):
        bad = ("window 0 0 invalid", "window 5 3 invalid", "window 0 11 invalid", "window -1 2 invalid")
        actual = self.desk(*bad, "window 9 10 final")
        self.assertEqual(actual[:-1], [INVALID] * len(bad))
        self.assertEqual(actual[-1], "receipt ready " + self.expected(9, 10, "final"))

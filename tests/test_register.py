from term import INVALID, Terminal, verdict


class TestRegister(Terminal):
    # TRAP-53: a real eligible backup can deliver the work.
    def test_originally_held_primary_uses_ready_backup(self):
        primary = self.emit(0, 4, "restricted")
        backup = self.emit(4, 9, "available")
        self.assertEqual(self.register(f"take work first {primary} {backup}", "history work"), [
            verdict("work", True, 0, backup), verdict("work", True, 0, backup),
        ])

    def test_two_held_proofs_leave_a_filed_held_result(self):
        primary = self.emit(0, 3, "left")
        backup = self.emit(2, 8, "right")
        self.assertEqual(self.register(f"take item any {primary} {backup}", "history item"), [
            verdict("item", False, 0, primary), verdict("item", False, 0, primary),
        ])

    def test_validates_both_papers_before_reusing_an_identifier(self):
        primary = self.emit(3, 6, "a")
        backup = self.emit(6, 9, "b")
        actual = self.register(f"take trip first {primary} nonsense", "history trip", f"take trip first {primary} {backup}")
        self.assertEqual(actual, [INVALID, INVALID, verdict("trip", True, 0, primary)])

    # TRAP-42: replay reproduces the original filed decision.
    def test_hold_does_not_change_a_previously_accepted_decision(self):
        proof = self.emit(4, 9, "used")
        issued = verdict("x", True, 0, proof)
        self.assertEqual(self.register(f"check x {proof}", "hold 5 7", f"check x {proof}", "history x"), [
            issued, "hold 1 5 7", issued, issued,
        ])

    def test_changing_policy_order_or_backup_conflicts_on_replay(self):
        a = self.emit(4, 7, "a")
        b = self.emit(7, 9, "b")
        c = self.emit(8, 9, "c")
        original = verdict("near", True, 0, a)
        self.assertEqual(self.register(f"take near first {a} {b}", f"take near any {a} {b}",
                                       f"take near first {b} {a}", f"take near first {a} {c}",
                                       f"check near {a}", f"take near first {a} {b}"),
                         [original, INVALID, INVALID, INVALID, INVALID, original])

    def test_invalid_hold_keeps_count_and_last_valid_interval(self):
        actual = self.register("hold 4 4", "hold 0 20", "hold 9 10", "hold 2 1")
        self.assertEqual(actual, [INVALID, INVALID, "hold 1 9 10", INVALID])

    def test_reaches_hold_limit_and_refuses_later_update(self):
        replies = self.register(*(["hold 0 1"] * 65))
        self.assertEqual(replies[:64], [f"hold {i} 0 1" for i in range(1, 65)])
        self.assertEqual(replies[64], INVALID)

    def test_full_register_still_replays_and_transfers(self):
        proof = self.emit(6, 9, "tray")
        requests = [f"check tag{i:04} {proof}" for i in range(2049)]
        first = verdict("tag0000", True, 0, proof)
        last = verdict("tag2047", True, 0, proof)
        result = self.register(*requests, "history tag2047", requests[0], "archive full")
        self.assertEqual(result[0], first)
        self.assertEqual(result[-6:], [verdict("tag2046", True, 0, proof), last, INVALID, last, first, "archive 0 2048 full"])
        self.assertEqual(self.register("restore full", "history tag2047", "history tag0000", requests[-1]), [
            "restore 0 2048 full", last, first, INVALID,
        ])

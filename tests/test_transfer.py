from term import INVALID, Terminal, verdict


class TestTransfer(Terminal):
    def test_standalone_history_round_trip_keeps_wire_and_verdict(self):
        ready = self.emit(3, 6, "r")
        held = self.emit(2, 3, "h")
        accepted = verdict("r", True, 0, ready)
        declined = verdict("h", False, 1, held)
        actual = self.register(f"check r {ready}", "hold 4 5", f"check h {held}", "archive old")
        self.assertEqual(actual, [accepted, "hold 1 4 5", declined, "archive 1 2 old"])
        self.assertTrue((self.root / "old").read_text().startswith("V1 1 2\n"))
        self.assertEqual(self.register("restore old", "history h", "history r"), ["restore 1 2 old", declined, accepted])

    def test_pair_round_trip_retains_request_and_actual_backup(self):
        main = self.emit(0, 3, "main")
        backup = self.emit(3, 10, "backup")
        command = f"take channel first {main} {backup}"
        result = verdict("channel", True, 0, backup)
        self.assertEqual(self.register(command, "archive next"), [result, "archive 0 1 next"])
        stored = (self.root / "next").read_text()
        self.assertEqual(stored.splitlines(), ["V2 0 1", f"P channel 1 0 first 1 {main} {backup}"])
        self.assertEqual(self.register("restore next", command, f"check channel {backup}", "history channel"), [
            "restore 0 1 next", result, INVALID, result,
        ])

    # TRAP-58: a partial transfer cannot commit a register.
    def test_bad_final_record_is_an_atomic_failure(self):
        proof = self.emit(4, 7, "kept")
        good = self.root / "good"
        damaged = self.root / "bad"
        good.write_text(f"V1 1 1\nH 2 3\nR part 1 0 {proof}\n")
        variations = ("R new 1 18446744073709551616 x\n", f"R part 1 0 {proof}\n", f"R new 1 0 {proof}")
        for tail in variations:
            with self.subTest(tail=tail):
                damaged.write_text(f"V1 1 2\nH 2 3\nR part 1 0 {proof}\n" + tail)
                self.assertEqual(self.register("restore bad", "history part", "restore good", "history part"), [
                    INVALID, INVALID, "restore 1 1 good", verdict("part", True, 0, proof),
                ])

    def test_archive_never_overwrites_a_file(self):
        path = self.root / "occupied"
        path.write_bytes(b"owned by another session\n")
        self.assertEqual(self.register("archive occupied", "archive valid"), [INVALID, "archive 0 0 valid"])
        self.assertEqual(path.read_bytes(), b"owned by another session\n")

    def test_restoring_into_a_nonempty_checker_is_refused(self):
        self.assertEqual(self.register("archive empty"), ["archive 0 0 empty"])
        self.assertEqual(self.register("hold 2 3", "restore empty", "hold 1 2"), [
            "hold 1 2 3", INVALID, "hold 2 1 2",
        ])

    def test_held_and_fallback_decisions_survive_a_cold_reopen(self):
        primary = self.emit(0, 9, "even", 2)
        backup = self.emit(1, 9, "odd", 2)
        rescued = verdict("pair", True, 1, backup)
        blocked = verdict("pair2", False, 2, primary)
        live = self.register(
            "hold 2 3",
            f"take pair any {primary} {backup}",
            "hold 1 2",
            f"take pair2 any {primary} {backup}",
            "archive rulings",
        )
        self.assertEqual(live, [
            "hold 1 2 3", rescued, "hold 2 1 2", blocked, "archive 2 2 rulings",
        ])
        self.assertEqual(self.register("restore rulings", "history pair", "history pair2"), [
            "restore 2 2 rulings", rescued, blocked,
        ])

    def test_corrupt_paired_backup_prevents_loading(self):
        a = self.emit(4, 5, "a")
        b = self.emit(5, 6, "b")
        first = f"P x 1 0 first 0 {a} {b}"
        path = self.root / "bad"
        for row in (first[:-1] + "1", f"P x 0 0 first 1 {a} {b}", first + " EXTRA"):
            with self.subTest(row=row):
                path.write_text("V2 0 1\n" + row + "\n")
                self.assertEqual(self.register("restore bad", "history x"), [INVALID, INVALID])

    def test_transfer_rejects_the_wrong_reel_even_if_cells_are_unread(self):
        proof = self.emit(0, 1, "samecell")
        self.assertEqual(self.register(f"check x {proof}", "archive edition"), [
            verdict("x", True, 0, proof), "archive 0 1 edition",
        ])
        self.replace(self.data + bytes([5]))
        self.assertEqual(self.register("restore edition", "history x"), [INVALID, INVALID])

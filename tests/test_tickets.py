from term import INVALID, Terminal, verdict


class TestTickets(Terminal):
    def test_lend_first_uses_argument_order(self):
        left = self.expected(3, 7, "zebra")
        calls = self.desk("lend first 3 7 zebra 8 10 apple")
        self.assertEqual(calls, [f"receipt ready {left}"])

    def test_lend_any_delivers_an_actual_eligible_paper(self):
        options = {self.expected(3, 7, "zebra"), self.expected(8, 10, "apple")}
        (reply,) = self.desk("lend any 3 7 zebra 8 10 apple")
        chosen = reply.split()[-1]
        self.assertIn(chosen, options)
        self.assertEqual(self.register(f"check actual {chosen}"), [verdict("actual", True, 0, chosen)])

    def test_lend_skips_originally_restricted_offer(self):
        (reply,) = self.desk("lend any 0 3 apple 3 10 zebra")
        self.assertEqual(reply, "receipt ready " + self.expected(3, 10, "zebra"))

    # TRAP-36: any change to the original edition changes paper identity.
    def test_linked_paper_cannot_claim_another_edition(self):
        previous = self.emit(3, 7, "stable")
        self.replace(self.data[:9] + b"\x01")
        current = self.emit(3, 7, "stable")
        self.assertNotEqual(previous, current)
        self.assertEqual(self.register(f"check repeated {previous}", f"check repeated {current}"), [
            INVALID, verdict("repeated", True, 0, current),
        ])

    def test_noncanonical_and_forged_papers_do_not_file(self):
        proof = self.emit(4, 10, "normal", 2)
        parts = proof.split(":")
        changes = {"extra": proof + ":0", "colon": proof.replace(":", "::", 1),
                   "edition": proof.replace(parts[1], parts[1].upper()), "padded": proof + "0"}
        for field, replacement in ((2, "04"), (5, "18446744073709551616"), (6, str(int(parts[6]) + 1))):
            mutated = parts.copy()
            mutated[field] = replacement
            changes[field] = ":".join(mutated)
        for name, paper in changes.items():
            with self.subTest(name=name):
                self.assertEqual(self.register(f"check s {paper}", "history s"), [INVALID, INVALID])

    # TRAP-14: one malformed command can never eat a following line.
    def test_binary_and_oversized_lines_do_not_consume_the_following_command(self):
        command = b"window 0\x00 2 bad\n" + b"Z" * 900 + b"\nwindow 8 9 kept\n"
        self.assertEqual(self.lines("desk", command), [
            "error invalid command frame", "error invalid command frame", "receipt ready " + self.expected(8, 9, "kept"),
        ])

    def test_invalid_command_does_not_claim_label(self):
        oversized = "a" * 40
        taken = self.expected(0, 1, "a-b.c_4")
        self.assertEqual(self.desk(f"window 0 1 {oversized}", "window 0 1 illegal/name", "window 0 1 a-b.c_4"), [
            INVALID, INVALID, f"receipt ready {taken}",
        ])

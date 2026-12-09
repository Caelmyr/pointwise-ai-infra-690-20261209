# Check register

| Command | Effect |
| --- | --- |
| `hold LO HI` | Enter a late restriction over a half-open interval of original coordinates. |
| `check ID PAPER` | File the result of verifying one printed proof. |
| `take ID first PAPER BACKUP` | Verify a pair and apply its stated argument order. |
| `take ID any PAPER BACKUP` | Verify a pair and allow either eligible proof. |
| `history ID` | Print the original filed reply. |
| `archive NAME` | Write the current register to a new file in the working directory. |
| `restore NAME` | Load a register in a fresh check process. |

One register has 64 restriction slots and 2,048 decision slots. A malformed submission uses zero slots. Both proofs in a `take` request must describe the active reel and pass its independent data check. A result carries the receipt ID, `accepted` or `held`, the number of holds registered at that point and the filed paper. A held result retains the primary paper.

An exact replay of a filed request returns its saved reply. Changing an operand while keeping the same ID is an error. `history` also preserves the saved decision.

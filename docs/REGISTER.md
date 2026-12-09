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

A new handoff is decided against the holds registered at that moment. A hold blocks a proof only when it overlaps a cell the proof actually samples: for a sampled proof the skipped cells between sampling points stay deliverable. When a hold hits the primary's sampled cells, the request is held unless the paired backup is clear, in which case the backup is actually filed. `any` may choose either clear proof; `first` keeps the argument order and only falls through when the primary is not deliverable.

An exact replay of a filed request returns its saved reply. Changing an operand while keeping the same ID is an error. `history` also preserves the saved decision, so holds added after a decision never rewrite the original reply.

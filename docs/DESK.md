# Desk commands

| Command | Effect |
| --- | --- |
| `window LO HI LABEL` | Issue a contiguous proof. |
| `sample STEP LO HI LABEL` | Issue a proof for cells LO, LO + STEP, and so on while the cell index is below HI. |
| `lend first LO HI LABEL LO HI LABEL` | Issue the first eligible contiguous proof in argument order. |
| `lend any LO HI LABEL LO HI LABEL` | Issue either eligible contiguous proof. |

Intervals are zero-based and half-open. Each command requires at least one cell and a right edge at or before the end of the reel. The sample step is an integer from 1 through 255. Labels use ASCII letters, digits, `_`, `-` and `.` with at most 39 characters.

A paper reply is `receipt ready PAPER` for a window with no original restriction and `receipt held PAPER` for one with at least one original restriction. `lend` emits an error when both offers are held. A malformed line produces one error and the next line remains available.

The proof contains its reel edition, bounds, label, sum of cell codes, sum of cell codes weighted by one-based original coordinates and the number of originally restricted cells. The paper syntax is canonical as issued. A unit step uses the original `R1` format. Other steps use `R2`, which adds the step at the end.

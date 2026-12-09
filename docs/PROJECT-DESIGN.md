# Roll Relay engineering design

## 功能模块

| ID | Module | Ownership | Code | Interface tests |
| --- | --- | --- | --- | --- |
| M1 | Reel | Original edition, size limits, sampled geometry and measured evidence | `core/reel` | `tests/test_reel.py` `tests/test_sampling.py` |
| M2 | Papers | Printable proofs, canonical decoding and validation against reel facts | `core/ticket` | `tests/test_tickets.py` |
| M3 | Register | Independent decisions, exact replay, and transfer loading | `core/review` | `tests/test_register.py` `tests/test_transfer.py` |

The desk owns measurements and paper format. The register verifies papers against the same original reel before accepting retrieval. Commands and local ASCII transfer files are the boundaries between operations. The archive separates the replay of an actual past decision from any later inspection.

## 边界用例

| Case | Boundary | Runtime | Tests |
| --- | --- | --- | --- |
| TRAP-14 | Malformed and oversized line framing consumes exactly its own request | `core/cells.c` | `tests/test_tickets.py` |
| TRAP-25 | The upper edge is excluded and the final physical cell can be used | `core/reel/geometry.c` | `tests/test_reel.py` |
| TRAP-36 | Edition checks detect an otherwise valid paper from a different original | `core/ticket/wire.c` | `tests/test_tickets.py` |
| TRAP-42 | Identical replays keep their original output and add no record | `core/review/window.c` | `tests/test_register.py` |
| TRAP-53 | A physically restricted primary can give way to an eligible backup | `core/review/window.c` | `tests/test_register.py` |
| TRAP-58 | A bad final archive row leaves the entire receiving register empty | `core/review/archive.c` | `tests/test_transfer.py` |
| TRAP-64 | A late hold blocks only the cells a proof actually samples, so an overlapping-but-skipped proof and its eligible backup stay deliverable | `core/review/window.c` | `tests/test_register.py` `tests/test_transfer.py` |
| TRAP-71 | Repeated long-reel measurement is served from bounded per-step block summaries without copying the reel | `core/reel/measure.c` | `tests/bench_live.py` |

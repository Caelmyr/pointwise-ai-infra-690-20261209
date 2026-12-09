# Transfer files

`archive` writes a named local file and declines to replace a file at the same name. Copy the resulting file alongside the original reel to start a fresh check session. `restore` requires an empty register and loads the file only after validating the complete register. Replies remain in filing order.

A transfer starts with `V1 HOLD_COUNT RECORD_COUNT` or `V2 HOLD_COUNT RECORD_COUNT`. It then contains every registered hold in chronology as `H LO HI`. A standalone record is `R ID ACCEPTED HOLD_COUNT PAPER`. `ACCEPTED` is zero or one. The count attached to an individual record is the count at the time of its original decision.

`V2` adds `P ID ACCEPTED HOLD_COUNT POLICY BACKUP_WON PRIMARY BACKUP`. The winner flag is zero when the primary was filed and one when the backup was filed. With a held decision the winner flag is zero. Code that only submits standalone checks can continue to use `V1` transfers.

The register validates every paper against the original reel. Reopening a transfer retains the recorded acceptance and selected paper at the original time of handoff, both in `history` replies and on replay; holds loaded from the transfer apply only to decisions made after the reopen. Late restrictions from the transfer are loaded for new checks.

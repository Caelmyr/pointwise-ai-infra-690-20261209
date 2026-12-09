# Roll Relay

The desk issues proofs for retrieval windows on a preserved reel. The check register compares paper proofs with the reel and keeps a transfer record that can be read back in a fresh session.

Build with `make`. Run `python3 -m unittest discover -s tests -v` to exercise the CLI. The native executable requires only the C standard library. Optionally build the local container with `docker build -t rollrelay .` and bind the reel and any transfer files to `/work`.

A reel is a nonempty file of up to 262,144 bytes. An unsigned byte contains the cell code in its lower seven bits and an original restriction bit in its high bit. Each reel gets a stable edition number based on the complete byte sequence. An edition number identifies a reel in a register.

The `desk` and `check` commands read one line from standard input at a time and flush one reply per nonempty request. Both require the original reel path. For an example, make a work directory and create a small reel there.

```sh
mkdir -p work
printf '\003\005\007\011' > work/original.reel
printf 'window 0 4 full\nsample 2 0 4 printed\nsample 2 1 4 spoken\n' \
  | ./rollrelay desk work/original.reel
```

Run `./rollrelay check work/original.reel`, submit the paper values from those replies and use `history` to read the filed result. Start in the directory where transfer files should be created before using `archive`.

See [desk commands](docs/DESK.md), [handoff commands](docs/REGISTER.md) and [transfer files](docs/TRANSFER.md) for the public interface.

The full benchmark is `python3 tests/bench_live.py --gnu-time /usr/bin/time` on a Linux machine with GNU time. It prints desk, check, and cold reload times separately and reports peak native RSS in KiB. Use `--require-current-holds` to also require the current-hold outcomes. With no timing utility, the script displays the process launcher’s high-water estimate for memory.

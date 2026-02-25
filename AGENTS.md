# AGENTS.md

## Cursor Cloud specific instructions

### Project overview

`rm-pageturn` is a single-file C utility for the reMarkable Paper Pro e-ink tablet. It intercepts touch events and simulates swipe gestures to enable tap-to-turn-page functionality. See `README.md` for full details.

### Build dependency

The sole build dependency is **Zig** (used as a C cross-compiler via `zig cc`). Zig is installed at `/opt/zig` with a symlink at `/usr/local/bin/zig`.

### Build commands

- **Cross-compile for reMarkable (aarch64):** `zig cc -target aarch64-linux-musl src/main.c -o rm-pageturn`
- **Native compile (x86_64, for development verification):** `zig cc src/main.c -o rm-pageturn-native`

### Important caveats

- There are **no automated tests**, no linter configuration, and no package manager in this project.
- The binary **cannot run** on x86_64 cloud VMs in any meaningful way — it requires `/dev/input/event3` and `/dev/uinput` which are only present on reMarkable hardware. Running natively will immediately exit with "Failed to open input device".
- The `rm-pageturn` binary in the repo root is in `.gitignore` — do not commit compiled binaries.
- Deployment to a real device requires SSH access; see `scripts/deploy.sh` and `README.md` for details.
- The deploy script (`scripts/deploy.sh`) is interactive by default (SSH password prompt). Use `RM_SSH_PASS` env var or SSH keys to avoid interactive prompts.

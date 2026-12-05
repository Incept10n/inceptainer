# AGENTS.md

Small C project: a minimal `chroot`/namespace-style container launcher. Builds with plain `make` + GCC, links `libyaml`.

## Build / run

- `make` — build `./inceptainer` (requires libyaml dev headers, `-lyaml`; on Debian/Ubuntu: `libyaml-dev`).
- `make clean` — remove objects and the binary.
- Run from the repo root: `sudo ./inceptainer`. It opens **`inceptainerFile.yaml` relative to the CWD** (hardcoded in `src/main.c`); there is no CLI flag for the config path.
- `sudo` is required in practice: `clone()` with `CLONE_NEWUTS` (and namespace creation generally) needs root/CAP_SYS_ADMIN. Failure shows as `sethostname`/`clone` errors.
- There is **no test suite, linter, or formatter**. The only static check is `-Wall -Wextra` from the Makefile; keep the build warning-clean.

## Layout

- `src/main.c` — entrypoint: load config, run container, free config.
- `src/config.c` / `include/config.h` — YAML loading into `container_config_t`.
- `src/container.c` / `include/container.h` — orchestration: prepare rootfs, `clone()` with `CLONE_NEWUTS|CLONE_NEWPID|CLONE_NEWNS`, child calls namespace modules then `execl`, parent `waitpid`.
- `src/rootfs.c` / `include/rootfs.h` — creates `/opt/inceptainer/<name>`, downloads/caches layers in `/opt/inceptainer/layers/<layer>.tgz`, extracts them.
- `src/ns_uts.c`, `src/ns_mnt.c` (+ headers) — one file per namespace; mount module does propagation, bind, `/proc` `/sys`, `pivot_root`, and an isolated `/dev` (tmpfs + `mknod` device nodes).
- `inceptainerFile.yaml` — config: top-level key is the container name, with nested `base-layer` and `command`.
- `README.md` — user-facing docs: system layout, config schema, namespaces.

## Gotchas

- **Adding a source file requires editing `SRCS` in the `Makefile`** — there is no wildcard, and no dependency tracking for headers.
- `#define _GNU_SOURCE` must be the first line of any `.c` that uses `clone`, `strdup`, etc.
- Config parser tracks YAML mapping depth: the top-level scalar is the container name; `base-layer`/`command` are scalar keys and `args` is a sequence, all under the nested mapping. Other keys and README's `cpu`/`ram`/`disk` schema are **not** supported yet.
- Container rootfs is `/opt/inceptainer/<container-name>/` (not `/new_root`); layers are cached at `/opt/inceptainer/layers/<base-layer>.tgz`. Missing layers are downloaded from a hardcoded Alpine minirootfs URL (`DEFAULT_LAYER_URL`), and extraction is skipped when `<rootfs>/bin/sh` exists. `pivot_root` is called via `syscall(SYS_pivot_root, ...)` because glibc has no wrapper. `rootfs_cleanup()` runs on exit: it lazily detaches the rootfs and `rm -rf`s it, so only the layer cache persists.
- `/dev` is an isolated tmpfs populated with `mknod` (null/zero/full/random/urandom/tty/ptmx/console), not a bind of the host — keep it that way to preserve isolation.
- Parent builds `argv` as `[command, args..., NULL]` and calls `execv`; there is no shell, so `command` must be an absolute path inside the rootfs and `args` is taken literally from the YAML list.
- `clone()` uses `CLONE_NEWUTS | CLONE_NEWPID | CLONE_NEWNS`; the child is PID 1 in the new PID namespace. `CLONE_NEWNET`, `CLONE_NEWIPC`, `CLONE_NEWUSER`, `CLONE_NEWCGROUP` are listed as goals in README but not wired up.
- `make` builds objects next to sources (`src/*.o`); they and the binary are gitignored.

## Style

Match existing style: 4-space indent, K&R braces, `snake_case`, headers in `include/` with include guards, `perror`/`fprintf(stderr, ...)` for errors, return `0`/`-1` (or exit status) from functions.

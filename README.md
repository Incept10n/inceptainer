# inceptainer

Minimal namespace-based container launcher. It reads a YAML config, prepares an
Alpine rootfs, then runs a command inside UTS + PID + mount namespaces with
`pivot_root`.

## System layout

The program creates and uses these paths:

| Path | Purpose |
|------|---------|
| `/opt/inceptainer/` | base directory |
| `/opt/inceptainer/layers/` | cached base layers |
| `/opt/inceptainer/layers/<base-layer>.tgz` | layer archive (e.g. `alpine.tgz`) |
| `/opt/inceptainer/<container-name>/` | container rootfs (extracted layer) |

- `<container-name>` is the top-level key in `inceptainerFile.yaml`.
- The rootfs is bind-mounted onto itself and becomes `/` inside the container
  via `pivot_root`; the old root is detached with `umount2(MNT_DETACH)`.
- If the layer archive is missing it is downloaded automatically from the
  hardcoded Alpine minirootfs URL (`DEFAULT_LAYER_URL` in `src/rootfs.c`).
- The container rootfs is removed when the container exits (remaining mounts
  are lazily detached first). Only `/opt/inceptainer/layers/` persists, so every
  run starts clean from the cached layer.

## Config: `inceptainerFile.yaml`

```yaml
my-container:
  base-layer: alpine
  command: "/bin/sleep"
  args: ["inf"]
```

| Key | Meaning |
|-----|---------|
| top-level key | container name; used as hostname and rootfs directory name |
| `base-layer` | layer name; archive is `/opt/inceptainer/layers/<base-layer>.tgz` |
| `command` | executable path inside the rootfs (must exist there) |
| `args` | optional list of arguments passed to `command` |

Notes:
- The command is executed directly with `execv` (no shell, no globbing,
  no quoting). `command` must be an absolute path inside the rootfs.
- `args` is a YAML sequence; each scalar becomes one argv element.
- `base-layer` and container name must not contain `/` or be `.`/`..`.

## Build and run

```sh
make
sudo ./inceptainer
make clean
```

Run from the repository root: the config path `inceptainerFile.yaml` is relative
to the current directory. `sudo` is required for namespace creation.

## Namespaces

One module per namespace:

| Namespace | File | What it does |
|-----------|------|--------------|
| UTS | `src/ns_uts.c` | sets the container hostname |
| mount | `src/ns_mnt.c` | private propagation, bind rootfs, mounts `/proc` `/sys` `/dev`, `pivot_root`, detaches old root |
| PID | `src/container.c` | enabled via `CLONE_NEWPID`; child is PID 1 |

Planned: network, IPC, cgroup, user.

## Mounts inside the container

- `/proc` — fresh procfs
- `/sys` — sysfs
- `/dev` — isolated tmpfs with standard device nodes created via `mknod`
  (`null`, `zero`, `full`, `random`, `urandom`, `tty`, `ptmx`, `console`).
  The host `/dev` is **not** exposed.
- `/tmp`, `/old` — plain directories; `/old` is used only during `pivot_root`

The rootfs is writable. `rm -rf /` destroys only the container rootfs, not the
host. The rootfs is deleted when the container exits, so each run starts from
the cached layer.

## Dependencies

- build: `gcc`, `libyaml-dev`
- runtime: root privileges, `curl` (layer download), `tar` (layer extraction)

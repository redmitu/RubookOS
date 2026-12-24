# Contributing to RubookOS

## Repository

- Upstream: `https://github.com/redmitu/RubookOS` (`origin`, branch `main`)
- License: GNU GPL v3.0 (`LICENSE`)
- Ignore rules: GitHub's C `.gitignore` at the root; `build/.gitignore` ignores generated build outputs

## Mandatory publish policy

**Every time a component is changed, publish the change to GitHub.**

1. Make the change in one logical component (boot, build, headers, arch/i386, a driver, shell, tests, CI, docs, etc.).
2. Verify locally: `make check && make iso && make test` (CI runs the same checks on every push and PR).
3. Commit with a clear message describing *what* the component does and what changed, e.g. `Drivers: PS/2 keyboard with scancode set 1 decoding`.
4. Immediately push to `origin main` so GitHub always reflects the current component state:

```sh
git commit -m "Component: what changed"
git push origin main
```

Do not accumulate unpublished component changes locally, and do not force-push `main`.

## Ground rules

- RubookOS must remain a genuine from-scratch OS; never substitute Linux, BSD, or another existing OS kernel.
- Keep the ISO buildable in GitHub Actions and bootable in QEMU and VMware after every milestone.
- Do not claim unimplemented features; update `docs/ROADMAP.md` honestly.
- Bundled artwork must be original or properly licensed with attribution recorded in `assets/LICENSES.md`. Pinterest and similar sites are inspiration only, not redistribution permission.

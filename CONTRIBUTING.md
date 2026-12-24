# Contributing

> Full guides live in the [RubookOS Wiki](https://github.com/redmitu/RubookOS/wiki): [[Development]], [[Contributing]], [[Roadmap]], [[Visual-Identity]], and [[GitHub-Guide]].

- **Upstream:** https://github.com/redmitu/RubookOS (`origin`, branch `main`)
- **Wiki (all documentation):** https://github.com/redmitu/RubookOS.wiki.git
- **License:** GNU GPL v3.0 (`LICENSE`)

## Mandatory publish policy

**Every time a component is changed, publish the change to GitHub.**

1. Change one logical component (boot, build, headers, arch/i386, a driver, shell, tests, CI, visuals, etc.).
2. Verify: `make check && make iso && make test`.
3. Commit with a descriptive message explaining what the component does and what changed.
4. Push immediately to `origin main` (no force-push, no local backlog of unpublished changes).

Documentation changes are published to `https://github.com/redmitu/RubookOS.wiki.git` with descriptive messages; keep `Home.md` and `_Sidebar.md` up to date.

## Ground rules

- Keep RubookOS a genuine from-scratch OS — never substitute Linux, BSD, or another existing kernel.
- Keep the ISO buildable in GitHub Actions and bootable in QEMU/VMware.
- Don't claim unimplemented features; update [Wiki Roadmap](https://github.com/redmitu/RubookOS/wiki/Roadmap) honestly.
- Artwork must be original or properly licensed; see [Wiki Art & Licenses](https://github.com/redmitu/RubookOS/wiki/Art-Licenses).
- Report security issues privately via [SECURITY.md](SECURITY.md).

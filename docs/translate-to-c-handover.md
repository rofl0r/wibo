# Handover: C translation of wibo (`translate-to-c`)

Written for a new session that continues the work. It replaces the context of
session `0014a9ba-0f5c-4dd0-baa7-6a898d529174`, which became too large to load.

## Source-of-truth gap

The old session's agent summaries were **not available** to the session that wrote
this document. The old session's state is not on disk, and no background agents
were visible. The sections below come from the branch itself (`git log`,
`docs/translation-fixes.md`, `docs/unwinding.md`, `AGENTS.md`, and TODO/"not
verified" markers in the source).

Anything the old session decided but did not commit is **not captured here**.
Before relying on this document for planning, paste the last few agent summaries
(or the open-items list) into the new session, and fold them into the
"Open items" section below.

## Current state of the branch

- Branch: `translate-to-c` (tracks `origin/translate-to-c`).
- Last commit at handover: `45ac1d8` "Fix macOS link errors and PE32 _stat64 layout" (2026-12-04).
- Working tree was clean and in sync with origin before this document was added.
- The translation is the C port of the loader, shims (`dll/`), and tools (`tools/gentramp.c`).

## Verified bugs fixed during the translation

All entries are in `docs/translation-fixes.md`. Read that file before changing any
area it covers. The most recent fixes concern:

- macOS build and link: `ldt_entry` typedef (`src/setup_darwin.c`), `_XOPEN_SOURCE`
  for `ucontext.h` (`dll/kernel32/errhandlingapi.c`), `kernel32_unwindBelow` for
  the non-Linux branch, and `__USER_LABEL_PREFIX__` for stub thunks
  (`src/modules.c`). Mach-O call targets in `tools/gentramp.c` go through `SYMBOL_NAME()`.
- PE32 `_stat64` layout: `MS_STAT64_SIZE_OFF` is 24 for both guest widths.
- Exception handling (Win64): `UHANDLER` establisher tracking in
  `kernel32_unwindTo`, `ControlPc` passed as `frame.rip`, and the consolidate
  callback's resume RIP.

## Known unverified items (need a macOS run)

These are marked "Not verified" in `docs/translation-fixes.md`. The sandbox has no macOS SDK.

1. `src/setup_darwin.c`: `typedef union ldt_entry ldt_entry;`
2. `dll/kernel32/errhandlingapi.c`: `_XOPEN_SOURCE` on `__APPLE__`.
3. `dll/kernel32/errhandlingapi.c`: `kernel32_unwindBelow` fail-fast stub on non-Linux.
4. `src/modules.c`: `STUB_THUNK_ASM_NAME` prefixes `__USER_LABEL_PREFIX__`.
5. `tools/gentramp.c`: `SYMBOL_NAME()` call targets. Only checked by assembling the
   output with `clang -target x86_64-apple-macos` and inspecting `llvm-nm`.

CI jobs `macos-*` in `.github/workflows/ci.yml` are the only real check for these.

## Known TODOs in the source (not yet addressed)

- `src/loader.c:916`: delay loading is not implemented (`__delayLoadHelper2`).
- `dll/kernel32/fileapi.c`: share-mode verification (line ~1241) and access checks
  (lines ~1721, 1749, 1771, 1836, 2012).
- `dll/kernel32/winbase.c:1551`: `lstrcmp`/`lstrcmpi` do not use Windows locale ordering.
- `dll/kernel32/libloaderapi.c:308`: `dwFlags` for `LoadLibrary*` is not handled.
- `dll/kernel32/processthreadsapi.c`: abandoned-mutex handling (line ~127), current
  thread handle behaviour (~466, ~531), access rights passed as `0 /* TODO */`
  (~550, ~703, ~705), and `lpStartupInfo` for `CreateProcess` (~732).
- `dll/ntdll.c:601`: `NtQueryInformationFile` info classes are unsupported.
- `dll/rpcrt4.h:34`: `#ifndef __x86_64__ // TODO`.

## Build and test commands (from `AGENTS.md`)

- `make` builds `./wibo32`, and `./wibo64` when `CC` targets x86_64.
- `make DEBUG=1` for a `-O0 -g3` build.
- `make test` runs the fixtures (needs `i686-w64-mingw32-gcc` and `i686-w64-mingw32-windres`).
- `make test TEST=wibo.<name>` runs one fixture.
- `make wibo64.test` runs the Win64 fixtures.
- `test/msvc/run.sh MSVC_DIR ./wibo32 build/wibo32-x86_64/generated` runs the MS toolchain tests.
- Do not pass `GUEST64=1` on the command line. Use `make wibo64` or `make wibo64.test`.
- Native 32-bit build: `CC="gcc -m32" HOSTCC=gcc make`.

Always run a new fixture under `wine` first to establish expected behaviour:
`WINEDEBUG=-all wine build/wibo32/test/test_<feature>.exe`.

## Planned steps

1. Paste the old session's last agent summaries into the new session and reconcile
   them with this document. Add any open items they name.
2. Run `make test` and `make wibo64.test` on Linux to confirm the branch is green.
3. Get the macOS CI jobs to pass. Start from the five unverified items above.
   Each fix needs a CI run, not local reasoning.
4. Work through the source TODOs, prioritised by which ones guest binaries hit.
   Add a fixture under `test/` for each behaviour change, and an entry in
   `docs/translation-fixes.md` when fixing a bug outside the translation's scope.
5. Once CI is green, open the PR against `main` and follow
   `.github/PULL_REQUEST_TEMPLATE.md` if it exists.

## Conventions to keep

- Tabs, lines under 120 columns, and the naming rules in `AGENTS.md`.
- Only comment code that needs clarification.
- Test fixtures must self-assert through `test_assert.h`.

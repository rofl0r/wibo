# Repository Guidelines

## Project Structure & Module Organization
- Core loader logic and headers live in `src/`.
- Windows API shims reside in `dll/`; source files grouped by DLL (e.g. `dll/kernel32/`).
- Sample fixtures for exercising the loader live in `test/`.
- Exception dispatch and unwinding (PE32 and PE32+, both hosts) are documented in `docs/unwinding.md`. Read it before changing SEH, `RtlUnwindEx`, or the thunk link records in `tools/gentramp.c`.
- Bug fixes made during the C translation are listed in `docs/translation-fixes.md`. Add an entry there when fixing a bug outside the translation's scope.

## Build, Test, and Development Commands
- Plain `make` builds `./wibo32` (PE32 guests) and, when `CC` targets x86_64, also `./wibo64` (PE32+ guests). `make wibo64` on a non-x86_64 `CC` is an error. Object files go under `build/<variant>-<arch>/obj`. Use `DEBUG=1` for a debug build (`-O0 -g3`). The target architecture comes from `CC` (its predefined `__x86_64__`/`__i386__` macros), never from a separate variable. On x86_64 hosts `wibo32` is a 64-bit ELF that runs PE32 guests; `CC="gcc -m32"` (multilib) or a 32-bit cross compiler builds a native 32-bit ELF instead. No `-m32` is added implicitly. `gentramp` is built with `HOSTCC` (defaults to `CC`).
- `./wibo32 /path/to/program.exe` runs a Windows binary. Use `-D` (or `WIBO_DEBUG=1`) for verbose logging. Use `-C` to set the working directory.
- `make test` runs the self-checking WinAPI fixtures (requires `i686-w64-mingw32-gcc` and `i686-w64-mingw32-windres`). Use `make test TEST=wibo.<name>` to run one fixture.

## Coding Style & Naming Conventions
- Indent with tabs, as the existing files do. Keep lines under 120 columns.
- Use PascalCase for Win32 entry points, camelCase for internal helpers, SCREAMING_SNAKE_CASE for Win32 constants, kCamelCase for internal constants, g_camelCase for globals, and mPascalCase for member variables.
- Put static functions and variables in anonymous namespaces at the top of the file.
- Prefer scoping types to the header or source file that uses them; avoid polluting `common.h` unless widely shared.
- Keep new comments concise and focused on non-obvious constraints or reasons; avoid API documentation dumps and change-history narration. Preserve existing explanatory comments unless the change makes them inaccurate.
- Win32 APIs generally do NOT set `ERROR_SUCCESS` on success, though there are a few exceptions; check the docs.

## Shim Implementation Guidelines
- Target pre-XP behavior; our binaries are old and don't expect modern WinAPI behavior.
- Use the `microsoft_docs` tools to fetch WinAPI signatures and documentation; always fetch the documentation when working on an API function. When searching, simply include the function name; nothing else.
- Create minimal, self-contained repros in `test/` when implementing or debugging APIs; this aids both development and future testing.
- Add `DEBUG_LOG` calls to trace execution and parameter values; these are invaluable when diagnosing issues with real-world binaries.
- Add prototypes to the public shim headers (e.g., `dll/kernel32/*.h`), rebuild, and the code generator automatically handles exports.

## Testing Guidelines
- Fixture tests live in `test/` and are compiled automatically with `i686-w64-mingw32-gcc`.
- MS-toolchain tests live in `test/msvc/`. `test/msvc/run.sh MSVC_DIR ./wibo32 build/wibo32-x86_64/generated` builds them with the MS 6.0 CL/LIB/LINK (from decomp.me's `msvc6.0.tar.gz`) and runs them under wibo. CI job `msvc-tests` does this. Use it for behaviour MinGW output does not exercise (stdcall `__imp__Name@N` imports, MS CRT linking).
- Keep new repros small and self-contained (`test_<feature>.c`).
- All fixtures must self-assert; use `test_assert.h` helpers so `make test` fails on mismatched WinAPI behaviour.
- Add new fixture names to `FIXTURE_NAMES` (or `FIXTURE_DLL_NAMES` for DLL fixtures) in the `Makefile`, then rebuild. (`make fixtures`)
- ALWAYS run tests against `wine` FIRST to establish expected behaviour. (`WINEDEBUG=-all wine build/wibo32/test/test_<feature>.exe`)
- Run tests against wibo with `make test` (or `make DEBUG=1 test`; plain `make test` covers every runtime built). Use `make test TEST=wibo.<name>` for a single fixture.

## Debugging Workflow
- Reproduce crashes under `gdb` (or `lldb`) with `-q -batch` to capture backtraces, register state, and the faulting instruction without interactive prompts.
- Use `-D` (or `WIBO_DEBUG=1`) and output to a log (i.e. `&>/tmp/wibo.log`) when running the guest binary; loader traces often pinpoint missing imports, resource lookups, or API shims that misbehave. The answer is usually in the last few dozen lines before the crash.
- Inspect relevant source right away—most issues stem from stubbed shims in `dll/`.
- Missing stubs generally do _not_ cause a crash; we return valid function pointers for unknown imports. Only when the missing stub is _called_ do we abort with a message. Therefore, don't preemptively add stubs for every missing import; wait until the binary actually calls it.

## Implementation Workflow
- Fetch API documentation with `microsoft_docs`.
- Create test cases in `test/test_<feature>.c`.
- Build, then run the test(s) against `wine` to establish expected behaviour. (Important!)
- Plan and implement the API.
- Build, then run tests against `wibo` for validation.

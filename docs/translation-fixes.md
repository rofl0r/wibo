# Bug fixes made during the C translation

The C translation also fixes bugs it runs into. Each one is listed here so the
behaviour change is easy to find.

| Area | Symptom | Fix |
| --- | --- | --- |
| `src/heap.c` `doRealloc` | `realloc(NULL, n)` for a large `n` went to `virtualQuery(NULL)` and then faulted in `memcpy`. | A NULL pointer is treated as a plain allocation (`doAlloc`). |
| `src/loader.c` PE import by name | MS `LINK` records stdcall imports as `Name@N` (for example `lstrlenA@4`), so the lookup for `lstrlenA` failed with "missing import lstrlenA@4". | A trailing `@digits` is stripped before resolving the name (`stripStdcallSuffix`). `tools/gentramp.c --out-def` emits `Name@N` for PE32 stdcall functions, so `LIB /DEF` produces the `__imp__Name@N` symbols that `CL` references. This is an extension; real Windows loaders resolve these through the decorated export name. |
| `src/main.c` `wibo_initializeTibStackInfo` | The initial guest `esp` was the very top of the guest stack mapping. Generated msvcrt thunks read stack slots above `esp`, so `printf` from `main` faulted at `0x7fff1000`. | The initial stack pointer sits `kGuestStackTopHeadroom` (4 KiB) below the stack base. Windows also keeps startup data above the entry frame. |
| `dll/msvcrt.c` `_spawnv`/`_spawnvp` | Arguments were quoted and escaped in a way `LIB.EXE` and `LINK.EXE` could not parse. | Only arguments containing blanks are quoted, with no escaping, matching the MS CRT `_spawnv`. |
| `dll/msvcrt.c` `guestStringCopy` | The helper was only built for PE32, so the Win64 build failed to link. | The helper is built for both targets. |
| `dll/kernel32/errhandlingapi.c` exception dispatch | libgcc's landing raised `STATUS_GCC_UNWIND` as a noncontinuable exception, and the dispatcher did not find the frame ("Our dispatcher doesn't find that frame"). | Noncontinuable records are dispatched like the other records (commit `69c770d`). |
| `tools/gentramp.c` `emitThunk32` variadic guest-to-host | A 32-bit variadic msvcrt function (for example `sscanf`) was emitted as a bare `jmp`, so the host ran with `gs` still 0 (no TEB segment swap, no errno hooks) and faulted on its stack canary. | Guest-to-host variadic thunks forward `kVarargSlots` extra 4-byte slots as fixed arguments and use the normal call path. The host-to-guest direction keeps the `jmp`. |
| `dll/msvcrt.c` `nextArg` | The host va_list was read as `uint64_t`. Correct for x86_64 hosts, where slots are widened, but on an i686 host the slots are 4 bytes and every later argument was misaligned. | Reads `uintptr_t`, which matches the host's slot width. |
| `dll/msvcrt.c` `_except_handler3` export | The export was named `msvcrt___except_handler3`, so `LINK` could not bind the `_except_handler3` import that MS `CL` code references. | Renamed to `msvcrt__except_handler3`. |
| `dll/kernel32/errhandlingapi.c` `kernel32_guestExceptionPointers` | The EXCEPTION_POINTERS accessor read `TEB.CurrentStackPointer`. Any g2h thunk entered from the host overwrites that field with the guest stack, so a filter that called `GetExceptionInformation` read the wrong pointer and the handler hung. | The accessor takes the EXCEPTION_RECORD and uses the record slot that the handler fills before any filter runs. |

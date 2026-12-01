# Bug fixes made during the C translation

The C translation also fixes bugs it runs into. Each one is listed here so the
behaviour change is easy to find.

| Area | Symptom | Fix |
| --- | --- | --- |
| `src/heap.c` `doRealloc` | `realloc(NULL, n)` for a large `n` went to `virtualQuery(NULL)` and then faulted in `memcpy`. | A NULL pointer is treated as a plain allocation (`doAlloc`). |
| `src/main.c` `wibo_initializeTibStackInfo` | The initial guest `esp` was the very top of the guest stack mapping. Generated msvcrt thunks read stack slots above `esp`, so `printf` from `main` faulted at `0x7fff1000`. | The initial stack pointer sits `kGuestStackTopHeadroom` (4 KiB) below the stack base. Windows also keeps startup data above the entry frame. |
| `dll/msvcrt.c` `_spawnv`/`_spawnvp` | Arguments were quoted and escaped in a way `LIB.EXE` and `LINK.EXE` could not parse. | Only arguments containing blanks are quoted, with no escaping, matching the MS CRT `_spawnv`. |
| `dll/msvcrt.c` `guestStringCopy` | The helper was only built for PE32, so the Win64 build failed to link. | The helper is built for both targets. |
| `dll/kernel32/errhandlingapi.c` exception dispatch | libgcc's landing raised `STATUS_GCC_UNWIND` as a noncontinuable exception, and the dispatcher did not find the frame ("Our dispatcher doesn't find that frame"). | Noncontinuable records are dispatched like the other records (commit `69c770d`). |

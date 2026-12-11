/* CRT-less entry point: the MS linker is run with /NODEFAULTLIB /ENTRY:entry. */
extern int main(void);
void __cdecl exit(int);

/* Normally supplied by the CRT; the compiler references it whenever floating-point code is linked. */
int _fltused = 0x9875;

/* Referenced by VC7+ objects; the CRT normally supplies it. Only the Size field (0x40) is set. */
const unsigned long _load_config_used[16] = { 0x40 };

/* VC7 calls __ftol2 for float-to-int truncation. It lives in the static CRT, which this harness does not link,
   so forward it to msvcrt's _ftol (same x87 in/out convention). */
void _ftol(void);

__declspec(naked) void _ftol2(void) {
	__asm jmp _ftol
}

void entry(void)
{
	exit(main());
}

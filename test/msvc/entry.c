/* CRT-less entry point: the MS linker is run with /NODEFAULTLIB /ENTRY:entry. */
extern int main(void);
void __cdecl exit(int);

/* Normally supplied by the CRT; the compiler references it whenever floating-point code is linked. */
int _fltused = 0x9875;

void entry(void)
{
	exit(main());
}

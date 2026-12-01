/* CRT-less entry point: the MS linker is run with /NODEFAULTLIB /ENTRY:entry. */
extern int main(void);
void __cdecl exit(int);

void entry(void)
{
	exit(main());
}

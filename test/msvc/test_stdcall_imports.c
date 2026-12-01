/* Built with the MS 6.0 toolchain. Calls stdcall kernel32 imports, which CL
 * references as __imp__Name@N. Returns 0 on success. */
#include <stdio.h>
#include <string.h>

__declspec(dllimport) int __stdcall lstrlenA(const char *);
__declspec(dllimport) unsigned long __stdcall GetCurrentProcessId(void);

int main(void)
{
	char buf[32];
	int n = lstrlenA("hello");

	if (n != 5)
		return 1;
	sprintf(buf, "%d", n);
	if (strcmp(buf, "5") != 0)
		return 2;
	if (GetCurrentProcessId() == 0)
		return 3;
	return 0;
}

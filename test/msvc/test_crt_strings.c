/* Built with the MS 6.0 toolchain. Exercises msvcrt string, parsing and heap
 * functions. Returns 0 on success. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
	char *p;
	int a = 0, b = 0;
	char word[16];

	if (strtol("-42", NULL, 10) != -42)
		return 1;
	if (sscanf("12 ab", "%d %15s", &a, word) != 2 || a != 12 || strcmp(word, "ab") != 0)
		return 2;
	p = malloc(64);
	if (!p)
		return 3;
	strcpy(p, "heap");
	b = (int)strlen(p);
	free(p);
	if (b != 4)
		return 4;
	return 0;
}

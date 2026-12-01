#include <windows.h>

#include <stdio.h>
#include <wchar.h>

#include "test_assert.h"

// The MinGW header swprintf takes a count, so bind the MS CRT (count-less) entry point directly.
#ifdef __i386__
#define MS_SWPRINTF "_swprintf"
#else
#define MS_SWPRINTF "swprintf"
#endif
extern int ms_swprintf(wchar_t *buf, const wchar_t *format, ...) __asm__(MS_SWPRINTF);

int main(void) {
	wchar_t buf[64];

	int n = ms_swprintf(buf, L"%d-%s", 42, L"wide");
	TEST_CHECK_EQ(7, n);
	TEST_CHECK(wcscmp(buf, L"42-wide") == 0);

	// In a wide format, %S takes a narrow string.
	n = ms_swprintf(buf, L"[%S]", "narrow");
	TEST_CHECK_EQ(8, n);
	TEST_CHECK(wcscmp(buf, L"[narrow]") == 0);

	n = ms_swprintf(buf, L"%c%c%%", L'a', L'b');
	TEST_CHECK_EQ(3, n);
	TEST_CHECK(wcscmp(buf, L"ab%") == 0);

	n = ms_swprintf(buf, L"%5s|", L"ab");
	TEST_CHECK_EQ(6, n);
	TEST_CHECK(wcscmp(buf, L"   ab|") == 0);

	return 0;
}

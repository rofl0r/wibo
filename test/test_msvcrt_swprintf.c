#include <windows.h>

#include <stdarg.h>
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

// Binds the MS CRT _vsnwprintf, which takes a guest va_list.
extern int ms_vsnwprintf(wchar_t *buf, size_t count, const wchar_t *format, va_list ap) __asm__("_vsnwprintf");

static int callVsnwprintf(wchar_t *buf, size_t count, const wchar_t *format, ...) {
	va_list ap;
	va_start(ap, format);
	int n = ms_vsnwprintf(buf, count, format, ap);
	va_end(ap);
	return n;
}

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

	n = callVsnwprintf(buf, 64, L"%d-%s", 42, L"wide");
	TEST_CHECK_EQ(7, n);
	TEST_CHECK(wcscmp(buf, L"42-wide") == 0);

	// A truncated result writes count characters with no terminator and returns -1.
	wmemset(buf, L'#', 8);
	n = callVsnwprintf(buf, 4, L"%d-%s", 42, L"wide");
	TEST_CHECK_EQ(-1, n);
	TEST_CHECK(wcsncmp(buf, L"42-w", 4) == 0);
	TEST_CHECK(buf[4] == L'#');

	return 0;
}

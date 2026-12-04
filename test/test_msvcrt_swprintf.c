#include <windows.h>

#include <stdarg.h>
#include <stdio.h>
#include <wchar.h>

#include "test_assert.h"

// The MS CRT swprintf is count-less, but newer MinGW libmingw32 defines its own count-taking
// _swprintf/swprintf, which a plain symbol binding would pick over msvcrt. dllimport makes the
// call go through the msvcrt import slot instead. msvcrt exports the name _swprintf on both
// architectures (__imp__swprintf); plain swprintf has no import slot on x64.
__declspec(dllimport) int ms_swprintf(wchar_t *buf, const wchar_t *format, ...) __asm__("_swprintf");

// Binds the MS CRT _vsnwprintf, which takes a guest va_list. Like swprintf above, dllimport
// keeps libmingw's own count-semantics _vsnwprintf from being bound instead.
__declspec(dllimport) int ms_vsnwprintf(wchar_t *buf, size_t count, const wchar_t *format, va_list ap) __asm__("_vsnwprintf");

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

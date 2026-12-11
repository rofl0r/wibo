/* Built with the MS 6.0 toolchain. Exercises 32-bit MSVC __try/__except and
 * __try/__finally (the _except_handler3 scope table). Faults are raised by a
 * NULL write so they go through the kernel exception dispatch. Returns 0 on
 * success. */
#include <windows.h>

static int g_value;
static int g_order;

int main(void)
{
	volatile int *bad = NULL;
	volatile int caught = 0;

	/* Filter returns EXCEPTION_EXECUTE_HANDLER. */
	__try {
		*bad = 1;
	} __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
		caught = 1;
	}
	if (!caught)
		return 1;

	/* __finally on the way out to an outer __except runs before the handler body. */
	g_order = 0;
	bad = NULL;
	__try {
		__try {
			*bad = 1;
		} __finally {
			g_order = g_order * 10 + 1;
		}
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		g_order = g_order * 10 + 2;
	}
	if (g_order != 12)
		return 4;

	/* An inner filter declining (CONTINUE_SEARCH) lets the outer __except take the fault. */
	caught = 0;
	bad = NULL;
	__try {
		__try {
			*bad = 1;
		} __except (EXCEPTION_CONTINUE_SEARCH) {
			return 5;
		}
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		caught = 1;
	}
	if (!caught)
		return 6;

	return 0;
}

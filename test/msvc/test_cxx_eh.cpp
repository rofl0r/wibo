// C++ exception handling through the MS 6.0 runtime. Built with /GX; without it CL emits no unwind records, so
// destructors would not run on a throw. Returns non-zero when any check fails.
#include <stdio.h>
#include <string.h>

static char g_log[64];
static int g_len;

static void note(char c) {
	g_log[g_len++] = c;
	g_log[g_len] = 0;
}

static void resetLog() {
	g_len = 0;
	g_log[0] = 0;
}

struct Guard {
	char tag;
	Guard(char t) : tag(t) {}
	~Guard() { note(tag); }
};

static int failures;

#define CHECK(cond)                                                              \
	do {                                                                         \
		if (!(cond)) {                                                           \
			printf("FAIL line %d: %s (log=\"%s\")\n", __LINE__, #cond, g_log);   \
			failures++;                                                          \
		}                                                                        \
	} while (0)

static void throwInt(int v) {
	Guard g('g');
	throw v;
}

static void testCatchByType() {
	resetLog();
	int got = 0;
	try {
		throwInt(42);
	} catch (int e) {
		got = e;
	}
	CHECK(got == 42);
	CHECK(strcmp(g_log, "g") == 0);
}

static void testCatchAll() {
	resetLog();
	bool caught = false;
	try {
		throwInt(1);
	} catch (...) {
		caught = true;
	}
	CHECK(caught);
	CHECK(strcmp(g_log, "g") == 0);
}

static void innerThrow() {
	Guard a('a');
	Guard b('b');
	throw 5;
}

static void middleCall() {
	Guard c('c');
	innerThrow();
}

static void testUnwindOrder() {
	resetLog();
	int got = 0;
	try {
		middleCall();
	} catch (int e) {
		got = e;
	}
	CHECK(got == 5);
	CHECK(strcmp(g_log, "bac") == 0);
}

static void testNestedRethrow() {
	resetLog();
	int got = 0;
	try {
		try {
			Guard x('x');
			throw 3;
		} catch (int) {
			note('i');
			throw;
		}
	} catch (int e) {
		got = e;
	}
	CHECK(got == 3);
	CHECK(strcmp(g_log, "xi") == 0);
}

static void testMismatchThroughInnerTry() {
	resetLog();
	int got = 0;
	try {
		try {
			Guard y('y');
			throw 2.0;
		} catch (int) {
			note('N');
		}
	} catch (double d) {
		got = (int)(d * 10);
	}
	CHECK(got == 20);
	CHECK(strcmp(g_log, "y") == 0);
}

static void testCatchByReference() {
	int value = 0;
	try {
		throw 9;
	} catch (int &r) {
		r += 1;
		value = r;
	}
	CHECK(value == 10);
}

static void testNewDelete() {
	resetLog();
	Guard *g = new Guard('z');
	delete g;
	CHECK(strcmp(g_log, "z") == 0);
}

int main() {
	testCatchByType();
	testCatchAll();
	testUnwindOrder();
	testNestedRethrow();
	testMismatchThroughInnerTry();
	testCatchByReference();
	testNewDelete();
	if (failures) {
		printf("%d check(s) failed\n", failures);
		return 1;
	}
	return 0;
}

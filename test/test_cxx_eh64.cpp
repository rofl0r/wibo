// Win64 C++ exception handling through the MinGW (libgcc) personality: a throw by value caught by reference in an
// outer frame, a std::exception derived throw, and cleanup landing pads that run during the unwind.
// Built with g++ and -static so the runtime is linked into the fixture.

#include "test_assert.h"
#include <stdexcept>
#include <windows.h>

static int g_dtorRuns;

struct Thrown {
	int value;
};

struct Cleanup {
	~Cleanup() { g_dtorRuns++; }
};

__attribute__((noinline)) static void thrower(int x) {
	Cleanup guard;
	if (x) {
		throw Thrown{x};
	}
}

int main() {
	int caught = 0;
	try {
		thrower(7);
	} catch (Thrown &e) {
		caught = e.value;
	}
	TEST_CHECK_EQ(7, caught);
	TEST_CHECK_EQ(1, g_dtorRuns);

	bool stdCaught = false;
	try {
		throw std::runtime_error("boom");
	} catch (std::exception &e) {
		stdCaught = strcmp(e.what(), "boom") == 0;
	}
	TEST_CHECK(stdCaught);

	printf("test_cxx_eh64: ok\n");
	return 0;
}

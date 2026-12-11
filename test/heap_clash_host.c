// Host-side test for guest placement when the host owns a range the heap bookkeeping does not know about.
// Linked against the wibo objects without main(), so it can call the heap API directly.
#include "heap.h"
#include "types.h"

#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

// Logging state lives in main.c, which this test does not link. Heap paths only log when debugging is enabled.
bool wibo_debugEnabled = false;
unsigned int wibo_debugIndent = 0;
void wibo_debug_log(const char *fmt, ...) {
	(void)fmt;
}

static int g_failures = 0;

#define CHECK(cond, ...)                                                                                               \
	do {                                                                                                               \
		if (!(cond)) {                                                                                                 \
			fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__);                                                       \
			fprintf(stderr, __VA_ARGS__);                                                                              \
			fprintf(stderr, "\n");                                                                                     \
			++g_failures;                                                                                              \
		}                                                                                                              \
	} while (0)

// Returns the base of a fresh reservation and releases it, so the range is free in both bookkeeping and host.
static uintptr_t probeFreeBase(size_t size) {
	void *base = NULL;
	size_t regionSize = size;
	VmStatus status = wibo_heap_virtualAlloc(&base, &regionSize, MEM_RESERVE, PAGE_NOACCESS, MEM_PRIVATE);
	if (status != VmStatus_Success) {
		return 0;
	}
	uintptr_t addr = (uintptr_t)base;
	wibo_heap_virtualFree(base, 0, MEM_RELEASE);
	return addr;
}

// The host maps a page at addr after startup. The heap does not know about it.
static void *hostClaim(uintptr_t addr, size_t size) {
	void *p = mmap((void *)addr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1,
				   0);
	if (p == MAP_FAILED || (uintptr_t)p != addr) {
		return NULL;
	}
	memset(p, 0xAB, size);
	return p;
}

static void testReserveSkipsHostRange(void) {
	const size_t size = 64 * 1024;
	uintptr_t free = probeFreeBase(size);
	CHECK(free != 0, "probe allocation failed");
	if (free == 0) {
		return;
	}
	void *host = hostClaim(free, size);
	CHECK(host != NULL, "host could not claim %#lx: %s", (unsigned long)free, strerror(errno));
	if (host == NULL) {
		return;
	}

	// The bookkeeping still offers `free`. The allocator must skip it instead of replacing the host mapping.
	void *base = NULL;
	size_t regionSize = size;
	VmStatus status = wibo_heap_virtualAlloc(&base, &regionSize, MEM_RESERVE, PAGE_NOACCESS, MEM_PRIVATE);
	CHECK(status == VmStatus_Success, "reserve after host clash failed: %d", (int)status);
	CHECK(base != NULL && (uintptr_t)base != free, "allocator returned the host-owned range %#lx", (unsigned long)free);
	for (size_t i = 0; i < size; ++i) {
		if (((uint8_t *)host)[i] != 0xAB) {
			CHECK(0, "host mapping was modified at offset %zu", i);
			break;
		}
	}
	if (status == VmStatus_Success && base != NULL) {
		status = wibo_heap_virtualAlloc(&base, &regionSize, MEM_COMMIT, PAGE_READWRITE, MEM_PRIVATE);
		CHECK(status == VmStatus_Success, "commit of retried range failed: %d", (int)status);
		if (status == VmStatus_Success) {
			((uint8_t *)base)[0] = 1;
		}
		wibo_heap_virtualFree(base, 0, MEM_RELEASE);
	}
	munmap(host, size);
}

static void testExplicitAddressClashFails(void) {
	const size_t size = 64 * 1024;
	uintptr_t free = probeFreeBase(size);
	CHECK(free != 0, "probe allocation failed");
	if (free == 0) {
		return;
	}
	void *host = hostClaim(free, size);
	CHECK(host != NULL, "host could not claim %#lx", (unsigned long)free);
	if (host == NULL) {
		return;
	}
	void *base = (void *)free;
	size_t regionSize = size;
	VmStatus status = wibo_heap_virtualAlloc(&base, &regionSize, MEM_RESERVE, PAGE_NOACCESS, MEM_PRIVATE);
	CHECK(status != VmStatus_Success, "explicit reserve over a host mapping succeeded");
	for (size_t i = 0; i < size; ++i) {
		if (((uint8_t *)host)[i] != 0xAB) {
			CHECK(0, "host mapping was modified by explicit reserve at offset %zu", i);
			break;
		}
	}
	munmap(host, size);
}

int main(void) {
	testReserveSkipsHostRange();
	testExplicitAddressClashFails();
	if (g_failures != 0) {
		fprintf(stderr, "heap_clash_host: %d failure(s)\n", g_failures);
		return 1;
	}
	printf("heap_clash_host: ok\n");
	return 0;
}

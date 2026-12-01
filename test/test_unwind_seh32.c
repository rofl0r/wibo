#include "test_assert.h"
#include <windows.h>

// Raw x86 SEH unwinding: a handler run during dispatch calls RtlUnwind to an outer __try1 frame. The unwind must skip
// the target's handler, run the inner handler once with EXCEPTION_UNWINDING, and land at the target's __except1.
// The frames keep frame pointers (see TEST_CFLAGS_test_unwind_seh32), since the unwind walks the ebp chain.

static volatile LONG g_innerHits;
static volatile LONG g_unwindHits;
static volatile LONG g_targetHits;
static volatile LONG g_landed;
static volatile LONG g_innerReturned;
static volatile DWORD g_targetFrame;
static volatile DWORD g_targetIp;

static EXCEPTION_DISPOSITION __cdecl targetHandler(EXCEPTION_RECORD *record, void *frame, CONTEXT *context,
												   void *dispatch) {
	(void)record;
	(void)frame;
	(void)context;
	(void)dispatch;
	InterlockedIncrement(&g_targetHits);
	return ExceptionContinueSearch;
}

static EXCEPTION_DISPOSITION __cdecl innerHandler(EXCEPTION_RECORD *record, void *frame, CONTEXT *context,
												  void *dispatch) {
	(void)frame;
	(void)context;
	(void)dispatch;
	if (record->ExceptionFlags & EXCEPTION_UNWINDING) {
		InterlockedIncrement(&g_unwindHits);
		return ExceptionContinueSearch;
	}
	InterlockedIncrement(&g_innerHits);
	RtlUnwind((PVOID)(uintptr_t)g_targetFrame, (PVOID)(uintptr_t)g_targetIp, NULL, (PVOID)(uintptr_t)7);
	return ExceptionContinueSearch;
}

// The try bodies take no arguments and keep no locals across the raw __try1 push. Results go to globals.
__attribute__((noinline)) static void raiseCode(void) {
	RaiseException(0x1234, 0, 0, NULL);
}

__attribute__((noinline)) static void innerTry(void) {
	__try1(innerHandler)
	raiseCode();
	__except1
}

// The landing label sits before __except1, which pops the target's registration. The unwind resumes there, so the
// label is also what g_targetIp records.
__attribute__((noinline)) static void outerTry(void) {
	__try1(targetHandler)
	__asm__ __volatile__("movl %%fs:0, %%eax\n\t"
						 "movl %%eax, %0\n\t"
						 "movl $wiboUnwindLanding, %1"
						 : "=m"(g_targetFrame), "=m"(g_targetIp)
						 :
						 : "eax");
	innerTry();
	g_innerReturned = 1;
	__asm__ __volatile__("wiboUnwindLanding:");
	__except1
	InterlockedIncrement(&g_landed);
}

int main(void) {
	for (int i = 0; i < 3; i++) {
		outerTry();
	}
	TEST_CHECK_EQ(3, g_innerHits);
	TEST_CHECK_EQ(3, g_unwindHits);
	TEST_CHECK_EQ(3, g_landed);
	TEST_CHECK_EQ(0, g_targetHits);
	TEST_CHECK_EQ(0, g_innerReturned);
	return 0;
}

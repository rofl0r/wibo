#include <windows.h>

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/utime.h>
#include <time.h>

#include "test_assert.h"

int main(void) {
	const char *path = "msvcrt_fdio_test.tmp";
	const char *path2 = "msvcrt_fdio_test2.tmp";
	char buf[16];

	int fd = _open(path, _O_CREAT | _O_RDWR | _O_TRUNC, _S_IREAD | _S_IWRITE);
	TEST_CHECK(fd >= 0);

	HANDLE h = (HANDLE)_get_osfhandle(fd);
	TEST_CHECK(h != INVALID_HANDLE_VALUE);
	DWORD written = 0;
	TEST_CHECK(WriteFile(h, "abc", 3, &written, NULL));
	TEST_CHECK_EQ(3, written);
	TEST_CHECK_EQ(0, _lseek(fd, 0, SEEK_SET));
	TEST_CHECK_EQ(3, _read(fd, buf, 3));
	buf[3] = '\0';
	TEST_CHECK_STR_EQ("abc", buf);

	// _open_osfhandle returns an independent fd; closing it must leave the original usable.
	int fd2 = _open_osfhandle((intptr_t)h, 0);
	TEST_CHECK(fd2 >= 0 && fd2 != fd);
	TEST_CHECK_EQ(0, _close(fd2));
	TEST_CHECK_EQ(0, _lseek(fd, 0, SEEK_SET));
	TEST_CHECK_EQ(3, _read(fd, buf, 3));

	// Invalid and closed fds fail with EBADF.
	TEST_CHECK(_get_osfhandle(-2) == -1);
	TEST_CHECK_EQ(EBADF, errno);
	int fd3 = _dup(fd);
	TEST_CHECK(fd3 >= 0);
	TEST_CHECK_EQ(0, _close(fd3));
	errno = 0;
	TEST_CHECK(_get_osfhandle(fd3) == -1);
	TEST_CHECK_EQ(EBADF, errno);

	// Standard descriptors map to the standard handles.
	TEST_CHECK(_get_osfhandle(1) != -1);

	// Use the 64-bit entry points explicitly: the plain _utime/_stat names resolve to 32-bit
	// MSVCRT exports at -O0 (libmingw only inlines the 64-bit wrappers when optimising).
	struct __utimbuf64 ub = {1000000000LL, 1000000001LL};
	TEST_CHECK_EQ(0, _utime64(path, &ub));
	struct _stat64 st;
	TEST_CHECK_EQ(0, _stat64(path, &st));
	TEST_CHECK_EQ(1000000000LL, st.st_atime);
	TEST_CHECK_EQ(1000000001LL, st.st_mtime);

	struct __utimbuf64 ub2 = {1100000000LL, 1100000001LL};
	TEST_CHECK_EQ(0, _futime64(fd, &ub2));
	TEST_CHECK_EQ(0, _stat64(path, &st));
	TEST_CHECK_EQ(1100000001LL, st.st_mtime);

	// NULL times mean "now".
	time_t before = time(NULL);
	TEST_CHECK_EQ(0, _utime64(path, NULL));
	TEST_CHECK_EQ(0, _stat64(path, &st));
	TEST_CHECK(st.st_mtime >= before - 60 && st.st_mtime <= before + 60);

	errno = 0;
	TEST_CHECK_EQ(-1, _utime64("msvcrt_fdio_missing.tmp", &ub));
	TEST_CHECK_EQ(ENOENT, errno);
	TEST_CHECK_EQ(0, _close(fd));

	FILE *f = fopen(path, "wb");
	TEST_CHECK(f != NULL);
	FILE *g = freopen(path2, "wb", f);
	TEST_CHECK(g == f);
	TEST_CHECK(fputs("reopened", g) >= 0);
	TEST_CHECK_EQ(0, fclose(g));
	f = fopen(path2, "rb");
	TEST_CHECK(f != NULL);
	TEST_CHECK_EQ(8, fread(buf, 1, 8, f));
	buf[8] = '\0';
	TEST_CHECK_STR_EQ("reopened", buf);
	TEST_CHECK_EQ(0, fclose(f));

	// A failed reopen returns NULL; the host closes the old stream in that case.
	f = fopen(path, "wb");
	TEST_CHECK(f != NULL);
	TEST_CHECK(freopen("msvcrt_fdio_missing_dir/x", "rb", f) == NULL);

	remove(path);
	remove(path2);
	return 0;
}

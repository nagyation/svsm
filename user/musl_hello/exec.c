// SPDX-License-Identifier: MIT
//
// Copyright (c) 2026 Advanced Micro Devices, Inc
//
// Author: Mahmoud Nagy Adam <madam@amd.com>

/*
 * A program built statically against musl that executes itself again with
 * execve(), which the in-SVSM tests run as a user task. The first run checks
 * the errors of execve() and executes itself with an argument and an
 * environment, the second run checks what it got. It exits with 1 if a check
 * fails.
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/auxv.h>
#include <unistd.h>

static int failures;

static void check(int ok, const char *what)
{
	if (!ok) {
		fprintf(stderr, "musl_exec: check failed: %s\n", what);
		failures++;
	}
}

static void check_error(const char *path, int expected, const char *what)
{
	char *const argv[] = { (char *)path, NULL };
	char *const envp[] = { NULL };

	errno = 0;
	check(execve(path, argv, envp) == -1 && errno == expected, what);
}

static int first_run(char *self)
{
	char *const argv[] = { self, "again", NULL };
	char *const envp[] = { "MUSL_EXEC=1", NULL };

	check_error("/musl_exec.none", ENOENT, "execve() of a missing file");
	check_error("/test", EACCES, "execve() of a directory");
	check_error((const char *)1, EFAULT, "execve() of a bad path");
	if (failures)
		return 1;

	/* Flush, as the buffers of this run are gone after execve(). */
	fflush(stdout);
	execve(self, argv, envp);
	fprintf(stderr, "musl_exec: execve() of %s failed: %s\n", self,
		strerror(errno));
	return 1;
}

static int second_run(int argc, char *argv[])
{
	const char *execfn = (const char *)getauxval(AT_EXECFN);
	const char *value = getenv("MUSL_EXEC");

	check(argc == 2 && !strcmp(argv[1], "again"), "argv");
	check(value && !strcmp(value, "1"), "the environment");
	check(execfn && !strcmp(execfn, argv[0]), "AT_EXECFN");
	check(getauxval(AT_RANDOM) != 0, "AT_RANDOM");
	check(printf("Hello again from %s\n", argv[0]) > 0, "printf");
	check(fflush(stdout) == 0, "fflush");

	return failures ? 1 : 0;
}

int main(int argc, char *argv[])
{
	if (argc == 1)
		return first_run(argv[0]);
	return second_run(argc, argv);
}

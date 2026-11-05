// SPDX-License-Identifier: MIT
//
// Copyright (c) 2026 Advanced Micro Devices, Inc
//
// Author: Mahmoud Nagy Adam <madam@amd.com>

/*
 * A hello world built statically against musl, which the in-SVSM tests run
 * as a user task. It also checks what the kernel passed it at the start and
 * the results of its calls, and exits with 1 if any check fails.
 */

#include <stdio.h>
#include <string.h>
#include <sys/auxv.h>

static int failures;

static void check(int ok, const char *what)
{
	if (!ok) {
		fprintf(stderr, "musl_hello: check failed: %s\n", what);
		failures++;
	}
}

int main(int argc, char *argv[], char *envp[])
{
	const char *name = argc > 0 ? strrchr(argv[0], '/') : NULL;

	check(argc == 1, "argc is 1");
	check(name && !strcmp(name, "/musl_hello"), "argv[0] is the path");
	check(envp[0] == NULL, "the environment is empty");
	check(getauxval(AT_PAGESZ) == 4096, "AT_PAGESZ");
	check(getauxval(AT_PHDR) != 0, "AT_PHDR");
	check(getauxval(AT_RANDOM) != 0, "AT_RANDOM");
	check(getauxval(AT_SECURE) == 0, "AT_SECURE");

	check(printf("Hello, world!\n") == 14, "printf");
	check(fflush(stdout) == 0, "fflush");

	return failures ? 1 : 0;
}

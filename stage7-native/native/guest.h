#ifndef GUEST_H
#define GUEST_H
#include <stddef.h>
#include <stdint.h>
#define GUEST_OUTPUT_MAX 4096
#define GUEST_FILE_MAX (16u*1024u*1024u)
typedef struct { uint64_t x0; unsigned steps,calls; int exit_code; size_t output_len; unsigned char output[GUEST_OUTPUT_MAX]; const char *error; } GuestResult;
/* Restricted synthetic static ARM64 Mach-O interpreter. Never executes host code. */
int guest_run(const unsigned char *data,size_t len,unsigned limit,GuestResult *r);
#endif

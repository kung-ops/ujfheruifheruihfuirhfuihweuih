#ifndef LAB_SELFTEST_H
#define LAB_SELFTEST_H
#include "guest.h"
/* Validate a known lab fixture. 0 = failure, 1 = match. */
int lab_check(const unsigned char *data,size_t length,unsigned fixture,GuestResult *result);
#endif

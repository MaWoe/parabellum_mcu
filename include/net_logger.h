#pragma once

#include <stddef.h>

bool getCurrentDateTime(char *out, size_t outSize);
void netLog(const char *msg);
void netLogf(const char *fmt, ...);

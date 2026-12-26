#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "program.h"

typedef enum {
    TARGET_X86_64,
    TARGET_AARCH64
} TargetArch;

typedef struct {
    size_t length;
    size_t capacity;
    uint8_t *ops;
} ByteCode;

TargetArch native_arch(void);
bool parse_target_arch(const char *name, TargetArch *target);
void bytecode_append(ByteCode *bytecode, size_t length, const uint8_t *ops);
ByteCode compile(Program program, TargetArch target);
void bytecode_deinit(ByteCode bytecode);
bool write_executable(ByteCode bytecode, char *path, TargetArch target);

#include "compiler.h"

typedef struct {
    size_t instruction_offset;
    size_t target_index;
} BranchPatch;

static void emit_word(ByteCode *bytecode, uint32_t word) {
    const uint8_t bytes[] = {
        (uint8_t)word,
        (uint8_t)(word >> 8),
        (uint8_t)(word >> 16),
        (uint8_t)(word >> 24)
    };
    bytecode_append(bytecode, sizeof(bytes), bytes);
}

static uint32_t add_imm_w(unsigned rd, unsigned rn, unsigned imm) {
    return 0x11000000 | (imm << 10) | (rn << 5) | rd;
}

static uint32_t add_imm_x(unsigned rd, unsigned rn, unsigned imm) {
    return 0x91000000 | (imm << 10) | (rn << 5) | rd;
}

static uint32_t add_reg_w(unsigned rd, unsigned rn, unsigned rm) {
    return 0x0B000000 | (rm << 16) | (rn << 5) | rd;
}

static uint32_t add_reg_x(unsigned rd, unsigned rn, unsigned rm) {
    return 0x8B000000 | (rm << 16) | (rn << 5) | rd;
}

static uint32_t movz_w(unsigned rd, unsigned imm, unsigned shift) {
    return 0x52800000 | ((shift / 16) << 21) | (imm << 5) | rd;
}

static uint32_t movk_w(unsigned rd, unsigned imm, unsigned shift) {
    return 0x72800000 | ((shift / 16) << 21) | (imm << 5) | rd;
}

static uint32_t movz_x(unsigned rd, unsigned imm) {
    return 0xD2800000 | (imm << 5) | rd;
}

static uint32_t ldrb_w(unsigned rt, unsigned rn) {
    return 0x39400000 | (rn << 5) | rt;
}

static uint32_t strb_w(unsigned rt, unsigned rn) {
    return 0x39000000 | (rn << 5) | rt;
}

static void emit_address(ByteCode *bytecode) {
    emit_word(bytecode, add_reg_x(14, 10, 11));
}

static void emit_shift(ByteCode *bytecode, uint16_t shift) {
    if(shift <= 4095) {
        emit_word(bytecode, add_imm_w(11, 11, shift));
    } else {
        emit_word(bytecode, movz_w(15, shift & 0xFFFF, 0));
        emit_word(bytecode, movk_w(15, shift >> 16, 16));
        emit_word(bytecode, add_reg_w(11, 11, 15));
    }
    emit_word(bytecode, 0x53003C00 | (11 << 5) | 11); // uxth w11, w11
}

ByteCode compile_aarch64(Program program) {
    ByteCode bytecode = { .length = 0, .capacity = 256, .ops = malloc(256) };
    size_t *offsets = malloc((program.length + 1) * sizeof(size_t));
    BranchPatch *patches = malloc(program.length * sizeof(BranchPatch));
    size_t patch_count = 0;

    emit_word(&bytecode, add_imm_x(9, 31, 0));  // mov x9, sp
    emit_word(&bytecode, 0xD14143FF);           // sub sp, sp, #65536
    emit_word(&bytecode, add_imm_x(10, 31, 0)); // mov x10, sp
    emit_word(&bytecode, movz_w(13, 1, 16));    // mov w13, #65536

    size_t clear_loop = bytecode.length;
    emit_word(&bytecode, strb_w(31, 10));                 // strb wzr, [x10]
    emit_word(&bytecode, add_imm_x(10, 10, 1));           // add x10, x10, #1
    emit_word(&bytecode, 0x71000000 | (1 << 10) | (13 << 5) | 13); // subs w13, w13, #1
    int32_t clear_delta = (int32_t)clear_loop - (int32_t)bytecode.length;
    emit_word(&bytecode, 0x54000001 | (((uint32_t)(clear_delta / 4) & 0x7FFFF) << 5)); // b.ne

    emit_word(&bytecode, add_imm_x(10, 31, 0)); // mov x10, sp
    emit_word(&bytecode, movz_w(11, 0, 0));     // mov w11, #0

    for(size_t i = 0; i < program.length; i++) {
        offsets[i] = bytecode.length;
        VmCommand command = program.commands[i];
        if(command.shift != 0) {
            emit_shift(&bytecode, command.shift);
        }

        int64_t target_index;
        switch(command.op) {
            case OP_JRZ:
            case OP_JRNZ:
                emit_address(&bytecode);
                emit_word(&bytecode, ldrb_w(15, 14));
                if(command.op == OP_JRZ) {
                    target_index = (int64_t)i + 1 + command.jump;
                    emit_word(&bytecode, 0x2A0F03EC); // mov w12, w15
                    emit_word(&bytecode, 0x3500004F); // cbnz w15, +8
                } else {
                    target_index = (int64_t)i + command.jump;
                    emit_word(&bytecode, 0x3400004F); // cbz w15, +8
                }
                patches[patch_count++] = (BranchPatch) {
                    .instruction_offset = bytecode.length,
                    .target_index = (size_t)target_index
                };
                emit_word(&bytecode, 0x14000000); // b target
                break;
            case OP_ADD:
                emit_address(&bytecode);
                emit_word(&bytecode, ldrb_w(15, 14));
                emit_word(&bytecode, add_imm_w(15, 15, command.value));
                emit_word(&bytecode, strb_w(15, 14));
                break;
            case OP_SET:
                emit_address(&bytecode);
                emit_word(&bytecode, movz_w(15, command.value, 0));
                emit_word(&bytecode, strb_w(15, 14));
                break;
            case OP_CPY:
                emit_address(&bytecode);
                emit_word(&bytecode, ldrb_w(15, 14));
                emit_word(&bytecode, add_reg_w(15, 15, 12));
                emit_word(&bytecode, strb_w(15, 14));
                break;
            case OP_MUL:
                emit_word(&bytecode, movz_w(16, command.value, 0));
                emit_word(&bytecode, 0x1B107D90); // mul w16, w12, w16
                emit_address(&bytecode);
                emit_word(&bytecode, ldrb_w(15, 14));
                emit_word(&bytecode, add_reg_w(15, 15, 16));
                emit_word(&bytecode, strb_w(15, 14));
                break;
            case OP_PUTC:
                emit_address(&bytecode);
                emit_word(&bytecode, movz_x(0, 1));
                emit_word(&bytecode, 0xAA0E03E1); // mov x1, x14
                emit_word(&bytecode, movz_x(2, 1));
                emit_word(&bytecode, movz_x(8, 64));
                emit_word(&bytecode, 0xD4000001); // svc #0
                break;
            case OP_GETC:
                emit_address(&bytecode);
                emit_word(&bytecode, movz_x(0, 0));
                emit_word(&bytecode, 0xAA0E03E1); // mov x1, x14
                emit_word(&bytecode, movz_x(2, 1));
                emit_word(&bytecode, movz_x(8, 63));
                emit_word(&bytecode, 0xD4000001); // svc #0
                break;
            case OP_END:
                emit_word(&bytecode, add_imm_x(31, 9, 0)); // mov sp, x9
                emit_word(&bytecode, 0xD65F03C0);          // ret
                break;
        }
    }

    offsets[program.length] = bytecode.length;
    for(size_t i = 0; i < patch_count; i++) {
        BranchPatch patch = patches[i];
        int64_t delta = (int64_t)offsets[patch.target_index] - (int64_t)patch.instruction_offset;
        uint32_t instruction = 0x14000000 | ((uint32_t)(delta / 4) & 0x03FFFFFF);
        bytecode.ops[patch.instruction_offset] = (uint8_t)instruction;
        bytecode.ops[patch.instruction_offset + 1] = (uint8_t)(instruction >> 8);
        bytecode.ops[patch.instruction_offset + 2] = (uint8_t)(instruction >> 16);
        bytecode.ops[patch.instruction_offset + 3] = (uint8_t)(instruction >> 24);
    }

    free(patches);
    free(offsets);
    return bytecode;
}

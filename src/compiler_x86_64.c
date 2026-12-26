#include "compiler.h"

#define emit(...) { \
    const uint8_t ops[] = { __VA_ARGS__ }; \
    bytecode_append(&bytecode, sizeof(ops), ops); \
}

#define imm8(value) ((uint32_t)(value) & 0xFF)
#define imm16(value) imm8(value), imm8((uint32_t)(value) >> 8)
#define imm32(value) imm16(value), imm16((uint32_t)(value) >> 16)

static const size_t X86_64_WEIGHTS[] = {
    10, // OP_JRZ
    9,  // OP_JRNZ
    3,  // OP_ADD
    3,  // OP_SET
    2,  // OP_CPY
    5,  // OP_MUL
    6,  // OP_PUTC
    6,  // OP_GETC
    4,  // OP_END
};

static size_t command_weight(VmCommand command) {
    return X86_64_WEIGHTS[command.op] + (command.shift != 0 ? 5 : 0);
}

ByteCode compile_x86_64(Program program) {
    ByteCode bytecode = { .length = 0, .capacity = 256, .ops = malloc(256) };
    size_t *offsets = malloc((program.length + 1) * sizeof(size_t));
    offsets[0] = 0;
    for(size_t i = 0; i < program.length; i++) {
        offsets[i + 1] = offsets[i] + command_weight(program.commands[i]);
    }

    emit(
        /* mov $65536, %ecx         */  0xB9, imm32(65536),
        /* mov %rsp, %r10           */  0x49, 0x89, 0xE2,
        /* sub %rcx, %rsp           */  0x48, 0x29, 0xCC,
        /* xor %eax, %eax           */  0x31, 0xC0,
        /* mov %rsp, %rsi           */  0x48, 0x89, 0xE6,
        /* xorw %sp, %sp            */  0x66, 0x31, 0xE4,
        /* mov $1, %edx             */  0xBA, imm32(1),
        /* mov %rsp, %rdi           */  0x48, 0x89, 0xE7,
        /* rep stosb                */  0xF3, 0xAA
    )

    for(size_t i = 0; i < program.length; i++) {
        VmCommand command = program.commands[i];
        if(command.shift != 0) {
            emit(
                /* addw imm16, %si          */  0x66, 0x81, 0xC6, imm16(command.shift)
            )
        }

        int64_t target_index;
        int32_t displacement;
        switch(command.op) {
            case OP_JRZ:
                target_index = (int64_t)i + 1 + command.jump;
                displacement = (int32_t)(offsets[target_index] - offsets[i + 1]);
                emit(
                    /* xor %ecx, %ecx           */  0x31, 0xC9,
                    /* orb (%rsi), %cl          */  0x0A, 0x0E,
                    /* jrz imm32                */  0x0F, 0x84, imm32(displacement)
                )
                break;
            case OP_JRNZ:
                target_index = (int64_t)i + command.jump;
                displacement = (int32_t)(offsets[target_index] - offsets[i + 1]);
                emit(
                    /* testb $255, (%rsi)       */  0xF6, 0x06, imm8(255),
                    /* jrnz imm32               */  0x0F, 0x85, imm32(displacement)
                )
                break;
            case OP_ADD:
                emit(
                    /* addb imm8, (%rsi)        */  0x80, 0x06, imm8(command.value)
                )
                break;
            case OP_SET:
                emit(
                    /* movb imm8, (%rsi)        */  0xC6, 0x06, imm8(command.value)
                )
                break;
            case OP_CPY:
                emit(
                    /* addb %cl, (%rsi)         */  0x00, 0x0E
                )
                break;
            case OP_MUL:
                emit(
                    /* imulb imm8, %ecx, %eax   */  0x6B, 0xC1, imm8(command.value),
                    /* addb %al, (%rsi)         */  0x00, 0x06
                )
                break;
            case OP_PUTC:
                emit(
                    /* mov %edx, %eax           */  0x89, 0xD0,
                    /* mov %edx, %edi           */  0x89, 0xD7,
                    /* syscall                  */  0x0F, 0x05
                )
                break;
            case OP_GETC:
                emit(
                    /* xor %eax, %eax           */  0x31, 0xC0,
                    /* xor %edi, %edi           */  0x31, 0xFF,
                    /* syscall                  */  0x0F, 0x05
                )
                break;
            case OP_END:
                emit(
                    /* mov %r10, %rsp           */  0x4C, 0x89, 0xD4,
                    /* ret                      */  0xC3
                )
                break;
        }
    }

    free(offsets);
    return bytecode;
}

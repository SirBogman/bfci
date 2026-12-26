#include <elf.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "compiler.h"

ByteCode compile_x86_64(Program program);
ByteCode compile_aarch64(Program program);

void bytecode_append(ByteCode *bytecode, size_t length, const uint8_t *ops) {
    size_t required = bytecode->length + length;
    if(required > bytecode->capacity) {
        size_t capacity = bytecode->capacity == 0 ? 256 : bytecode->capacity;
        while(capacity < required) {
            capacity += 256;
        }
        bytecode->ops = realloc(bytecode->ops, capacity * sizeof(uint8_t));
        bytecode->capacity = capacity;
    }

    memcpy(&bytecode->ops[bytecode->length], ops, length);
    bytecode->length += length;
}

void bytecode_deinit(ByteCode bytecode) {
    free(bytecode.ops);
}

TargetArch native_arch(void) {
#if defined(__x86_64__)
    return TARGET_X86_64;
#elif defined(__aarch64__)
    return TARGET_AARCH64;
#else
#error "bfci supports only x86_64 and aarch64 Linux hosts"
#endif
}

bool parse_target_arch(const char *name, TargetArch *target) {
    if(strcmp(name, "x86_64") == 0) {
        *target = TARGET_X86_64;
        return true;
    }
    if(strcmp(name, "aarch64") == 0) {
        *target = TARGET_AARCH64;
        return true;
    }
    return false;
}

ByteCode compile(Program program, TargetArch target) {
    switch(target) {
        case TARGET_X86_64:
            return compile_x86_64(program);
        case TARGET_AARCH64:
            return compile_aarch64(program);
        default:
            abort();
    }
}

bool write_executable(ByteCode bytecode, char *path, TargetArch target) {
    static const uint8_t x86_entry_ops[] = {
        0xE8, 0x09, 0x00, 0x00, 0x00,
        0xB8, 0x3C, 0x00, 0x00, 0x00,
        0x31, 0xFF,
        0x0F, 0x05
    };
    static const uint8_t aarch64_entry_ops[] = {
        0x04, 0x00, 0x00, 0x94,
        0x00, 0x00, 0x80, 0xD2,
        0xA8, 0x0B, 0x80, 0xD2,
        0x01, 0x00, 0x00, 0xD4
    };

    const uint8_t *entry_ops;
    size_t entry_length;
    Elf64_Half machine;
    switch(target) {
        case TARGET_X86_64:
            entry_ops = x86_entry_ops;
            entry_length = sizeof(x86_entry_ops);
            machine = EM_X86_64;
            break;
        case TARGET_AARCH64:
            entry_ops = aarch64_entry_ops;
            entry_length = sizeof(aarch64_entry_ops);
            machine = EM_AARCH64;
            break;
        default:
            return false;
    }

    const Elf64_Addr vaddr = 0x800000;
    const Elf64_Off hsize = sizeof(Elf64_Ehdr) + sizeof(Elf64_Phdr);
    const Elf64_Xword filesz = hsize + entry_length + bytecode.length;

    Elf64_Ehdr fileheader = {
        .e_ident = { ELFMAG0, ELFMAG1, ELFMAG2, ELFMAG3, ELFCLASS64, ELFDATA2LSB, EV_CURRENT, ELFOSABI_NONE, 0 },
        .e_type = ET_EXEC,
        .e_machine = machine,
        .e_version = EV_CURRENT,
        .e_entry = vaddr + hsize,
        .e_phoff = sizeof(Elf64_Ehdr),
        .e_shoff = 0,
        .e_flags = 0,
        .e_ehsize = sizeof(Elf64_Ehdr),
        .e_phentsize = sizeof(Elf64_Phdr),
        .e_phnum = 1,
        .e_shentsize = sizeof(Elf64_Shdr),
        .e_shnum = 0,
        .e_shstrndx = SHN_UNDEF
    };
    Elf64_Phdr progheader = {
        .p_type = PT_LOAD,
        .p_flags = PF_R | PF_X,
        .p_offset = 0,
        .p_vaddr = vaddr,
        .p_paddr = vaddr,
        .p_filesz = filesz,
        .p_memsz = filesz,
        .p_align = 0x1000
    };

    FILE *fp = fopen(path, "w");
    if(fp == NULL) {
        return false;
    }

    bool success =
        fwrite(&fileheader, sizeof(Elf64_Ehdr), 1, fp) == 1 &&
        fwrite(&progheader, sizeof(Elf64_Phdr), 1, fp) == 1 &&
        fwrite(entry_ops, sizeof(uint8_t), entry_length, fp) == entry_length &&
        fwrite(bytecode.ops, sizeof(uint8_t), bytecode.length, fp) == bytecode.length;
    if(fclose(fp) != 0) {
        success = false;
    }
    if(!success) {
        return false;
    }

    return chmod(path, 0744) == 0;
}

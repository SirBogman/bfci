#include <string.h>

#include "compiler.h"
#include "program.h"

Program program_init() {
    Program program = { .length = 0, .capacity = 8, .weight = 0, .commands = malloc(8 * sizeof(VmCommand)) };
    return program;
}

void program_deinit(Program program) {
    free(program.commands);
}

void program_concat(Program *program, Program subprog) {
    if(program->length + subprog.length > program->capacity) {
        program->capacity += subprog.length;
        program->commands = realloc(program->commands, program->capacity * sizeof(VmCommand));
    }
    memcpy(&program->commands[program->length], subprog.commands, subprog.length * sizeof(VmCommand));
    program->length += subprog.length;
    program->weight += subprog.weight;
}

void program_append(Program *program, VmCommand command) {
    if(program->length + 1 > program->capacity) {
        program->capacity += 8;
        program->commands = realloc(program->commands, program->capacity * sizeof(VmCommand));
    }
    program->commands[program->length] = command;
    program->length++;
    program->weight += bytecode_weight(command);
}

void program_drop_first_if_unreferenced(Program *program, bool interpret) {
    if(program->length > 0) {
        VmCommand first = program->commands[0];
        int64_t offset = interpret ? 1 : (int64_t)bytecode_weight(first);
        for(size_t i = 1; i < program->length; i++) {
            VmCommand command = program->commands[i];
            int64_t weight = interpret ? 1 : (int64_t)bytecode_weight(command);
            if((command.op == OP_JRNZ && offset + command.jump == 0) ||
               (command.op == OP_JRZ && offset + weight + command.jump == 0)) {
                // A back edge must still execute the first test to refresh the cached cell value.
                return;
            }
            offset += weight;
        }
        program->length--;
        program->weight -= bytecode_weight(first);
        memmove(program->commands, &program->commands[1], program->length * sizeof(VmCommand));
    }
}

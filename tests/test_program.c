#include <stdio.h>

#include "../src/compiler.h"

static bool check_back_edge(const char *name, bool interpret, int32_t jump, bool keep_test) {
    Program program = program_init();
    VmCommand redundant_test = { .op = OP_JRZ };
    VmCommand body_command = { .op = OP_ADD };
    VmCommand back_edge = { .op = OP_JRNZ, .jump = jump };
    program_append(&program, redundant_test);
    program_append(&program, body_command);
    program_append(&program, back_edge);

    program_drop_first_if_unreferenced(&program, interpret);
    size_t expected_length = keep_test ? 3 : 2;
    bool passed =
        program.length == expected_length &&
        program.commands[0].op == (keep_test ? OP_JRZ : OP_ADD) &&
        program.commands[expected_length - 1].op == OP_JRNZ &&
        program.commands[expected_length - 1].jump == jump;
    if(!passed) {
        fprintf(stderr, "FAIL %s: expected the leading test to be %s and the jump unchanged\n",
            name, keep_test ? "retained" : "removed");
    }

    program_deinit(program);
    return passed;
}

int main(void) {
    bool passed = true;
    passed &= check_back_edge("interpreter back edge to leading test", true, -2, true);
    passed &= check_back_edge("compiled back edge to leading test", false, -13, true);
    passed &= check_back_edge("interpreter back edge to loop body", true, -1, false);
    passed &= check_back_edge("compiled back edge to loop body", false, -3, false);

    if(!passed) {
        return 1;
    }

    printf("PASS nested-loop leading-test elimination unit tests\n");
    return 0;
}

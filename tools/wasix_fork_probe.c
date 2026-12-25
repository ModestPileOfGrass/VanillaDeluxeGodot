// Check whether WASIX fork preserves a live C stack and gives parent/child independent memory.
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile uint32_t process_copy = 0x31415926;

__attribute__((noinline)) static int fork_with_live_stack(void) {
    volatile uint32_t stack_cells[256];
    for (uint32_t i = 0; i < 256; i++) stack_cells[i] = 0x9e3779b9u * (i + 17);

    const pid_t child = fork();
    if (child < 0) {
        perror("fork");
        return 1;
    }
    if (child == 0) {
        for (uint32_t i = 0; i < 256; i++)
            if (stack_cells[i] != 0x9e3779b9u * (i + 17)) _exit(20);
        stack_cells[37] = 0;
        process_copy = 0;
        _exit(0);
    }

    int status = 0;
    if (waitpid(child, &status, 0) != child) {
        perror("waitpid");
        return 2;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "child did not preserve its stack (status=%d)\n", status);
        return 3;
    }
    if (stack_cells[37] != 0x9e3779b9u * (37 + 17) || process_copy != 0x31415926) {
        fputs("child memory writes leaked into the parent\n", stderr);
        return 4;
    }
    return 0;
}

int main(void) {
    const int result = fork_with_live_stack();
    if (result) return result;
    puts("WASIX fork preserved a live stack and isolated parent memory");
    return 0;
}

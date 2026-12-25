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

    int control[2];
    if (pipe(control) != 0) {
        perror("pipe");
        return 1;
    }
    const pid_t child = fork();
    if (child < 0) {
        perror("fork");
        close(control[0]);
        close(control[1]);
        return 2;
    }
    if (child == 0) {
        close(control[1]);
        char resume;
        if (read(control[0], &resume, 1) != 1) _exit(20);
        for (uint32_t i = 0; i < 256; i++)
            if (stack_cells[i] != 0x9e3779b9u * (i + 17)) _exit(21);
        if (process_copy != 0x31415926) _exit(22);
        stack_cells[37] = 0;
        process_copy = 0;
        _exit(0);
    }

    close(control[0]);
    stack_cells[37] = 0xabcdef01;
    process_copy = 0xdeadbeef;
    const char resume = 1;
    if (write(control[1], &resume, 1) != 1) {
        perror("write");
        close(control[1]);
        return 3;
    }
    close(control[1]);
    int status = 0;
    if (waitpid(child, &status, 0) != child) {
        perror("waitpid");
        return 4;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "child did not preserve its stack (status=%d)\n", status);
        return 5;
    }
    if (stack_cells[37] != 0xabcdef01 || process_copy != 0xdeadbeef) {
        fputs("child memory writes leaked into the parent\n", stderr);
        return 6;
    }
    return 0;
}

int main(void) {
    const int result = fork_with_live_stack();
    if (result) return result;
    puts("WASIX fork preserved a live stack and isolated parent memory");
    return 0;
}

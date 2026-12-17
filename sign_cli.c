#include <stdio.h>

int check_sign(int num) {
    int status = 0;

    __asm__ __volatile__ (
        "testl %1, %1\n\t"
        "js 1f\n\t"
        "jz 2f\n\t"
        "movl $1, %0\n\t"
        "jmp 3f\n"
        "1:\n\t"
        "movl $-1, %0\n\t"
        "jmp 3f\n"
        "2:\n\t"
        "movl $0, %0\n"
        "3:\n\t"
        : "=r" (status)
        : "r" (num)
        : "cc"
    );

    return status;
}

int main(void) {
    int value = 0;

    printf("Enter an integer: ");
    if (scanf("%d", &value) != 1) {
        printf("Invalid input.\n");
        return 1;
    }

    int result = check_sign(value);

    if (result > 0) {
        printf("%d is positive (+ve).\n", value);
    } else if (result < 0) {
        printf("%d is negative (-ve).\n", value);
    } else {
        printf("%d is zero.\n", value);
    }

    return 0;
}

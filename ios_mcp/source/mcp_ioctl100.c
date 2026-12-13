#include "imports.h"
#include "menu.h"

static int threadStarted = 0;
static uint8_t threadStack[0x1000] __attribute__((aligned(0x20)));

int MCP_ioctl100_patch(void* msg)
{
    printf("MCP_ioctl100_patch %p\n", msg);

    if (threadStarted == 0) {
        threadStarted = -1;

        int priority = IOS_GetThreadPriority(0);

        if (priority < 0) {
            printf("Cannot get thread priority: %x\n", priority);
            threadStarted = 0;
            return 29;
        }

        int tid = IOS_CreateThread(
            menuThread, NULL,
            threadStack + sizeof(threadStack),
            sizeof(threadStack), priority, 1
        );

        if (tid < 0) {
            printf("Cannot create menu thread: %x\n", tid);
            threadStarted = 0;
            return 29;
        }

        int res = IOS_StartThread(tid);

        if (res != 0) {
            printf("Cannot start menu thread: %x\n", res);

            int cancel = IOS_CancelThread(tid, 0);

            if (cancel == 0) {
                threadStarted = 0;
            } else {
                printf("Cannot cancel menu thread: %x\n", cancel);
            }

            return 29;
        }

        threadStarted = 1;
    }

    return 29;
}

#include "bsp.h"
#include "imports.h"

static void* allocIobuf()
{
    void* ptr = IOS_HeapAlloc(CROSS_PROCESS_HEAP_ID, 0x260);

    if (ptr) memset(ptr, 0, 0x260);

    return ptr;
}

static void freeIobuf(void* ptr)
{
    IOS_HeapFree(CROSS_PROCESS_HEAP_ID, ptr);
}

int bspWrite(const char* entity, uint32_t instance, const char* attribute, uint32_t size, const void* buffer)
{
    if (!entity || !attribute || !buffer ||
        size == 0 || size > 0x260 - 0x48)
        return -1;

    int handle = IOS_Open("/dev/bsp", 0);
    if (handle < 0) {
        return handle;
    }

    uint32_t* buf = (uint32_t*) allocIobuf();
    if (!buf) {
        IOS_Close(handle);
        return -1;
    }

    strncpy((char*) buf, entity, 0x20);
    buf[8] = instance;
    strncpy((char*) (buf + 9), attribute, 0x20);
    buf[17] = size;
    memcpy((char*) (buf + 18), buffer, size);

    int res = IOS_Ioctl(handle, 6, buf, 0x48 + size, NULL, 0);

    freeIobuf(buf);

    int close_result = IOS_Close(handle);

    if (res >= 0 && close_result != 0)
        return -1;

    return res;
}

#pragma once

#include <stdint.h>
#include <stdio.h>

#define LOCAL_PROCESS_HEAP_ID 0xcafe
#define CROSS_PROCESS_HEAP_ID 0xcaff

typedef struct {
    void* ptr;
    uint32_t len;
    uint32_t paddr;
} IOSVec_t;

typedef enum BSPHardwareVersions {
    BSP_HARDWARE_VERSION_UNKNOWN                    = 0x00000000,
    BSP_HARDWARE_VERSION_HOLLYWOOD_ENG_SAMPLE_1     = 0x00000001,
    BSP_HARDWARE_VERSION_HOLLYWOOD_ENG_SAMPLE_2     = 0x10000001,
    BSP_HARDWARE_VERSION_HOLLYWOOD_PROD_FOR_WII     = 0x10100001,
    BSP_HARDWARE_VERSION_HOLLYWOOD_CORTADO          = 0x10100008,
    BSP_HARDWARE_VERSION_HOLLYWOOD_CORTADO_ESPRESSO = 0x1010000C,
    BSP_HARDWARE_VERSION_BOLLYWOOD                  = 0x20000001,
    BSP_HARDWARE_VERSION_BOLLYWOOD_PROD_FOR_WII     = 0x20100001,
    BSP_HARDWARE_VERSION_LATTE_A11_EV               = 0x21100010,
    BSP_HARDWARE_VERSION_LATTE_A11_CAT              = 0x21100020,
    BSP_HARDWARE_VERSION_LATTE_A12_EV               = 0x21200010,
    BSP_HARDWARE_VERSION_LATTE_A12_CAT              = 0x21200020,
    BSP_HARDWARE_VERSION_LATTE_A2X_EV               = 0x22100010,
    BSP_HARDWARE_VERSION_LATTE_A2X_CAT              = 0x22100020,
    BSP_HARDWARE_VERSION_LATTE_A3X_EV               = 0x23100010,
    BSP_HARDWARE_VERSION_LATTE_A3X_CAT              = 0x23100020,
    BSP_HARDWARE_VERSION_LATTE_A3X_CAFE             = 0x23100028,
    BSP_HARDWARE_VERSION_LATTE_A4X_EV               = 0x24100010,
    BSP_HARDWARE_VERSION_LATTE_A4X_CAT              = 0x24100020,
    BSP_HARDWARE_VERSION_LATTE_A4X_CAFE             = 0x24100028,
    BSP_HARDWARE_VERSION_LATTE_A5X_EV               = 0x25100010,
    BSP_HARDWARE_VERSION_LATTE_A5X_EV_Y             = 0x25100011,
    BSP_HARDWARE_VERSION_LATTE_A5X_CAT              = 0x25100020,
    BSP_HARDWARE_VERSION_LATTE_A5X_CAFE             = 0x25100028,
    BSP_HARDWARE_VERSION_LATTE_B1X_EV               = 0x26100010,
    BSP_HARDWARE_VERSION_LATTE_B1X_EV_Y             = 0x26100011,
    BSP_HARDWARE_VERSION_LATTE_B1X_CAT              = 0x26100020,
    BSP_HARDWARE_VERSION_LATTE_B1X_CAFE             = 0x26100028,
} BSPHardwareVersions;

int bspGetHardwareVersion(uint32_t* version);

int bspInit(const char* entity, uint32_t instance, const char* attribute, uint32_t size, const void* buffer);
int bspWrite(const char* entity, uint32_t instance, const char* attribute, uint32_t size, const void* buffer);
int bspRead(const char* entity, uint32_t instance, const char* attribute, uint32_t size, void* buffer);

int IOS_CreateThread(int (*fun)(void* arg), void* arg, void* stack_top, uint32_t stacksize, int priority, uint32_t flags);
int IOS_CancelThread(int threadid, int return_value);
int IOS_StartThread(int threadid);
int IOS_GetThreadPriority(int threadid);

int IOS_ReadOTP(int index, void* buffer, uint32_t size);

void* IOS_HeapAlloc(uint32_t heap, uint32_t size);
void* IOS_HeapAllocAligned(uint32_t heap, uint32_t size, uint32_t alignment);
void IOS_HeapFree(uint32_t heap, void* ptr);

int IOS_Open(const char* device, int mode);
int IOS_Close(int fd);
int IOS_Ioctl(int fd, uint32_t request, void* input_buffer, uint32_t input_buffer_len, void* output_buffer, uint32_t output_buffer_len);
int IOS_Ioctlv(int fd, uint32_t request, uint32_t vector_count_in, uint32_t vector_count_out, IOSVec_t* vector);

void IOS_Shutdown(int reset);
int IOS_Syscall0x81(int type, uint32_t address, uint32_t value);

#ifndef BOOTINFO_H
#define BOOTINFO_H

typedef unsigned char      u8;
typedef unsigned short     u16;
typedef unsigned int       u32;
typedef unsigned long long u64;
typedef signed int         i32;

#define BOOTINFO_MAGIC 0x58424F4F54494E46ULL /* "XBOOTINF" */

typedef struct {
    u32 type;
    u32 pad;
    u64 physical_start;
    u64 virtual_start;
    u64 number_of_pages;
    u64 attributes;
} BootMemoryDescriptor;

typedef struct {
    u64 magic;
    u64 framebuffer_base;
    u64 framebuffer_size;
    u32 horizontal_resolution;
    u32 vertical_resolution;
    u32 pixels_per_scanline;
    u32 pixel_format;
    u64 memory_map;
    u64 memory_map_size;
    u64 memory_descriptor_size;
    u32 memory_descriptor_version;
    u32 reserved;
    u64 rsdp;
    u64 kernel_image_base;
    u64 kernel_image_size;
} BootInfo;

#endif

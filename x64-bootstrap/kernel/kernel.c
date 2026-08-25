#include "bootinfo.h"

#define NULL ((void*)0)
#define COM1 0x3f8
#define PAGE_SIZE 4096ULL
#define EfiConventionalMemory 7U

void __outbyte(u16, u8);
void __outword(u16, u16);
void __outdword(u16, unsigned long);
u8 __inbyte(u16);
u16 __inword(u16);
unsigned long __indword(u16);
void __cpuid(int[4], int);
void __lidt(void*);
void _enable(void);
void _disable(void);
void __halt(void);
#pragma intrinsic(__outbyte,__outword,__outdword,__inbyte,__inword,__indword,__cpuid,__lidt,_enable,_disable,__halt)

extern void* isr_stub_table[48];
extern u16 read_cs(void);

#pragma pack(push,1)
typedef struct { u16 offset_low; u16 selector; u8 ist; u8 attributes; u16 offset_mid; u32 offset_high; u32 zero; } IdtEntry;
typedef struct { u16 limit; u64 base; } Idtr;
#pragma pack(pop)

typedef struct {
    u64 r15,r14,r13,r12,r11,r10,r9,r8;
    u64 rdi,rsi,rbp,rbx,rdx,rcx,rax;
    u64 vector,error,rip,cs,rflags;
} InterruptFrame;

typedef struct { u64 next; u64 end; } FreeRegion;

static IdtEntry idt[256];
static FreeRegion free_regions[128];
static u32 free_region_count;
static volatile u64 ticks;
static volatile u32* framebuffer;
static u32 fb_width,fb_height,fb_stride,fb_format;

static void io_wait(void) { __outbyte(0x80,0); }

static void serial_init(void) {
    __outbyte(COM1+1,0x00); __outbyte(COM1+3,0x80);
    __outbyte(COM1+0,0x01); __outbyte(COM1+1,0x00);
    __outbyte(COM1+3,0x03); __outbyte(COM1+2,0xc7); __outbyte(COM1+4,0x0b);
}
static void serial_char(char c) {
    u32 timeout=1000000;
    if(c=='\n') serial_char('\r');
    while(timeout-- && ((__inbyte(COM1+5)&0x20)==0)) { }
    __outbyte(COM1,(u8)c);
}
static void serial_str(const char* s) { while(*s) serial_char(*s++); }
static void serial_hex(u64 n) {
    static const char h[]="0123456789ABCDEF"; i32 shift;
    serial_str("0x"); for(shift=60;shift>=0;shift-=4) serial_char(h[(n>>(u32)shift)&15]);
}
static void serial_dec(u64 n) {
    char b[21]; u32 i=0;
    if(!n) { serial_char('0'); return; }
    while(n) { b[i++]=(char)('0'+n%10); n/=10; }
    while(i) serial_char(b[--i]);
}

static void framebuffer_banner(void) {
    u32 x,y,color;
    if(!framebuffer || !fb_width || !fb_height) return;
    for(y=0;y<32 && y<fb_height;y++) for(x=0;x<fb_width;x++) {
        color=(x<fb_width/3)?0x002050d0U:(x<(fb_width*2)/3?0x0018a058U:0x00d09020U);
        if(fb_format==0) color=((color&0xff)<<16)|(color&0xff00)|((color>>16)&0xff);
        framebuffer[(u64)y*fb_stride+x]=color;
    }
}

static void idt_set(u32 vector, void* handler, u16 code_selector) {
    u64 p=(u64)handler; IdtEntry* e=&idt[vector];
    e->offset_low=(u16)p; e->selector=code_selector; e->ist=0; e->attributes=0x8e;
    e->offset_mid=(u16)(p>>16); e->offset_high=(u32)(p>>32); e->zero=0;
}
static void idt_init(void) {
    Idtr r; u32 i; u16 code_selector=read_cs();
    for(i=0;i<256;i++) { idt[i].offset_low=0; idt[i].selector=0; idt[i].ist=0; idt[i].attributes=0; idt[i].offset_mid=0; idt[i].offset_high=0; idt[i].zero=0; }
    for(i=0;i<48;i++) idt_set(i,isr_stub_table[i],code_selector);
    r.limit=(u16)(sizeof(idt)-1); r.base=(u64)&idt[0]; __lidt(&r);
}

static void pic_remap(void) {
    __outbyte(0x20,0x11); io_wait(); __outbyte(0xa0,0x11); io_wait();
    __outbyte(0x21,0x20); io_wait(); __outbyte(0xa1,0x28); io_wait();
    __outbyte(0x21,0x04); io_wait(); __outbyte(0xa1,0x02); io_wait();
    __outbyte(0x21,0x01); io_wait(); __outbyte(0xa1,0x01); io_wait();
    __outbyte(0x21,0xf8); __outbyte(0xa1,0xff);
}
static void pit_init(void) { u16 divisor=(u16)(1193182U/100U); __outbyte(0x43,0x36); __outbyte(0x40,(u8)divisor); __outbyte(0x40,(u8)(divisor>>8)); }
static void pic_eoi(u32 vector) { if(vector>=40) __outbyte(0xa0,0x20); __outbyte(0x20,0x20); }

static char key_from_set1(u8 s) {
    static const char map[58]={0,0,'1','2','3','4','5','6','7','8','9','0','-','=',0,'\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',0,'a','s','d','f','g','h','j','k','l',';',39,'`',0,'\\','z','x','c','v','b','n','m',',','.','/',0,'*',0,' '};
    return s<58?map[s]:0;
}

void interrupt_dispatch(InterruptFrame* f) {
    u32 vector=(u32)f->vector;
    if(vector<32) {
        _disable(); serial_str("\nFATAL CPU EXCEPTION vector="); serial_dec(vector); serial_str(" error="); serial_hex(f->error); serial_str(" rip="); serial_hex(f->rip); serial_char('\n');
        for(;;) __halt();
    }
    if(vector==32) ticks++;
    else if(vector==33) { u8 scan=__inbyte(0x60); if((scan&0x80)==0) { char c=key_from_set1(scan); if(c) serial_char(c); } }
    if(vector>=32 && vector<=47) pic_eoi(vector);
}

static u32 pci_read32(u8 bus,u8 dev,u8 fun,u8 offset) {
    u32 address=0x80000000U|((u32)bus<<16)|((u32)dev<<11)|((u32)fun<<8)|(offset&0xfc);
    __outdword(0xcf8,address); return __indword(0xcfc);
}
static void pci_enumerate(void) {
    u32 bus,dev,fun,found=0;
    serial_str("PCI devices (legacy config I/O):\n");
    for(bus=0;bus<256;bus++) for(dev=0;dev<32;dev++) {
        u32 id0=pci_read32((u8)bus,(u8)dev,0,0); u32 functions;
        if((id0&0xffff)==0xffff) continue;
        functions=((pci_read32((u8)bus,(u8)dev,0,0x0c)>>16)&0x80)?8:1;
        for(fun=0;fun<functions;fun++) {
            u32 id=pci_read32((u8)bus,(u8)dev,(u8)fun,0),classreg;
            if((id&0xffff)==0xffff) continue;
            classreg=pci_read32((u8)bus,(u8)dev,(u8)fun,8);
            serial_str("  "); serial_dec(bus); serial_char(':'); serial_dec(dev); serial_char('.'); serial_dec(fun);
            serial_str(" vendor="); serial_hex(id&0xffff); serial_str(" device="); serial_hex(id>>16); serial_str(" class="); serial_hex(classreg>>8); serial_char('\n'); found++;
        }
    }
    serial_str("PCI count: "); serial_dec(found); serial_char('\n');
}

static void memory_init(const BootInfo* info) {
    u64 off,usable_pages=0;
    for(off=0;off+info->memory_descriptor_size<=info->memory_map_size;off+=info->memory_descriptor_size) {
        BootMemoryDescriptor* d=(BootMemoryDescriptor*)(info->memory_map+off);
        if(d->type==EfiConventionalMemory && d->number_of_pages) {
            usable_pages+=d->number_of_pages;
            if(free_region_count<128) { free_regions[free_region_count].next=d->physical_start; free_regions[free_region_count].end=d->physical_start+d->number_of_pages*PAGE_SIZE; free_region_count++; }
        }
    }
    serial_str("Usable physical memory: "); serial_dec(usable_pages*4); serial_str(" KiB in "); serial_dec(free_region_count); serial_str(" regions\n");
}

void* physical_page_alloc(void) {
    u32 i;
    for(i=0;i<free_region_count;i++) if(free_regions[i].next<free_regions[i].end) { u64 p=free_regions[i].next; free_regions[i].next+=PAGE_SIZE; return (void*)p; }
    return NULL;
}

static void cpu_report(void) {
    int r[4]; char vendor[13]; u32 i; __cpuid(r,0);
    *(u32*)&vendor[0]=(u32)r[1]; *(u32*)&vendor[4]=(u32)r[3]; *(u32*)&vendor[8]=(u32)r[2]; vendor[12]=0;
    serial_str("CPU vendor: "); for(i=0;i<12;i++) serial_char(vendor[i]); serial_char('\n');
}

void kernel_main(BootInfo* info) {
    serial_init(); serial_str("\n--- x64-bootstrap kernel ---\n");
    if(!info || info->magic!=BOOTINFO_MAGIC) { serial_str("Bad boot information; halted.\n"); for(;;) __halt(); }
    framebuffer=(volatile u32*)info->framebuffer_base; fb_width=info->horizontal_resolution; fb_height=info->vertical_resolution; fb_stride=info->pixels_per_scanline; fb_format=info->pixel_format;
    framebuffer_banner(); cpu_report();
    serial_str("Kernel image: "); serial_hex(info->kernel_image_base); serial_str(" size="); serial_dec(info->kernel_image_size); serial_char('\n');
    serial_str("Framebuffer: "); serial_dec(fb_width); serial_char('x'); serial_dec(fb_height); serial_str(" base="); serial_hex(info->framebuffer_base); serial_char('\n');
    serial_str("ACPI RSDP: "); serial_hex(info->rsdp); serial_char('\n');
    memory_init(info); pci_enumerate();
    idt_init(); pic_remap(); pit_init();
    serial_str("IDT, PIC, PIT (100 Hz), and PS/2 keyboard active. Type here: ");
    _enable();
    for(;;) __halt();
}

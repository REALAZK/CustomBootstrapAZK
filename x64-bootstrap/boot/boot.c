#include "bootinfo.h"

#define EFIAPI
#define NULL ((void*)0)
#define EFI_SUCCESS 0ULL
#define EFI_BUFFER_TOO_SMALL 0x8000000000000005ULL
#define EFI_INVALID_PARAMETER 0x8000000000000002ULL
#define EFI_ERROR(x) (((x) >> 63) != 0)
#define EfiLoaderData 2U
#define AllocateAnyPages 0U
#define EFI_FILE_MODE_READ 1ULL

typedef u64 UINTN;
typedef u64 EFI_STATUS;
typedef void* EFI_HANDLE;
typedef u16 CHAR16;

typedef struct { u32 a; u16 b; u16 c; u8 d[8]; } EFI_GUID;
typedef struct { u64 signature; u32 revision; u32 header_size; u32 crc32; u32 reserved; } EFI_TABLE_HEADER;

typedef struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;
struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    void* Reset;
    EFI_STATUS (EFIAPI *OutputString)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL*, const CHAR16*);
};

typedef struct EFI_FILE_PROTOCOL EFI_FILE_PROTOCOL;
struct EFI_FILE_PROTOCOL {
    u64 Revision;
    EFI_STATUS (EFIAPI *Open)(EFI_FILE_PROTOCOL*, EFI_FILE_PROTOCOL**, CHAR16*, u64, u64);
    EFI_STATUS (EFIAPI *Close)(EFI_FILE_PROTOCOL*);
    void* Delete;
    EFI_STATUS (EFIAPI *Read)(EFI_FILE_PROTOCOL*, UINTN*, void*);
    void* Write;
    void* GetPosition;
    void* SetPosition;
    EFI_STATUS (EFIAPI *GetInfo)(EFI_FILE_PROTOCOL*, EFI_GUID*, UINTN*, void*);
};

typedef struct {
    u64 Revision;
    EFI_STATUS (EFIAPI *OpenVolume)(void*, EFI_FILE_PROTOCOL**);
} EFI_SIMPLE_FILE_SYSTEM_PROTOCOL;

typedef struct {
    u32 Revision;
    EFI_HANDLE ParentHandle;
    void* SystemTable;
    EFI_HANDLE DeviceHandle;
    void* FilePath;
    void* Reserved;
    u32 LoadOptionsSize;
    void* LoadOptions;
    void* ImageBase;
    u64 ImageSize;
    u32 ImageCodeType;
    u32 ImageDataType;
    void* Unload;
} EFI_LOADED_IMAGE_PROTOCOL;

typedef struct { u32 Version; u32 HorizontalResolution; u32 VerticalResolution; u32 PixelFormat; u32 PixelInformation[4]; u32 PixelsPerScanLine; } EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;
typedef struct { u32 MaxMode; u32 Mode; EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* Info; UINTN SizeOfInfo; u64 FrameBufferBase; UINTN FrameBufferSize; } EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;
typedef struct { void* QueryMode; void* SetMode; void* Blt; EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* Mode; } EFI_GRAPHICS_OUTPUT_PROTOCOL;

typedef struct {
    EFI_TABLE_HEADER Hdr;
    void* RaiseTPL; void* RestoreTPL;
    EFI_STATUS (EFIAPI *AllocatePages)(u32,u32,UINTN,u64*);
    void* FreePages;
    EFI_STATUS (EFIAPI *GetMemoryMap)(UINTN*,void*,UINTN*,UINTN*,u32*);
    EFI_STATUS (EFIAPI *AllocatePool)(u32,UINTN,void**);
    EFI_STATUS (EFIAPI *FreePool)(void*);
    void* CreateEvent; void* SetTimer; void* WaitForEvent; void* SignalEvent; void* CloseEvent; void* CheckEvent;
    void* InstallProtocolInterface; void* ReinstallProtocolInterface; void* UninstallProtocolInterface;
    EFI_STATUS (EFIAPI *HandleProtocol)(EFI_HANDLE,EFI_GUID*,void**);
    void* Reserved; void* RegisterProtocolNotify; void* LocateHandle; void* LocateDevicePath; void* InstallConfigurationTable;
    void* LoadImage; void* StartImage; void* Exit; void* UnloadImage;
    EFI_STATUS (EFIAPI *ExitBootServices)(EFI_HANDLE,UINTN);
    void* GetNextMonotonicCount; void* Stall; void* SetWatchdogTimer; void* ConnectController; void* DisconnectController;
    void* OpenProtocol; void* CloseProtocol; void* OpenProtocolInformation; void* ProtocolsPerHandle; void* LocateHandleBuffer;
    EFI_STATUS (EFIAPI *LocateProtocol)(EFI_GUID*,void*,void**);
} EFI_BOOT_SERVICES;

typedef struct { EFI_GUID VendorGuid; void* VendorTable; } EFI_CONFIGURATION_TABLE;
typedef struct {
    EFI_TABLE_HEADER Hdr;
    CHAR16* FirmwareVendor; u32 FirmwareRevision;
    EFI_HANDLE ConsoleInHandle; void* ConIn;
    EFI_HANDLE ConsoleOutHandle; EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* ConOut;
    EFI_HANDLE StandardErrorHandle; EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* StdErr;
    void* RuntimeServices; EFI_BOOT_SERVICES* BootServices;
    UINTN NumberOfTableEntries; EFI_CONFIGURATION_TABLE* ConfigurationTable;
} EFI_SYSTEM_TABLE;

static EFI_GUID gLoadedImage = {0x5b1b31a1,0x9562,0x11d2,{0x8e,0x3f,0x00,0xa0,0xc9,0x69,0x72,0x3b}};
static EFI_GUID gSimpleFs = {0x964e5b22,0x6459,0x11d2,{0x8e,0x39,0x00,0xa0,0xc9,0x69,0x72,0x3b}};
static EFI_GUID gFileInfo = {0x09576e92,0x6d3f,0x11d2,{0x8e,0x39,0x00,0xa0,0xc9,0x69,0x72,0x3b}};
static EFI_GUID gGop = {0x9042a9de,0x23dc,0x4a38,{0x96,0xfb,0x7a,0xde,0xd0,0x80,0x51,0x6a}};
static EFI_GUID gAcpi20 = {0x8868e871,0xe4f1,0x11d3,{0xbc,0x22,0x00,0x80,0xc7,0x3c,0x88,0x81}};
static EFI_GUID gAcpi10 = {0xeb9d2d30,0x2d88,0x11d3,{0x9a,0x16,0x00,0x90,0x27,0x3f,0xc1,0x4d}};

static EFI_BOOT_SERVICES* bs;
static EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* out;

static void mem_copy(void* dst, const void* src, UINTN n) { u8* d=(u8*)dst; const u8* s=(const u8*)src; while(n--) *d++=*s++; }
static void mem_zero(void* dst, UINTN n) { u8* d=(u8*)dst; while(n--) *d++=0; }
static int guid_equal(const EFI_GUID* a,const EFI_GUID* b) { const u8* x=(const u8*)a; const u8* y=(const u8*)b; UINTN i; for(i=0;i<16;i++) if(x[i]!=y[i]) return 0; return 1; }
static void say(const CHAR16* s) { if(out) out->OutputString(out,s); }
static EFI_STATUS fail(const CHAR16* s, EFI_STATUS status) { say(s); return EFI_ERROR(status)?status:EFI_INVALID_PARAMETER; }
static u16 rd16(const u8* p) { return (u16)(p[0]|((u16)p[1]<<8)); }
static u32 rd32(const u8* p) { return (u32)p[0]|((u32)p[1]<<8)|((u32)p[2]<<16)|((u32)p[3]<<24); }
static u64 rd64(const u8* p) { return (u64)rd32(p)|((u64)rd32(p+4)<<32); }

static EFI_STATUS read_kernel(EFI_HANDLE image, void** data, UINTN* size) {
    EFI_LOADED_IMAGE_PROTOCOL* loaded=NULL;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL* fs=NULL;
    EFI_FILE_PROTOCOL *root=NULL,*file=NULL;
    void* info=NULL; UINTN info_size=0, got; EFI_STATUS st;
    st=bs->HandleProtocol(image,&gLoadedImage,(void**)&loaded); if(EFI_ERROR(st)) return st;
    st=bs->HandleProtocol(loaded->DeviceHandle,&gSimpleFs,(void**)&fs); if(EFI_ERROR(st)) return st;
    st=fs->OpenVolume(fs,&root); if(EFI_ERROR(st)) return st;
    st=root->Open(root,&file,(CHAR16*)L"\\kernel.exe",EFI_FILE_MODE_READ,0); if(EFI_ERROR(st)) { root->Close(root); return st; }
    st=file->GetInfo(file,&gFileInfo,&info_size,NULL);
    if(st!=EFI_BUFFER_TOO_SMALL) { file->Close(file); root->Close(root); return st; }
    st=bs->AllocatePool(EfiLoaderData,info_size,&info); if(EFI_ERROR(st)) { file->Close(file); root->Close(root); return st; }
    st=file->GetInfo(file,&gFileInfo,&info_size,info); if(EFI_ERROR(st)) goto done;
    *size=*(u64*)((u8*)info+8);
    st=bs->AllocatePool(EfiLoaderData,*size,data); if(EFI_ERROR(st)) goto done;
    got=*size; st=file->Read(file,&got,*data);
    if(!EFI_ERROR(st) && got!=*size) st=EFI_INVALID_PARAMETER;
done:
    if(info) bs->FreePool(info);
    file->Close(file); root->Close(root);
    return st;
}

static EFI_STATUS load_pe(void* file, UINTN file_size, u64* image_base, u64* image_size, u64* entry) {
    u8* f=(u8*)file; u8* image; u32 peoff,size_image,size_headers,entry_rva,reloc_rva,reloc_size; u64 preferred,base; u16 sections,opt_size,i; EFI_STATUS st;
    if(file_size<0x100 || rd16(f)!=0x5a4d) return EFI_INVALID_PARAMETER;
    peoff=rd32(f+0x3c); if((u64)peoff+264>file_size || rd32(f+peoff)!=0x00004550) return EFI_INVALID_PARAMETER;
    sections=rd16(f+peoff+6); opt_size=rd16(f+peoff+20);
    if(opt_size<160 || rd16(f+peoff+24)!=0x20b || (u64)peoff+24+opt_size+(u64)sections*40>file_size) return EFI_INVALID_PARAMETER;
    entry_rva=rd32(f+peoff+40); preferred=rd64(f+peoff+48); size_image=rd32(f+peoff+80); size_headers=rd32(f+peoff+84);
    reloc_rva=rd32(f+peoff+24+152); reloc_size=rd32(f+peoff+24+156);
    if(!size_image || size_headers>file_size || entry_rva>=size_image) return EFI_INVALID_PARAMETER;
    base=0; st=bs->AllocatePages(AllocateAnyPages,EfiLoaderData,(size_image+4095)/4096,&base); if(EFI_ERROR(st)) return st;
    image=(u8*)(UINTN)base; mem_zero(image,size_image); mem_copy(image,f,size_headers);
    for(i=0;i<sections;i++) {
        u8* sh=f+peoff+24+opt_size+(UINTN)i*40; u32 va=rd32(sh+12), raw_size=rd32(sh+16), raw=rd32(sh+20), virt=rd32(sh+8);
        u32 span=raw_size>virt?raw_size:virt;
        if((u64)va+span>size_image || (u64)raw+raw_size>file_size) return EFI_INVALID_PARAMETER;
        if(raw_size) mem_copy(image+va,f+raw,raw_size);
    }
    if(base!=preferred) {
        i32 delta_hi; u64 delta=base-preferred; u32 pos=0;
        (void)delta_hi;
        if(!reloc_rva || (u64)reloc_rva+reloc_size>size_image) return EFI_INVALID_PARAMETER;
        while(pos<reloc_size) {
            u8* block=image+reloc_rva+pos; u32 page=rd32(block), block_size=rd32(block+4), j,count;
            if(block_size<8 || pos+block_size>reloc_size) return EFI_INVALID_PARAMETER;
            count=(block_size-8)/2;
            for(j=0;j<count;j++) { u16 r=rd16(block+8+j*2); u16 type=r>>12; u32 off=r&0xfff; if(type==10) { if((u64)page+off+8>size_image) return EFI_INVALID_PARAMETER; *(u64*)(image+page+off)+=delta; } else if(type!=0) return EFI_INVALID_PARAMETER; }
            pos+=block_size;
        }
    }
    *image_base=base; *image_size=size_image; *entry=base+entry_rva; return EFI_SUCCESS;
}

static EFI_STATUS acquire_map(void** map, UINTN* capacity, UINTN* used, UINTN* key, UINTN* desc_size, u32* desc_ver) {
    EFI_STATUS st;
    *used=*capacity;
    st=bs->GetMemoryMap(used,*map,key,desc_size,desc_ver);
    if(st==EFI_BUFFER_TOO_SMALL) {
        if(*map) bs->FreePool(*map);
        *capacity=*used+(*desc_size?*desc_size*8:512);
        st=bs->AllocatePool(EfiLoaderData,*capacity,map); if(EFI_ERROR(st)) return st;
        *used=*capacity; st=bs->GetMemoryMap(used,*map,key,desc_size,desc_ver);
    }
    return st;
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE image_handle, EFI_SYSTEM_TABLE* system_table) {
    EFI_STATUS st; void* file=NULL; UINTN file_size=0; u64 kernel_base=0,kernel_size=0,kernel_entry=0;
    EFI_GRAPHICS_OUTPUT_PROTOCOL* gop=NULL; BootInfo* info=NULL; void* map=NULL; UINTN cap=0,map_size=0,map_key=0,desc_size=0; u32 desc_ver=0; UINTN i;
    bs=system_table->BootServices; out=system_table->ConOut;
    say(L"x64-bootstrap: loading kernel...\r\n");
    st=read_kernel(image_handle,&file,&file_size); if(EFI_ERROR(st)) return fail(L"Cannot read \\kernel.exe\r\n",st);
    st=load_pe(file,file_size,&kernel_base,&kernel_size,&kernel_entry); bs->FreePool(file); if(EFI_ERROR(st)) return fail(L"Invalid or unloadable PE32+ kernel\r\n",st);
    st=bs->AllocatePool(EfiLoaderData,sizeof(BootInfo),(void**)&info); if(EFI_ERROR(st)) return fail(L"Cannot allocate BootInfo\r\n",st);
    mem_zero(info,sizeof(*info)); info->magic=BOOTINFO_MAGIC; info->kernel_image_base=kernel_base; info->kernel_image_size=kernel_size;
    if(!EFI_ERROR(bs->LocateProtocol(&gGop,NULL,(void**)&gop)) && gop && gop->Mode && gop->Mode->Info) {
        info->framebuffer_base=gop->Mode->FrameBufferBase; info->framebuffer_size=gop->Mode->FrameBufferSize;
        info->horizontal_resolution=gop->Mode->Info->HorizontalResolution; info->vertical_resolution=gop->Mode->Info->VerticalResolution;
        info->pixels_per_scanline=gop->Mode->Info->PixelsPerScanLine; info->pixel_format=gop->Mode->Info->PixelFormat;
    }
    for(i=0;i<system_table->NumberOfTableEntries;i++) {
        EFI_CONFIGURATION_TABLE* t=&system_table->ConfigurationTable[i];
        if(guid_equal(&t->VendorGuid,&gAcpi20)) { info->rsdp=(u64)(UINTN)t->VendorTable; break; }
        if(!info->rsdp && guid_equal(&t->VendorGuid,&gAcpi10)) info->rsdp=(u64)(UINTN)t->VendorTable;
    }
    say(L"x64-bootstrap: exiting firmware services\r\n");
    for(i=0;i<4;i++) {
        st=acquire_map(&map,&cap,&map_size,&map_key,&desc_size,&desc_ver); if(EFI_ERROR(st)) return fail(L"Cannot obtain UEFI memory map\r\n",st);
        info->memory_map=(u64)(UINTN)map; info->memory_map_size=map_size; info->memory_descriptor_size=desc_size; info->memory_descriptor_version=desc_ver;
        st=bs->ExitBootServices(image_handle,map_key); if(!EFI_ERROR(st)) break;
        if(st!=EFI_INVALID_PARAMETER) return st;
    }
    if(EFI_ERROR(st)) return st;
    ((void (EFIAPI *)(BootInfo*))(UINTN)kernel_entry)(info);
    for(;;) { }
}

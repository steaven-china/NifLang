/* Minimal Mach-O x86_64 generator for macOS */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>

typedef uint64_t u64; typedef uint32_t u32; typedef int32_t i32;

/* Mach-O constants */
#define MH_MAGIC_64 0xfeedfacf
#define MH_EXECUTE  2
#define CPU_TYPE_X86_64  0x01000007
#define CPU_TYPE_ARM64   0x0100000c
#define LC_SEGMENT_64  0x19
#define LC_UNIXTHREAD  0x05
#define VM_PROT_READ   1
#define VM_PROT_EXEC   4

/* x86_64 thread state */
typedef struct {
    u64 rax,rbx,rcx,rdx,rdi,rsi,rbp,rsp,r8,r9,r10,r11,r12,r13,r14,r15,rip,rflags,cs,fs,gs;
} x86_thread_state64_t;

void macho_write(const char *path, unsigned char *code, int len) {
    FILE *f = fopen(path, "wb");
    if (!f) return;

    /* header */
    u32 magic = MH_MAGIC_64;
    u32 cputype = CPU_TYPE_X86_64;
    u32 cpusubtype = 0;
    u32 filetype = MH_EXECUTE;
    u32 ncmds = 2; /* segment + thread */
    u32 sizeofcmds = 0; /* compute later */
    u32 flags = 0;
    
    /* segment command (LC_SEGMENT_64) */
    char segname[16] = "__TEXT\0\0\0\0\0\0\0\0\0\0";
    u64 vmaddr = 0x100000000; /* 4GB base for x86_64 */
    u64 vmsize = (len + 0xfff) & ~0xfff;
    u64 fileoff = 0;
    u64 filesize = len;
    i32 maxprot = 7, initprot = 5; /* RX */
    u32 nsects = 0;
    
    /* thread command (LC_UNIXTHREAD) */
    x86_thread_state64_t state = {0};
    state.rip = vmaddr; /* entry point */
    state.rsp = 0x7fff00000000; /* stack */
    state.rbp = 0;
    
    u32 thread_cmd = LC_UNIXTHREAD;
    u32 thread_size = 16 + sizeof(x86_thread_state64_t);
    u32 flavor = 4; /* x86_THREAD_STATE64 */
    u32 count = sizeof(x86_thread_state64_t) / 4;
    
    /* compute segment command size */
    u32 seg_size = 8 + 72; /* cmd + segname + fields */
    ncmds = 2;
    sizeofcmds = seg_size + thread_size;
    
    /* write header */
    fwrite(&magic, 4, 1, f);
    fwrite(&cputype, 4, 1, f);
    fwrite(&cpusubtype, 4, 1, f);
    fwrite(&filetype, 4, 1, f);
    fwrite(&ncmds, 4, 1, f);
    fwrite(&sizeofcmds, 4, 1, f);
    fwrite(&flags, 4, 1, f);
    fputc(0, f); /* reserved */
    
    /* write segment */
    fwrite(&seg_size, 4, 1, f); /* cmd */
    fwrite(&seg_size, 4, 1, f); /* cmdsize = same for simplicity */
    fwrite(segname, 16, 1, f);
    fwrite(&vmaddr, 8, 1, f);
    fwrite(&vmsize, 8, 1, f);
    fwrite(&fileoff, 8, 1, f);
    fwrite(&filesize, 8, 1, f);
    fwrite(&maxprot, 4, 1, f);
    fwrite(&initprot, 4, 1, f);
    fwrite(&nsects, 4, 1, f);
    u32 flags2 = 0; fwrite(&flags2, 4, 1, f);
    
    /* write thread */
    fwrite(&thread_cmd, 4, 1, f);
    fwrite(&thread_size, 4, 1, f);
    fwrite(&flavor, 4, 1, f);
    fwrite(&count, 4, 1, f);
    fwrite(&state, sizeof(state), 1, f);
    
    /* code */
    fwrite(code, 1, len, f);
    fclose(f);
    chmod(path, 0755);
}

int main() {
    /* exit(42) for macOS x86_64 */
    unsigned char code[] = {
        0x48, 0xc7, 0xc0, 0x01, 0x00, 0x00, 0x02,  /* mov rax, 0x02000001 (exit syscall) */
        0x48, 0xc7, 0xc7, 0x2a, 0x00, 0x00, 0x00,  /* mov rdi, 42 */
        0x0f, 0x05                                      /* syscall */
    };
    macho_write("/tmp/a_mac", code, sizeof(code));
    printf("Generated /tmp/a_mac\n");
    printf("Copy to macOS and: chmod +x a_mac && ./a_mac; echo \$?\n");
    return 0;
}

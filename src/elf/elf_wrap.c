#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>

typedef uint64_t u64; typedef uint32_t u32; typedef uint16_t u16;

typedef struct __attribute__((packed)) {
    unsigned char e_ident[16];
    u16 e_type, e_machine;
    u32 e_version;
    u64 e_entry, e_phoff, e_shoff;
    u32 e_flags;
    u16 e_ehsize, e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx;
} Elf64_Ehdr;

typedef struct __attribute__((packed)) {
    u32 p_type, p_flags;
    u64 p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_align;
} Elf64_Phdr;

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "Usage: elf_wrap <input.o> <output>\n"); return 1; }
    
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "objcopy -O binary -j .text %s /tmp/elf_text.bin 2>/dev/null", argv[1]);
    system(cmd);
    
    FILE *f = fopen("/tmp/elf_text.bin", "rb");
    if (!f) { fprintf(stderr, "No .text section\n"); return 1; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *code = malloc(sz);
    fread(code, 1, sz, f); fclose(f);
    
    u64 text_off = 0x1000, base = 0x400000;
    
    Elf64_Ehdr ehdr = {0};
    memcpy(ehdr.e_ident, "\x7f" "ELF" "\x02\x01\x01\x00", 8);
    ehdr.e_type = 2; ehdr.e_machine = 62; ehdr.e_version = 1;
    ehdr.e_entry = base + text_off;
    ehdr.e_phoff = sizeof(Elf64_Ehdr);
    ehdr.e_ehsize = sizeof(Elf64_Ehdr);
    ehdr.e_phentsize = sizeof(Elf64_Phdr);
    ehdr.e_phnum = 1;
    
    Elf64_Phdr phdr = {0};
    phdr.p_type = 1; phdr.p_flags = 5;
    phdr.p_offset = text_off; phdr.p_vaddr = base + text_off;
    phdr.p_filesz = sz; phdr.p_memsz = sz; phdr.p_align = 0x1000;
    
    FILE *out = fopen(argv[2], "wb");
    fwrite(&ehdr, 1, sizeof(ehdr), out);
    fwrite(&phdr, 1, sizeof(phdr), out);
    long pos = ftell(out);
    while (pos < (long)text_off) { fputc(0, out); pos++; }
    fwrite(code, 1, sz, out);
    fclose(out);
    chmod(argv[2], 0755);
    printf("ELF: %s (%ld bytes)\n", argv[2], sz);
    free(code);
    return 0;
}

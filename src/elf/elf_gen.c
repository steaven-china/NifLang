/* Minimal ELF64 generator for x86_64 — no as, no ld */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>

typedef uint64_t u64; typedef uint32_t u32; typedef uint16_t u16;

#define EI_NIDENT 16
typedef struct { unsigned char e_ident[EI_NIDENT]; u16 e_type,e_machine; u32 e_version; u64 e_entry,e_phoff,e_shoff; u32 e_flags; u16 e_ehsize,e_phentsize,e_phnum,e_shentsize,e_shnum,e_shstrndx; } Elf64_Ehdr;
typedef struct { u32 p_type,p_flags; u64 p_offset,p_vaddr,p_paddr,p_filesz,p_memsz,p_align; } Elf64_Phdr;

#define PT_LOAD 1
#define ET_EXEC 2
#define EM_X86_64 62

/* Write a minimal ELF with given machine code. Returns 0 on success. */
int elf_write(const char *path, unsigned char *code, int code_len, u64 entry_offset) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;

    u64 text_off = 0x1000;
    u64 base = 0x400000;
    u64 entry = base + entry_offset;

    /* ELF Header */
    Elf64_Ehdr ehdr = {0};
    memcpy(ehdr.e_ident, "\x7f" "ELF" "\x02\x01\x01\x00", 8);
    ehdr.e_type = ET_EXEC; ehdr.e_machine = EM_X86_64; ehdr.e_version = 1;
    ehdr.e_entry = entry;
    ehdr.e_phoff = sizeof(Elf64_Ehdr);
    ehdr.e_ehsize = sizeof(Elf64_Ehdr);
    ehdr.e_phentsize = sizeof(Elf64_Phdr);
    ehdr.e_phnum = 1;

    /* Program Header */
    Elf64_Phdr phdr = {0};
    phdr.p_type = PT_LOAD; phdr.p_flags = 5; /* RX */
    phdr.p_offset = text_off; phdr.p_vaddr = base + text_off;
    phdr.p_filesz = code_len; phdr.p_memsz = code_len; phdr.p_align = 0x1000;

    fwrite(&ehdr, 1, sizeof(ehdr), f);
    fwrite(&phdr, 1, sizeof(phdr), f);
    long pos = ftell(f);
    while (pos < (long)text_off) { fputc(0, f); pos++; }
    fwrite(code, 1, code_len, f);
    fclose(f);
    chmod(path, 0755);
    return 0;
}

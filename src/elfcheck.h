#ifndef VONORIT_ELFCHECK_H
#define VONORIT_ELFCHECK_H
#include <stdint.h>

/* User-mode window shared by the ELF loaders: 0x00400000 .. 0x007FC000 (the pages above are the user stack). */
#define ELFCHK_USER_BASE 0x00400000ULL
#define ELFCHK_USER_END  0x007FC000ULL

typedef struct {
	uint8_t ident[16]; uint16_t type, machine; uint32_t version;
	uint64_t entry, phoff, shoff; uint32_t flags;
	uint16_t ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
} __attribute__((packed)) elfchk_hdr_t;

typedef struct {
	uint32_t type, flags; uint64_t offset, vaddr, paddr, filesz, memsz, align;
} __attribute__((packed)) elfchk_ph_t;

/* Returns 1 only if the program header table lies inside the file, the entry point and every
   PT_LOAD segment lie inside the user window, filesz <= memsz and the file data lies inside
   the file. All comparisons are written so that 64-bit additions cannot wrap around. */
static inline uint8_t elfcheck_ok(const uint8_t* data, uint32_t size)
{
	if(data==0 || size<sizeof(elfchk_hdr_t)) return 0u;
	const elfchk_hdr_t* h=(const elfchk_hdr_t*)data;
	if(h->phentsize<sizeof(elfchk_ph_t)) return 0u;
	uint64_t table=(uint64_t)h->phentsize*(uint64_t)h->phnum;
	if(h->phoff>size || table>(uint64_t)size-h->phoff) return 0u;
	if(h->entry<ELFCHK_USER_BASE || h->entry>=ELFCHK_USER_END) return 0u;
	for(uint16_t i=0u;i<h->phnum;++i)
	{
		const elfchk_ph_t* p=(const elfchk_ph_t*)(data+h->phoff+(uint64_t)i*h->phentsize);
		if(p->type!=1u) continue;
		if(p->memsz>ELFCHK_USER_END || p->vaddr<ELFCHK_USER_BASE || p->vaddr>ELFCHK_USER_END-p->memsz) return 0u;
		if(p->filesz>p->memsz) return 0u;
		if(p->offset>size || p->filesz>(uint64_t)size-p->offset) return 0u;
	}
	return 1u;
}
#endif

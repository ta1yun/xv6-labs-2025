// Minimal Flattened Device Tree (FDT) parser.
// Finds the physical memory size from the /memory node.

#include "types.h"

uint64 dtb_pa;  // physical address of DTB; set by entry.S

#define FDT_MAGIC      0xd00dfeed
#define FDT_BEGIN_NODE 1
#define FDT_END_NODE   2
#define FDT_PROP       3
#define FDT_NOP        4
#define FDT_END        9

static uint32
be32(uint32 v)
{
  uint8 *b = (uint8 *)&v;
  return ((uint32)b[0] << 24) | ((uint32)b[1] << 16) | ((uint32)b[2] << 8) | b[3];
}

static int
fdt_streq(char *a, char *b)
{
  while(*a && *b && *a == *b){ a++; b++; }
  return *a == *b;
}

static int
is_memory_node(char *name)
{
  char *prefix = "memory";
  int i;
  for(i = 0; prefix[i]; i++)
    if(name[i] != prefix[i]) return 0;
  return name[i] == '\0' || name[i] == '@';
}

// Returns the physical memory size in bytes from the DTB,
// or 0 if the DTB is absent or unparseable.
uint64
dtb_mem_size(void)
{
  uint32 *hdr = (uint32 *)dtb_pa;
  if(dtb_pa == 0 || be32(hdr[0]) != FDT_MAGIC)
    return 0;

  uint32 off_struct  = be32(hdr[2]);
  uint32 off_strings = be32(hdr[3]);
  char *strings = (char *)dtb_pa + off_strings;
  uint32 *s = (uint32 *)((char *)dtb_pa + off_struct);

  uint32 addr_cells = 2, size_cells = 2;
  int depth = 0, in_memory = 0;

  while(1){
    uint32 tok = be32(*s++);
    if(tok == FDT_END)
      break;
    if(tok == FDT_NOP)
      continue;
    if(tok == FDT_BEGIN_NODE){
      char *name = (char *)s;
      depth++;
      if(depth == 2)
        in_memory = is_memory_node(name);
      uint32 n = 0;
      while(name[n]) n++;
      s += (n + 4) / 4;  // advance past name, padded to 4 bytes
      continue;
    }
    if(tok == FDT_END_NODE){
      if(in_memory) in_memory = 0;
      depth--;
      continue;
    }
    if(tok == FDT_PROP){
      uint32 len     = be32(*s++);
      uint32 nameoff = be32(*s++);
      char *pname = strings + nameoff;
      if(depth == 1 && fdt_streq(pname, "#address-cells"))
        addr_cells = be32(*s);
      if(depth == 1 && fdt_streq(pname, "#size-cells"))
        size_cells = be32(*s);
      if(in_memory && fdt_streq(pname, "reg")){
        // reg: addr_cells * 4 bytes of base address, then size_cells * 4 bytes of size
        uint32 *reg = s + addr_cells;
        uint64 sz = 0;
        for(uint32 i = 0; i < size_cells; i++)
          sz = (sz << 32) | be32(reg[i]);
        return sz;
      }
      s += (len + 3) / 4;
      continue;
    }
  }
  return 0;
}

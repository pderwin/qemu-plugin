#error

#pragma once

typedef struct {
   char
   *disas;
   uint32_t
      inst_addr;
   GByteArray
      *new;
 } ExecutionCbInfo_t;


void memory_callback(unsigned int cpu_index,
		     qemu_plugin_meminfo_t meminfo,
		     uint64_t vaddr,    // memory access virtual address
		     void *udata);

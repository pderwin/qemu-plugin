#pragma once

#include <stdint.h>
#include <glib.h>
#include <qemu-plugin.h>

typedef struct {
   struct qemu_plugin_register
      *handle;
   GByteArray
      *new_byte_array;

   uint32_t
      value;

   const char *name;
   uint32_t
      sz;
} Register;

typedef struct {

   uint32_t last_inst_addr;

   /* Store last executed instruction on each vCPU as a GString */
   char *last_disas;
   uint32_t
       last_is_rts_or_rte;

   /* Ptr array of Register */
   GPtrArray *registers;

   /* ptr. specifically to the PC register */
   Register *pc_reg;

   /* ptr. specifically to the SP register */
   Register *sp_reg;

} CPU;

typedef struct {
   char
       *disas;
   uint32_t
       is_rts_or_rte;
   uint32_t
       inst_addr;
   GByteArray
       *new;
} ExecutionCbInfo_t;

void memory_callback(unsigned int cpu_index,
		     qemu_plugin_meminfo_t meminfo,
		     uint64_t vaddr,    // memory access virtual address
		     void *udata);
/*
 * util.c
 */
uint32_t memory_read (uint32_t addr);

void check_subroutines      (CPU *cpu, ExecutionCbInfo_t *ei);

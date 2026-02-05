#pragma once

#include <stdint.h>
#include <glib.h>
#include <qemu-plugin.h>

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x) (sizeof(x) / sizeof(x[0]))
#endif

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
//   Register *pc_reg;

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
 * sim.c
 */
void        sim_parser (uint32_t offset, qemu_plugin_mem_value value);

/*
 * tpu.c
 */
const char *tpu_function_name(uint32_t func);
void        tpu_parser (uint32_t offset, qemu_plugin_mem_value value);

/*
 * util.c
 */
uint32_t memory_read (uint32_t addr);

void     check_subroutines      (CPU *cpu, ExecutionCbInfo_t *ei);
void     register_parse    (uint32_t hwaddr, qemu_plugin_mem_value value);

/*
 * vector_table.c
 */
void vector_table_parse( uint32_t hwaddr, qemu_plugin_mem_value value);

uint32_t line_number_lookup (uint32_t address);
void     line_number_load(const char* elf_name);

/*
 * Copyright (C) 2021, Alexandre Iooss <erdnaxe@crans.org>
 *
 * Log instruction execution with memory access and register changes
 *
 * License: GNU GPL, version 2 or later.
 *   See the COPYING file in the top-level directory.
 */
#include "qemu/osdep.h"  // needed by timer.h
#include <byteswap.h>
#include <glib.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "qemu/timer.h"
#include "plugin.h"

QEMU_PLUGIN_EXPORT int qemu_plugin_version = QEMU_PLUGIN_VERSION;

static GArray *cpus;
static GRWLock expand_array_lock;

/*-------------------------------------------------------------------------
 *
 * name:        register_read
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static uint32_t register_read (Register *reg)
{
   uint32_t
      val;

   /*
    * All the registers I care about are 4 bytes long.  If that is the
    * case, then take the byte array and convert into a little-endian
    * uint32_t value.
    */
   if (reg->sz == 4) {
      g_byte_array_set_size(reg->new_byte_array, 0);
      qemu_plugin_read_register(reg->handle, reg->new_byte_array);

      /*
       * Convert byte array to a 32-bit integer
       */
      memcpy(&val, reg->new_byte_array->data, 4);

      /*
       * Get to little endian
       */
      return bswap_32(val);
   }

   return 0;
}

/*-------------------------------------------------------------------------
 *
 * name:        get_cpu
 *
 * description: return ptr to the CPU structure
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static CPU *get_cpu(int vcpu_index)
{
    CPU *c;

    g_rw_lock_reader_lock(&expand_array_lock);

    c = &g_array_index(cpus, CPU, vcpu_index);

    g_rw_lock_reader_unlock(&expand_array_lock);

    return c;
}

/*-------------------------------------------------------------------------
 *
 * name:        insn_check_regs
 *
 * description: Log instruction execution, outputting the last one.
 *
 *              vcpu_insn_exec() is a copy and paste of vcpu_insn_exec_with_regs()
 *              without the checking of register values when we've attempted to
 *              optimise with disas_assist.
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static void insn_check_regs (CPU *cpu)
{
   uint32_t
      new;

   for (int n = 0; n < cpu->registers->len; n++) {

      Register *reg = cpu->registers->pdata[n];

      /*
       * Only check the 32-bit registers
       */
      if (reg->sz == 4) {
	 new = register_read(reg);

//         qemu_plugin_printf("reg: %s last: %08x new: %08x\n", reg->name, reg->last, new);

	 if (reg->value != new) {

//         GByteArray *temp = reg->last;

	    qemu_plugin_printf(" [ %s = %08x ]", reg->name, new);

	    /*
	     * Store value for reference later.
	     */
	    reg->value = new;
	 }
      }
   }
}

/*-------------------------------------------------------------------------
 *
 * name:        vcpu_insn_exec_with_regs
 *
 * description: Log last instruction while checking registers
 *
 *              When this is called, we are getting ready to BEGIN EXECUTION
 *              of the opcode that is in the ExecutionCBInfo.  So the
 *              current registers reflect what the prior opcode was.  That
 *              is the reason to print out the 'last_disas' for this event.
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static void execution_callback(unsigned int cpu_index, void *udata)
{
   CPU *cpu = get_cpu(cpu_index);
   ExecutionCbInfo_t *ei = udata;



//   qemu_plugin_printf("\n\n--- EXECUTION CALLBACK --- \n");

//   qemu_plugin_printf("inst_addr: %x PC: %x disas: %s \n", ei->inst_addr, register_read(cpu->pc_reg), ei->disas);

//   dump_regs(cpu);

   /* Print previous instruction in cache */
   if (cpu->last_disas) {


      qemu_plugin_log_start_line("OPC");
      qemu_plugin_printf("  | %s ", cpu->last_disas);

      insn_check_regs(cpu);
      qemu_plugin_printf("\n");

      if (cpu->last_is_rts_or_rte) {
	 qemu_plugin_printf("\n");
      }

      check_subroutines(cpu, ei);
   }

   /* Store new instruction in cache */
   /* vcpu_mem will add memory access information to last_exec */
   /*
    * 'udata' is formatted below as 'output' in vcpu_tb_trans()
    */
   cpu->last_disas     = ei->disas;
   cpu->last_inst_addr = ei->inst_addr;
   cpu->last_is_rts_or_rte = ei->is_rts_or_rte;

//   qemu_plugin_printf("--- DONE --- \n\n");
}

/*-------------------------------------------------------------------------
 *
 * name:        vcpu_tb_trans
 *
 * description: On translation block new translation
 *
 *              QEMU convert code by translation block (TB). By hooking here we can then hook
 *              a callback on each instruction and memory access.
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static void vcpu_tb_trans (qemu_plugin_id_t id, struct qemu_plugin_tb *tb)
{
   ExecutionCbInfo_t
      *ei;
   struct qemu_plugin_insn
      *insn;

   size_t n_insns = qemu_plugin_tb_n_insns(tb);

//   qemu_plugin_printf("\n\n\nTB_TRANS ENTRY: n_insn: %d \n", n_insns);

   for (size_t i = 0; i < n_insns; i++) {

      char *insn_disas;
      uint64_t insn_vaddr;

      /*
       * we leak these pointers, to avoid locking to keep track of it */
      ei = g_malloc(sizeof( ExecutionCbInfo_t ));

      /*
       * `insn` is shared between translations in QEMU, copy needed data here.
       * `output` is never freed as it might be used multiple times during
       * the emulation lifetime.
       * We only consider the first 32 bits of the instruction, this may be
       * a limitation for CISC architectures.
       */
      insn = qemu_plugin_tb_get_insn(tb, i);

      ei->inst_addr = qemu_plugin_insn_vaddr(insn);

      insn_disas = qemu_plugin_insn_disas(insn);
      insn_vaddr = qemu_plugin_insn_vaddr(insn);

//      qemu_plugin_printf("TB_TRANS: insn: %p  ei: %p vaddr: %x  dis: %s\n", insn, ei, insn_vaddr, insn_disas);

//      strcpy(ei->disas, insn_disas);

      /*
       * We now have 3 choices:
       *
       * - Log insn
       * - Log insn while checking registers
       * - Don't log this insn but check if last insn changed registers
       */
      {
	 char addr_str[80];

	 uint32_t insn_opcode = 0;

	 qemu_plugin_insn_data(insn, &insn_opcode, sizeof(insn_opcode));

	 if ( (insn_opcode == 0x734e) || (insn_opcode == 0x754e) ) {
	    ei->is_rts_or_rte = 1;
	 }
	 else {
	    ei->is_rts_or_rte = 0;
	 }


	 /*
	  * Get ascii version of the instruction address.
	  */
	 qemu_plugin_hwaddr_symbol(insn_vaddr, addr_str, sizeof(addr_str));

	 /*
	  * main part of formatted output.  Allocates a string that will be passed
	  * along to the callback
	  */
	 char *output = g_strdup_printf("%08lx | %08x |          | %-30.30s | %-30.30s ",
					insn_vaddr, insn_opcode, insn_disas, addr_str);
	 ei->disas = output;

	 qemu_plugin_register_vcpu_mem_cb(insn, memory_callback,
					  QEMU_PLUGIN_CB_NO_REGS,
					  QEMU_PLUGIN_MEM_RW,
					  ei);

	 /* Register callback on instruction */
	 qemu_plugin_register_vcpu_insn_exec_cb(insn, execution_callback,
						QEMU_PLUGIN_CB_R_REGS,
						ei);
      }

      g_free(insn_disas);
   }
}

/*-------------------------------------------------------------------------
 *
 * name:        init_vcpu_register
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static Register *init_vcpu_register (qemu_plugin_reg_descriptor *desc)
{
   Register *reg = g_new0(Register, 1);
   g_autofree gchar *lower = g_utf8_strdown(desc->name, -1);

   reg->handle         = desc->handle;
   reg->name           = g_intern_string(lower);
   reg->new_byte_array = g_byte_array_new();

   /*
    * Read the register to get its size.
    */
   g_byte_array_set_size(reg->new_byte_array, 0);
   reg->sz = qemu_plugin_read_register(reg->handle, reg->new_byte_array);

   /*
    * Get little endian 32-bit values for all the registers that are 32-bits
    * wide.  Notably the float registers (128 bit) will return a 0, even though
    * their respective byte arrays have the correct content.
    */
   reg->value = register_read(reg);

   return reg;
}

/*-------------------------------------------------------------------------
 *
 * name:        registers_init
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static GPtrArray *registers_init(CPU *cpu, int vcpu_index)
{
   g_autoptr(GPtrArray) registers = g_ptr_array_new();
   g_autoptr(GArray)    reg_list = qemu_plugin_get_registers();

   /*
    * Go through each register in the complete list and
    * see if we want to track it.
    */
   for (int r = 0; r < reg_list->len; r++) {

      qemu_plugin_reg_descriptor *rd = &g_array_index(reg_list, qemu_plugin_reg_descriptor, r);

      Register *reg = init_vcpu_register(rd);

      g_ptr_array_add(registers, reg);

      if (!strcmp(reg->name, "pc")) { cpu->pc_reg = reg; }
      if (!strcmp(reg->name, "sp")) { cpu->sp_reg = reg; }

   } // for each reg in list

   return g_steal_pointer(&registers);
}

/*-------------------------------------------------------------------------
 *
 * name:        vcpu_init
 *
 * description: Initialise a new vcpu with:
 *                 - last_exec tracking data
 *                 - list of tracked registers
 *                 - initial value of registers
 *
 *              As we could have multiple threads trying to do this we need to
 *              serialise the expansion under a lock.
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static void vcpu_init(qemu_plugin_id_t id, unsigned int vcpu_index)
{
    CPU *c;

    g_rw_lock_writer_lock(&expand_array_lock);

    if (vcpu_index >= cpus->len) {
	g_array_set_size(cpus, vcpu_index + 1);
    }

    g_rw_lock_writer_unlock(&expand_array_lock);

    c = get_cpu(vcpu_index);
    c->last_disas = NULL;
    c->registers = registers_init(c, vcpu_index);
}

/*-------------------------------------------------------------------------
 *
 * name:        qemu_plugin_install
 *
 * description: install our plugin
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
QEMU_PLUGIN_EXPORT int qemu_plugin_install(qemu_plugin_id_t id,
					   const qemu_info_t *info, int argc,
					   char **argv)
{
    /*
     * Initialize dynamic array to cache vCPU instruction. In user mode
     * we don't know the size before emulation.
     */
    cpus = g_array_sized_new(true, true, sizeof(CPU),
			     info->system_emulation ? info->system.max_vcpus : 1);

    /* Register init, translation block and exit callbacks */
    qemu_plugin_register_vcpu_init_cb(id, vcpu_init);
    qemu_plugin_register_vcpu_tb_trans_cb(id, vcpu_tb_trans);

    return 0;
}

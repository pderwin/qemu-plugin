#include "plugin.h"

static uint32_t symbols_scanned = 0;

typedef struct {
   char     *name;
   char     *args;
   uint32_t  inst_addr;
} subr_t;

subr_t
    subrs[] = {
   { "baud_rate_change",            "rate%d" },
   { "clock_speed_set",             "speed" },
   { "command_parser",              "cmd" },
   { "queue_command",               "cmd" },
   { "execute_commands",            "" },  // no arguments on stack
   { "period_of",                   "" },
   { "port_e_make_output",          "mask" },
   { "printf",                      "fmt%s" },
   { "qsm_init",                    "" },
   { "serial_init",                 "" },
   { "spi_init",                    "" },
   { "spi_xmit",                    "cmd" },  // one argument
   { "TPU_channel_function_select", "CFSRn,channel,function" },  // no arguments on stack
   { "tpu_configure_function_dio",  "channel,HSRQ_code" },  // no arguments on stack
   { "tpu_disable_interrupts",      "" },  // no arguments on stack
   { "tpu_configure_prescalers",    "p0,p1,p2" },  // no arguments on stack
   { "vector_table_init",           "" },
};

#define ARRAY_SIZE(x) (sizeof(x) / sizeof(x[0]))

static void process_arg  (char format, uint32_t arg);
static void scan_symbols (void);

/*-------------------------------------------------------------------------
 *
 * name:        find_symbol
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
subr_t *find_symbol(uint32_t inst_addr)
{
   uint32_t
      i;
   subr_t
      *sp;

   sp = subrs;

   for (i=0; i<ARRAY_SIZE(subrs); i++,sp++) {

      if (sp->inst_addr == inst_addr) {
	 return sp;
      }
   }
   return NULL;
}

/*-------------------------------------------------------------------------
 *
 * name:        check_subroutines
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
void check_subroutines (CPU *cpu, ExecutionCbInfo_t *ei)
{
   char
      *cp,
      format,
      *percent,
      *tok;
   uint32_t
      arg,
      first = 1,
      ret_addr,
      sp,
      sp_offset;
   Register
      *sp_reg;
   subr_t
      *subr;

   if (!symbols_scanned) {
      scan_symbols();
      symbols_scanned = 1;
   }

   subr = find_symbol(ei->inst_addr);

   /*
    * If it was not a subroutine we care about, then bail
    */
   if (subr == NULL) {
      return;
   }

   qemu_plugin_log_start_line("\nSUB");

   /*
    * Get our stack pointer
    */
   sp_reg = cpu->sp_reg;

   sp = sp_reg->value;

   qemu_plugin_printf("%s (", subr->name);

   /*
    * Print out each parameter that was passed in
    */
   cp = subr->args;

   if (!cp || (cp[0] == 0) ) {
      qemu_plugin_printf(" void ");
   }
   else {
      cp = strdup(subr->args);

      tok = strtok(cp, ",");

      /*
       * Offset from sp for each of the arguments
       */
      sp_offset = 4;

      while (tok) {
	 if (!first) {
	     qemu_plugin_printf(", ");
	 }
	 else {
	    first = 0;
	 }

	 /*
	  * Look for format character
	  */
	 percent = strchr(tok, '%');

	 if (percent) {
	    format = percent[1];
	    *percent = 0;
	 }
	 else {
	    format = 'x';
	 }

	 qemu_plugin_printf("%s=", tok);

	 arg = memory_read(sp + sp_offset);

	 process_arg(format, arg);

	 sp_offset += 4;
	 tok = strtok(NULL, ",");

      } // while (tok)

      free(cp);
   }

   qemu_plugin_printf(") ");

   /*
    * Read return address from stack
    */
   ret_addr = memory_read(sp);

   qemu_plugin_printf(" return: 0x%x", ret_addr);

   /*
    * Get ascii version of the return address.
    */
#if 0
   {
      char
	 ret_addr_str[80];

      qemu_plugin_hwaddr_symbol(ret_addr, ret_addr_str, sizeof(ret_addr_str));

      qemu_plugin_printf(" return: 0x%x %s\n", ret_addr, ret_addr_str);
   }
#endif

   qemu_plugin_printf("\n");
}

/*-------------------------------------------------------------------------
 *
 * name:        process_arg
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static void process_arg(char format, uint32_t arg)
{
   switch(format) {
       case 'd':
	  qemu_plugin_printf("%d", arg);
	  break;
       case 'x':
	  qemu_plugin_printf("0x%x", arg);
	  break;
       default:
	  qemu_plugin_printf("%s: Error: invalid format: '%c' ", __func__, format);
	  exit(1);
   }
}

/*-------------------------------------------------------------------------
 *
 * name:        scan_symbols
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static void scan_symbols (void)
{
   uint32_t
      i,
      inst_addr,
      rc;
   subr_t
      *sp;

   sp = subrs;

   for (i=0; i<ARRAY_SIZE(subrs); i++,sp++) {

      /* lookup the symbol.  0=success */
      rc = qemu_plugin_symbol_address(sp->name, &inst_addr);

      if (rc) {
	 qemu_plugin_printf("%s: Error: cannot find symbol: '%s'\n", __func__, sp->name);
	 exit(1);
      }

      sp->inst_addr = inst_addr;
   }
}

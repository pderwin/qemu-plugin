#include <byteswap.h>
#include "plugin.h"

static uint32_t symbols_scanned = 0;

typedef struct {
   char     *name;
   char     *args;
   uint32_t  inst_addr;
} subr_t;

subr_t
    subrs[] = {
   { "baud_rate_change",                "rate%d" },
   { "clock_speed_set",                 "speed" },
   { "cl_process_ct_cmd",               "" },
   { "cl_process_rl_cmd",               "" },
   { "cl_process_vb_cmd",               "" },
   { "cl_process_vm_cmd",               "" },
   { "cl_process_vj_cmd",               "" },

   { "command_parser",                  "" },
   { "is_serial_recv_available",        "" },
   { "queue_command",                   "cmd" },
   { "execute_commands",                "" },
   { "out_char",                        "ch%c" },
   { "pack_pwm_parms",                  "p0,p1,p2" },
   { "period_of",                       "" },
   { "port_e_make_output",              "mask" },
   { "printf",                          "fmt%v" },  // varargs
   { "qsm_init",                        "" },
   { "serial_init",                     "" },
   { "ser_recv_getc",                   ""},
   { "ser_recv_str",                    "cp"},
   { "serial_xmit_buffer_change_state", "state"},
   { "spi_init",                        "" },
   { "spi_xmit",                        "cmd" },
   { "strcmp",                          "s1%s,s2%s" },
   { "strncmp",                         "s1%s,s2%s,len" },
   { "tpu_2bit_field_set",              "reg,channel%C,request" },
   { "tpu_function_select",             "CFSRn%f,channel%C,function%F" },
   { "tpu_cfg_function_OC",             "channel%C,HSRQ_code" },
   { "tpu_cfg_function_dio",            "channel%C,HSRQ_code" },
   { "tpu_cfg_function_pwm",            "channel%C,p1,p2" },
   { "tpu_disable_interrupts",          "" },
   { "tpu_configure_prescalers",        "p0,p1,p2" },
   { "tpu_start_DIO",                   "channel%C" },
   { "tpu_wait_for_complete",           "channel%C" },
   { "vector_table_init",           "" },
};

#define ARRAY_SIZE(x) (sizeof(x) / sizeof(x[0]))

static void cfsr_name      (uint32_t arg);
static void process_arg    (char format, uint32_t arg);
static void process_varargs(uint32_t fmt_addr, uint32_t sp);
static void read_string    (uint32_t str_addr, char *dst, uint32_t size);
static void scan_symbols   (void);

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
      line_number_load("firmware.line_numbers");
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

	 if (format == 'v') {
	    process_varargs(arg, sp+sp_offset+4);
	 }
	 else {
	    process_arg(format, arg);
	 }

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

static const char *channel_names[] = {
   "CHANNEL_0",
   "CHANNEL_1",
   "CHANNEL_2",
   "CHANNEL_3",
   "CHANNEL_4",
   "CHANNEL_5",
   "CHANNEL_6",
   "CHANNEL_7",
   "CHANNEL_8",
   "POS_X_SWITCH",
   "NEG_X_SWITCH",
   "NEG_Y_SWITCH",
   "POS_Y_SWITCH",
   "NEG_Z_SWITCH",
   "CHANNEL_14",
   "POS_Z_SWITCH"
};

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
       case 'c':   /* channel name */
	  if (arg == '\r') {
	     qemu_plugin_printf("'\\r'", arg);
	  }
	  else if (arg == '\n') {
	     qemu_plugin_printf("'\\n'", arg);
	  }
	  else {
	     qemu_plugin_printf("'%c' ", arg);
	  }
	  break;
       case 'C':   /* channel name */
	  qemu_plugin_printf("%s", channel_names[arg]);
	  break;
       case 'F':   /* TPU function name */
	  qemu_plugin_printf("%s", tpu_function_name(arg));
	  break;
       case 'd':
	  qemu_plugin_printf("%d", arg);
	  break;

	  /*
	   * write CFSRn as a register name
	   */
       case 'f':
	  cfsr_name(arg);
	  break;
       case 's':
       {
	  char
	     str[80];
	  read_string(arg, str, sizeof(str));
	  qemu_plugin_printf("'%s'", str);
       }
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
 * name:        cfsr_name
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static void cfsr_name (uint32_t arg)
{
   char
      *cp = "???";

   switch(arg) {
       case 0xfffe0c:
	  cp = "CFSR0";
	  break;
   }

   qemu_plugin_printf("%s", cp);
}

/*-------------------------------------------------------------------------
 *
 * name:        read_string
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static void read_string(uint32_t str_addr, char *dst, uint32_t size)
{
   char
      *dst_cp;
   uint32_t
      i,
      wrd,
      wrds;

   /*
    * Accumulate the format string
    */
   dst_cp = dst;
   wrds = size / 4;

   for (i=0; i< wrds; i++, dst_cp += 4, str_addr += 4) {

      wrd = bswap_32(memory_read(str_addr));

      memcpy(dst_cp, &wrd, sizeof(4));
   }

   /*
    * If the string includes a newline, kill it.
    */
   dst_cp = strchr(dst, '\n');

   if (dst_cp) {
      *dst_cp = 0;
   }

   /*
    * guarantee the string is NULL terminated
    */
   dst[size-1] = 0;
}

/*-------------------------------------------------------------------------
 *
 * name:        process_varargs
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static void process_varargs(uint32_t fmt_addr, uint32_t sp)
{
   char
      fmt[80],
      *fmt_cp;
   uint32_t
      a0, a1, a2,
      i,
      offset,
      wrd;

   (void) fmt;

   /*
    * Accumulate the format string
    */
   fmt_cp = fmt;

   for (i=0, offset=0; i<20; i++, offset += 4) {

      wrd = bswap_32(memory_read(fmt_addr+offset));

      memcpy(fmt_cp+offset, &wrd, sizeof(4));
   }

   /*
    * If the format includes a newline, kill it.
    */
   fmt_cp = strchr(fmt, '\n');
   if (fmt_cp) {
      *fmt_cp = 0;
   }

   /*
    * Pull in right number of args
    */
   a0 = memory_read(sp);
   a1 = memory_read(sp+4);
   a2 = memory_read(sp+8);

   qemu_plugin_printf(fmt, a0,a1,a2);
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

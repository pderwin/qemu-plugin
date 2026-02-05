#include <stdint.h>
#include <qemu-plugin.h>
#include "plugin.h"

/*-------------------------------------------------------------------------
 *
 * name:        print_access
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
void memory_callback(unsigned int cpu_index,
		     qemu_plugin_meminfo_t meminfo,
		     uint64_t vaddr,    // memory access virtual address
		     void *udata)
{
   ExecutionCbInfo_t
      *ei = udata;
   const char
      *type = qemu_plugin_mem_is_store(meminfo) ? "W" : "R";
   qemu_plugin_mem_value
      value = qemu_plugin_mem_get_value(meminfo);

//   qemu_plugin_printf("--- MEMORY CALLBACK --- ei: %p\n", ei);

   qemu_plugin_log_start_line("MEM");

   qemu_plugin_printf("%s | %08lx | %08lx | ",
		      type,
		      ei->inst_addr,  // instruction address
		      vaddr);     // memory address



   switch (value.type) {

   case QEMU_PLUGIN_MEM_VALUE_U8:
      qemu_plugin_printf("      %02x", value.data.u8);
      break;
   case QEMU_PLUGIN_MEM_VALUE_U16:
      qemu_plugin_printf("    %04x", value.data.u16);
      break;
   case QEMU_PLUGIN_MEM_VALUE_U32:
      qemu_plugin_printf("%08x", value.data.u32);
      break;
   case QEMU_PLUGIN_MEM_VALUE_U64:
      qemu_plugin_printf("0x%016lx", value.data.u64);
      break;
   case QEMU_PLUGIN_MEM_VALUE_U128:
      qemu_plugin_printf("0x%016lx.%016lx",
			 value.data.u128.high,
			 value.data.u128.low);
      break;
   default:
      g_assert_not_reached();
   }

   /*
    * Append name of variable being written
    */
   {
      char
	 addr_str[80];

      /*
       * translate the memory access address
       */
      qemu_plugin_hwaddr_symbol(vaddr, addr_str, sizeof(addr_str));
      qemu_plugin_printf(" | %-30.30s | ", addr_str);

      /*
       * breakdown of register values.
       */
//      qemu_plugin_hwaddr_symbol(ei->inst_addr, addr_str, sizeof(addr_str));
//      qemu_plugin_printf("%s\n", addr_str);
      vector_table_parse(vaddr, value);
      register_parse(vaddr, value);

      qemu_plugin_printf("\n");
   }
}

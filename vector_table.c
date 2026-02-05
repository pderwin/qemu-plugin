#include <stdint.h>
#include <qemu-plugin.h>
#include "plugin.h"

/*-------------------------------------------------------------------------
 *
 * name:        vector_table_parse
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
void vector_table_parse( uint32_t hwaddr, qemu_plugin_mem_value value)
{
   char
      vector_addr_str[80];
   uint32_t
      vector_addr,
      vector_number;
   int32_t
      rc;

   /*
    * If not in the right range, bail
    */
   if (hwaddr > 0x1000) {
      return;
   }


   vector_number = (hwaddr / 4);

   qemu_plugin_printf("vn=%d ", vector_number);

   /*
    * get the symbolic name of the vector itself
    */
   vector_addr = value.data.u32;

   rc = qemu_plugin_hwaddr_symbol(vector_addr, vector_addr_str, sizeof(vector_addr_str));

   if (!rc) {
      qemu_plugin_printf("va: %s ", vector_addr_str);
   }
}

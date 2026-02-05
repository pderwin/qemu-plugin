#include <stdint.h>
#include <qemu-plugin.h>
#include "plugin.h"

/*-------------------------------------------------------------------------
 *
 * name:        data_direction
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static void data_direction(uint32_t ddre)
{
   uint32_t
      out;
   int32_t
      i;

   for (i=7; i >= 0; i--) {
      out = (ddre >> i) & 0x1;
      if (out) {
	 qemu_plugin_printf("Chan %d=OUT ",i);
      }
   }
}

/*-------------------------------------------------------------------------
 *
 * name:        tpu_parser
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
void sim_parser (uint32_t offset, qemu_plugin_mem_value value)
{
   switch (offset) {
       case 0x15:   // DDRE
	  data_direction(value.data.u32);
	  break;
   }

}

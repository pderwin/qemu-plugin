#include <stdint.h>
#include <qemu-plugin.h>
#include "plugin.h"

static const char *tpu_funcs[] = {
   "idle",
   "undef_1",
   "undef_2",
   "undef_3",
   "undef_4",
   "undef_5",
   "QDEC",
   "SPWM",
   "DIO",
   "PWM",
   "ITC",
   "PMA",
   "PSP",
   "SM",
   "OC",
   "PPWA",
};


/*-------------------------------------------------------------------------
 *
 * name:        tpu_function_name
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
const char *tpu_function_name(uint32_t func)
{
   return tpu_funcs[func];
}

/*-------------------------------------------------------------------------
 *
 * name:        channel_function_register
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static void channel_function_register(uint32_t first, qemu_plugin_mem_value value)
{
   uint32_t
      f,
      v = value.data.u32;
   int32_t
      i;

   for (i=3; i >= 0; i--) {
      f = (v >> (i*4)) & 0xf;
      if (f) {
	 qemu_plugin_printf("Chan %d=%s ", first + i, tpu_funcs[f]);
      }
   }
}
/*-------------------------------------------------------------------------
 *
 * name:        channel_priority_register
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
static void channel_priority_register (uint32_t first, qemu_plugin_mem_value value)
{
   uint32_t
      f,
      v = value.data.u32;
   int32_t
      i;
   static const char *priority_strs[] = {
      "disabled",
      "low",
      "middle",
      "high"
   };

   for (i=7; i >= 0; i--) {
      f = (v >> (i*2)) & 0x3;
      if (f) {
	 qemu_plugin_printf("Chan %d=%s ", first + i, priority_strs[f]);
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
void tpu_parser (uint32_t offset, qemu_plugin_mem_value value)
{
   switch (offset) {
       case 0xc:   // CFSR0
	  channel_function_register(12, value);
	  break;
       case 0xe:   // CFSR1
	  channel_function_register(8, value);
	  break;
       case 0x10:   // CFSR0
	  channel_function_register(4, value);
	  break;
       case 0x12:   // CFSR0
	  channel_function_register(0, value);
	  break;
       case 0x1c:   // CPR0
	  channel_priority_register(8, value);
	  break;
       case 0x1e:   // CPR1
	  channel_priority_register(0, value);
	  break;
   }

}

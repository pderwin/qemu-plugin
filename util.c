#include <byteswap.h>
#include "plugin.h"

/*-------------------------------------------------------------------------
 *
 * name:        memory_read
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
uint32_t memory_read (uint32_t addr)
{
   uint32_t
      val;
   static GByteArray
      *mem = NULL;

   if (mem == NULL) {
      mem = g_byte_array_new();
   }

   qemu_plugin_read_memory_vaddr(addr, mem, 4);

   /*
    * Convert byte array to a 32-bit integer
    */
   memcpy(&val, mem->data, 4);

   /*
    * Get to little endian
    */
   return bswap_32(val);
}

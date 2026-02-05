#include <stdint.h>
#include <qemu-plugin.h>
#include "plugin.h"

typedef struct {
   uint32_t
      block_base;
   void
      (*parser)(uint32_t offset,  qemu_plugin_mem_value value);
} block_t;


block_t blocks[] = {
   { 0xa00, sim_parser },
   { 0xe00, tpu_parser },
};

#define NUMBER_BLOCKS ARRAY_SIZE(blocks)


/*-------------------------------------------------------------------------
 *
 * name:        register_parse
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
void register_parse( uint32_t hwaddr, qemu_plugin_mem_value value)
{
   uint32_t
      block_base,
      i;
   block_t
      *bp;

   /*
    * If not in the right range, bail
    */
   if ((hwaddr & 0x00fff000) !=  0x00fff000) {
      return;
   }

   /*
    * Get the block offset
    */
   block_base = (hwaddr & 0xf00);

   /*
    * Find the correct block
    */
   bp = blocks;

   for (i=0; i< NUMBER_BLOCKS; i++, bp++) {
      if (bp->block_base == block_base) {
	 (*bp->parser)(hwaddr & 0xff, value);
      }
   }
}

#include <stdio.h>
#include <stdint.h>
#include "plugin.h"

//#include <fcntl.h>
//#include <elf.h>
//#include <libelf.h>
//#include <libdwarf/libdwarf.h>
//#include <stdlib.h>
//#include <unistd.h>

typedef struct line_number_s line_number_t;

struct line_number_s {
   uint32_t
      address,
      line_number;

   line_number_t
      *next;
};

static line_number_t
   *first_line_number,
   *last_line_number;


/*-------------------------------------------------------------------------
 *
 * name:
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
uint32_t line_number_lookup (uint32_t address)
{
   line_number_t
      *ln;

   for (ln = first_line_number; ln; ln = ln->next) {
      if (ln->address == address) {
	 return ln->line_number;
      }
   }
   return 0;
}

/*-------------------------------------------------------------------------
 *
 * name:
 *
 * description:
 *
 * input:
 *
 * output:
 *
 *-------------------------------------------------------------------------*/
void line_number_load(const char* elf_name)
{
   char
      buf[128],
      *cp;
   uint32_t
      address,
      line_number;
   FILE
      *fp;
   line_number_t
      *ln;

   if ((fp = fopen("firmware.line_numbers","r")) == NULL) {
      qemu_plugin_printf("LINE NUMBERS BAD\n");
      return;
   }

   while(fgets(buf, sizeof(buf), fp)) {

      /*
       * Truncate newline
       */
      cp = strchr(buf, '\n');
      if (cp) {
	 *cp = 0;
      }

      /*
       * If blank line, continue
       */
      if (buf[0] == 0) {
	 continue;
      }

      /*
       * Only handle 'firmware.S ' lines.
       */
      if (strncmp(buf, "firmware.S ", 11)) {
	 continue;
      }

      qemu_plugin_printf("LN: '%s' \n", buf);

      /*
       * Should be able to parse entries
       */
      cp = strtok(buf, " ");

      cp = strtok(NULL, " ");
      line_number = strtoul(cp, NULL, 0);

      cp = strtok(NULL, " ");
      address = strtoul(cp, NULL, 0);

      /*
       * Add to list of line number entries
       */
      ln = malloc(sizeof(line_number_t));

      if (first_line_number == NULL) {
	 first_line_number = ln;
      }
      else {
	 last_line_number->next = ln;
      }

      last_line_number = ln;

      ln->address = address;
      ln->line_number = line_number;
   }

   qemu_plugin_printf("LINE NUMBERS OK\n");
}

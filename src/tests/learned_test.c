/* macOS, from src/: clang -Wno-deprecated-declarations -Wno-format -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. tests/learned_test.c act.other.c spell_parser.c spec_procs.c utils.c -Wl,-dead_strip -o /tmp/learned_test && /tmp/learned_test */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include "interpreter.h"
#include "spells.h"
#include <assert.h>

extern const struct spell_entry spells[];
void sort_spells(void);
ACMD(do_learned);
ACMD(do_learn);

static char output[32768];
static size_t output_length;
FILE *logfile;

char *one_argument(char *argument, char *first_arg)
{
  strcpy(first_arg, argument);
  return argument + strlen(argument);
}
void send_to_char(const char *msg, struct char_data *ch)
{
  size_t length = strlen(msg);
  (void)ch;
  assert(output_length + length < sizeof(output));
  memcpy(output + output_length, msg, length + 1);
  output_length += length;
}

static void reset_output(void)
{
  output_length = 0;
  output[0] = '\0';
}

static void strip_colors(char *text)
{
  char *src = text, *dst = text;
  while (*src) {
    if (src[0] == '&' && isdigit((unsigned char)src[1]) &&
        isdigit((unsigned char)src[2]))
      src += 3;
    else
      *dst++ = *src++;
  }
  *dst = '\0';
}

static int find_skill(const char *name, int after)
{
  int i;
  for (i = after + 1; i < MAX_SKILLS; ++i)
    if (!strcmp(spells[i].name, name))
      return i;
  assert(0);
  return 0;
}

int main(void)
{
  struct char_data ch = {0};
  struct player_special_data specials = {0};
  char *first, *second;
  int i, borders, hell = find_skill("hellsflash", 0);
  int duplicate = find_skill("hellsflash", hell);

  logfile = tmpfile();
  assert(logfile);
  ch.player.name = "Tester";
  ch.player_specials = &specials;
  ch.player.chclass = CLASS_saiyan;
  sort_spells();

  for (i = 0; i < NUM_CLASSES; i++) {
    ch.player.chclass = i;
    reset_output();
    do_learn(&ch, "", 0, 0);
    assert(strstr(output, "&15o&12------------------------------------------------------------&15o&00\r\n"));
    strip_colors(output);
    if (i == CLASS_saiyan) {
      assert(strstr(output, "punch") == NULL);
      assert(strstr(output, "instant transmission"));
    }
    borders = 0;
    for (first = output; *first && borders < 3; first = second + 2) {
      second = strstr(first, "\r\n");
      assert(second && second - first == 62);
      if (*first == 'o') {
        assert(second[-1] == 'o');
        borders++;
      } else {
        assert(*first == '|' && second[-1] == '|');
      }
    }
    assert(borders == 3);
  }
  ch.player.chclass = CLASS_saiyan;
  reset_output();
  do_learn(&ch, "punch", 0, 0);
  assert(strstr(output, "does not need to be learned") != NULL);
  assert(GET_SKILL(&ch, SKILL_PUNCH) == 0);
  reset_output();

  do_learned(&ch, "", 0, 0);
  assert(strstr(output, "haven't learned any techniques") != NULL);

  reset_output();
  GET_SKILL(&ch, hell) = GET_SKILL(&ch, duplicate) = 100;
  GET_SKILL(&ch, find_skill("instant transmission", 0)) = 100;
  GET_SKILL(&ch, find_skill("invisibility", 0)) = 100;
  GET_SKILL(&ch, find_skill("zanzokenelbow", 0)) = 100;
  do_learned(&ch, "", 0, 0);
  assert(strstr(output, "&09hellsflash") != NULL);
  strip_colors(output);
  first = strstr(output, "\r\n");
  assert(first);
  first += 2;
  second = strstr(first, "\r\n");
  assert(second && second - first == 74);
  assert(!strncmp(first + 2, "hellsflash", 10));
  assert(!strncmp(first + 26, "instant transmission", 20));
  assert(!strncmp(first + 50, "invisibility", 12));
  assert(!strncmp(second + 2, "  zanzokenelbow", 15));
  assert(strstr(first + 3, "hellsflash") == NULL);
  assert(strstr(second + 2, "\r\n") != NULL);

  reset_output();
  GET_SKILL(&ch, hell) = 0;
  do_learned(&ch, "", 0, 0);
  assert(strstr(output, "hellsflash") != NULL);

  reset_output();
  for (i = 1; i < MAX_SKILLS; ++i)
    GET_SKILL(&ch, i) = 100;
  do_learned(&ch, "", 0, 0);
  assert(strstr(output, "zanzokenelbow") != NULL);
  fclose(logfile);
  return 0;
}

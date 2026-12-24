/* Link with the game objects, replacing comm.o with comm.c compiled with -Dmain=mud_server_main. */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include "interpreter.h"
#include "handler.h"
#include "spells.h"
#include <assert.h>

extern struct room_data *world;
extern int no_specials;
void create_command_list(void);
void sort_spells(void);
void mag_assign_spells(void);
void command_interpreter(struct char_data *ch, char *argument);
void circle_srandom(unsigned long seed);

int main(void)
{
  struct room_data room = {0};
  struct char_data ch = {0};
  struct player_special_data specials = {0};
  struct descriptor_data desc = {0};
  char learn[] = "learn kino", kino[] = "kino", skills[] = "skills";
  char alias[] = "kinotsurugi";
  const char *commands[] = {
    "energyshield", "instanttransmission", "zanzoken", "solarflare",
    "majin", "multiform", "hasshuken", "burningsouls", "kiheal",
    "invisibility", "barrier", "yoikominminken", "summon", "infravision",
    "reproduce", "kyodaika", "blademorph", "mutateskin", "formsword"
  };
  size_t i;

  world = &room;
  room.people = &ch;
  ch.in_room = 0;
  ch.player.name = "Tester";
  ch.player.chclass = CLASS_saiyan;
  ch.player_specials = &specials;
  ch.desc = &desc;
  desc.character = &ch;
  desc.output = desc.small_outbuf;
  desc.bufspace = sizeof(desc.small_outbuf) - 1;
  GET_LEVEL(&ch) = 1;
  GET_POS(&ch) = POS_STANDING;
  GET_PRACTICES(&ch) = 30;
  GET_MANA(&ch) = GET_MAX_MANA(&ch) = 500;
  no_specials = 1;
  logfile = stderr;
  circle_srandom(1);
  mag_assign_spells();
  init_spell_levels();
  sort_spells();
  create_command_list();

  for (i = 0; i < sizeof(commands) / sizeof(commands[0]); ++i) {
    char command[64];
    snprintf(command, sizeof(command), "%s", commands[i]);
    desc.bufptr = 0;
    desc.bufspace = sizeof(desc.small_outbuf) - 1;
    desc.output[0] = '\0';
    command_interpreter(&ch, command);
    assert(strstr(desc.output, "unfamiliar") != NULL);
  }

  command_interpreter(&ch, learn);
  assert(GET_SKILL(&ch, SPELL_TSURUGI) == 100);
  command_interpreter(&ch, skills);
  assert(strstr(desc.output, "kino tsurugi") != NULL);

  command_interpreter(&ch, kino);
  assert(affected_by_spell(&ch, SPELL_TSURUGI));
  assert(GET_MANA(&ch) == 405);
  affect_from_char(&ch, SPELL_TSURUGI);
  command_interpreter(&ch, alias);
  assert(affected_by_spell(&ch, SPELL_TSURUGI));
  affect_from_char(&ch, SPELL_TSURUGI);
  free(complete_cmd_info);
  return 0;
}

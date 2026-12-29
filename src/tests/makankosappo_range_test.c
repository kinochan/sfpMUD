/* From src/: gcc -ffunction-sections -fdata-sections -I. tests/makankosappo_range_test.c act.offensive.c -Wl,--gc-sections -o /tmp/makankosappo_range_test && /tmp/makankosappo_range_test */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include "comm.h"
#include "interpreter.h"
#include "handler.h"
#include "spells.h"
#include <assert.h>

ACMD(do_makanko);

static struct room_data rooms[7];
static struct room_direction_data exits[6];
struct room_data *world = rooms;
int top_of_world = 6;
struct weather_data weather_info;
char buf[MAX_STRING_LENGTH];
const char *dirs[] = {"north", "east", "south", "west", "up", "down",
                      "northeast", "northwest", "southeast", "southwest"};
const char *abbr_dirs[] = {"n", "e", "s", "w", "u", "d", "ne", "nw", "se", "sw"};

static struct char_data attacker, victim, observer;
static struct player_special_data attacker_specials, victim_specials, observer_specials;
static struct descriptor_data descriptor;
static int damage_calls, damage_amount, damage_skill, rooms_seen, sensed;

int str_cmp(const char *a, const char *b) { return strcasecmp(a, b); }
char *two_arguments(char *argument, char *first, char *second)
{
  *first = *second = '\0';
  sscanf(argument, "%255s %255s", first, second);
  return argument + strlen(argument);
}
struct char_data *get_char_room(char *name, room_rnum room)
{
  return room == victim.in_room && !str_cmp(name, "target") ? &victim : NULL;
}
struct char_data *get_char_room_vis(struct char_data *ch, char *name)
{
  return get_char_room(name, ch->in_room);
}
int number(int from, int to) { (void)to; return from; }
void set_fighting(struct char_data *ch, struct char_data *target)
{
  FIGHTING(ch) = target;
}
int damage(struct char_data *ch, struct char_data *target, int amount, int skill)
{
  assert(ch == &attacker && target == &victim);
  damage_calls++;
  damage_amount = amount;
  damage_skill = skill;
  return 0;
}
void send_to_char(const char *message, struct char_data *ch)
{
  if (ch == &observer && strstr(message, "Makankosappo"))
    sensed++;
}
void send_to_room(const char *message, int room)
{
  (void)message;
  rooms_seen |= 1 << room;
}
void act(const char *message, int hide, struct char_data *ch,
         struct obj_data *obj, const void *target, int type)
{
  (void)message; (void)hide; (void)ch; (void)obj; (void)target; (void)type;
}

static void setup(int target_room)
{
  int i;

  memset(rooms, 0, sizeof(rooms));
  memset(exits, 0, sizeof(exits));
  memset(&attacker, 0, sizeof(attacker));
  memset(&victim, 0, sizeof(victim));
  memset(&observer, 0, sizeof(observer));
  memset(&attacker_specials, 0, sizeof(attacker_specials));
  memset(&victim_specials, 0, sizeof(victim_specials));
  memset(&observer_specials, 0, sizeof(observer_specials));
  memset(&descriptor, 0, sizeof(descriptor));
  for (i = 0; i < 6; i++) {
    exits[i].to_room = i + 1;
    rooms[i].dir_option[NORTH] = &exits[i];
  }
  attacker.player_specials = &attacker_specials;
  attacker.player.name = "Attacker";
  attacker.desc = &descriptor;
  GET_LEVEL(&attacker) = 100;
  GET_SKILL(&attacker, SKILL_MAKANKO) = 100;
  GET_MANA(&attacker) = 150;
  SET_BIT(PLR_FLAGS(&attacker), PLR_LARM | PLR_RARM);
  victim.player_specials = &victim_specials;
  victim.player.name = "Target";
  victim.in_room = target_room;
  GET_POS(&victim) = POS_STANDING;
  observer.player_specials = &observer_specials;
  GET_SKILL(&observer, SKILL_AUTOSENSE) = 100;
  SET_BIT(PRF_FLAGS(&observer), PRF_AUTOSENSE);
  rooms[1].people = &observer;
  damage_calls = damage_amount = damage_skill = rooms_seen = sensed = 0;
}

int main(void)
{
  setup(5);
  do_makanko(&attacker, "north target", 0, 0);
  assert(GET_MANA(&attacker) == 0 && damage_calls == 0);
  assert(attacker.char_specials.pending_ki_skill == SKILL_MAKANKO);
  assert(descriptor.wait == PULSE_VIOLENCE && sensed == 1);
  assert(advance_charged_ki_attack(&attacker));
  assert(damage_calls == 1 && damage_amount > 0 && damage_skill == SKILL_MAKANKO);
  assert(rooms_seen == ((1 << 1) | (1 << 2) | (1 << 3) | (1 << 4) | (1 << 5)));

  setup(6);
  do_makanko(&attacker, "north target", 0, 0);
  assert(GET_MANA(&attacker) == 150 && damage_calls == 0);
  assert(attacker.char_specials.pending_ki_skill == 0);

  setup(3);
  SET_BIT(exits[1].exit_info, EX_CLOSED);
  do_makanko(&attacker, "north target", 0, 0);
  assert(GET_MANA(&attacker) == 150 && damage_calls == 0);

  setup(3);
  do_makanko(&attacker, "north target", 0, 0);
  victim.in_room = 4;
  assert(advance_charged_ki_attack(&attacker));
  assert(damage_calls == 0);

  setup(0);
  do_makanko(&attacker, "target", 0, 0);
  assert(advance_charged_ki_attack(&attacker));
  assert(damage_calls == 1 && damage_skill == SKILL_MAKANKO && rooms_seen == 0);
  return 0;
}

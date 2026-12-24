/* macOS, from src/: clang -Wno-deprecated-declarations -Wno-format -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. tests/technique_test.c spell_parser.c -Wl,-dead_strip -o /tmp/technique_test && /tmp/technique_test */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include "comm.h"
#include "handler.h"
#include "interpreter.h"
#include "spells.h"
#include <assert.h>

ACMD(do_skill_technique);
ACMD(do_focus);
extern struct spell_info_type spell_info[];
int mag_manacost(struct char_data *ch, int spellnum);

char buf[MAX_STRING_LENGTH], buf1[MAX_STRING_LENGTH], buf2[MAX_STRING_LENGTH], arg[MAX_STRING_LENGTH];
char *OK = "Okay.\r\n";
static struct room_data room;
struct room_data *world = &room;
static char output[MAX_STRING_LENGTH];
static int affect_calls;
static struct char_data *affected;
static struct char_data *target;

void basic_mud_log(const char *format, ...) { (void)format; }
int MAX(int a, int b) { return a > b ? a : b; }
int MIN(int a, int b) { return a < b ? a : b; }
void send_to_char(const char *msg, struct char_data *ch)
{
  (void)ch;
  snprintf(output, sizeof(output), "%s", msg);
}
void act(const char *str, int hide, struct char_data *ch, struct obj_data *obj,
         const void *vict, int type)
{ (void)str; (void)hide; (void)ch; (void)obj; (void)vict; (void)type; }
int number(int from, int to) { (void)to; return from; }
void skip_spaces(char **s) { while (**s == ' ') ++*s; }
char *one_argument(char *s, char *out)
{
  skip_spaces(&s);
  while (*s && !isspace((unsigned char)*s))
    *out++ = *s++;
  *out = '\0';
  return s;
}
char *any_one_arg(char *s, char *out) { return one_argument(s, out); }
int is_abbrev(const char *a, const char *b)
{ return *a && !strncasecmp(a, b, strlen(a)); }
int isname(const char *a, const char *b) { return !strcmp(a, b); }
struct char_data *get_char_room_vis(struct char_data *ch, char *name)
{ (void)ch; return !strcmp(name, "target") ? target : NULL; }
struct char_data *get_char_vis(struct char_data *ch, char *name)
{ (void)ch; (void)name; return NULL; }
struct obj_data *get_obj_in_list_vis(struct char_data *ch, char *name, struct obj_data *list)
{ (void)ch; (void)name; (void)list; return NULL; }
struct obj_data *get_obj_vis(struct char_data *ch, char *name)
{ (void)ch; (void)name; return NULL; }
void hit(struct char_data *ch, struct char_data *victim, int type)
{ (void)ch; (void)victim; (void)type; }
int skill_message(int damage, struct char_data *ch, struct char_data *victim, int attacktype)
{ (void)damage; (void)ch; (void)victim; (void)attacktype; return 0; }
void perform_act(const char *orig, struct char_data *ch, struct obj_data *obj,
                 const void *vict, struct char_data *to)
{ (void)orig; (void)ch; (void)obj; (void)vict; (void)to; }

int mag_damage(int level, struct char_data *ch, struct char_data *victim, int spell, int save)
{ (void)level; (void)ch; (void)victim; (void)spell; (void)save; return 0; }
void mag_affects(int level, struct char_data *ch, struct char_data *victim, int spell, int save)
{ (void)level; (void)ch; (void)spell; (void)save; affected = victim; ++affect_calls; }
#define CHAR_MAGIC(name) \
  void name(int level, struct char_data *ch, struct char_data *victim, int spell, int save) \
  { (void)level; (void)ch; (void)victim; (void)spell; (void)save; }
CHAR_MAGIC(mag_unaffects)
CHAR_MAGIC(mag_points)
#define OBJ_MAGIC(name) \
  void name(int level, struct char_data *ch, struct obj_data *obj, int spell, int save) \
  { (void)level; (void)ch; (void)obj; (void)spell; (void)save; }
OBJ_MAGIC(mag_alter_objs)
OBJ_MAGIC(mag_summons)
#define GROUP_MAGIC(name) \
  void name(int level, struct char_data *ch, int spell, int save) \
  { (void)level; (void)ch; (void)spell; (void)save; }
GROUP_MAGIC(mag_groups)
GROUP_MAGIC(mag_masses)
GROUP_MAGIC(mag_areas)
void mag_creations(int level, struct char_data *ch, int spell)
{ (void)level; (void)ch; (void)spell; }
#define MANUAL_MAGIC(name) \
  ASPELL(name) { (void)level; (void)ch; (void)victim; (void)obj; }
MANUAL_MAGIC(spell_MAJIN)
MANUAL_MAGIC(spell_create_water)
MANUAL_MAGIC(spell_detect_poison)
MANUAL_MAGIC(spell_BURNING_SOULS)
MANUAL_MAGIC(spell_IDENTIFY)
MANUAL_MAGIC(spell_locate_object)
MANUAL_MAGIC(spell_summon)
MANUAL_MAGIC(spell_recall)
MANUAL_MAGIC(spell_teleport)
MANUAL_MAGIC(spell_POWER_SENSE)

int main(void)
{
  struct char_data ch = {0}, victim = {0};
  struct player_special_data specials = {0};
  struct descriptor_data desc = {0};
  char direct[] = "", old[] = " 'kino'", unlearned[] = "";
  char target_arg[] = " target", missing[] = " missing", low_energy[] = "";

  ch.player_specials = &specials;
  ch.desc = &desc;
  ch.player.name = "Tester";
  ch.player.chclass = CLASS_saiyan;
  GET_LEVEL(&ch) = 1;
  GET_POS(&ch) = POS_STANDING;
  GET_MANA(&ch) = GET_MAX_MANA(&ch) = 200;
  spell_info[SPELL_TSURUGI].min_level[CLASS_saiyan] = 10;
  spell_info[SPELL_TSURUGI].min_position = POS_FIGHTING;
  spell_info[SPELL_TSURUGI].targets = TAR_CHAR_ROOM | TAR_SELF_ONLY;
  spell_info[SPELL_TSURUGI].mana_max = 95;
  spell_info[SPELL_TSURUGI].mana_min = 72;
  spell_info[SPELL_TSURUGI].mana_change = 3;
  spell_info[SPELL_TSURUGI].routines = MAG_AFFECTS;

  do_skill_technique(&ch, unlearned, 0, SPELL_TSURUGI);
  assert(strstr(output, "unfamiliar") != NULL);
  assert(GET_MANA(&ch) == 200);
  GET_SKILL(&ch, SPELL_TSURUGI) = 100;
  assert(mag_manacost(&ch, SPELL_TSURUGI) == 95);
  do_skill_technique(&ch, direct, 0, SPELL_TSURUGI);
  assert(GET_MANA(&ch) == 105 && desc.wait == PULSE_VIOLENCE);
  assert(affect_calls == 1 && affected == &ch);
  GET_MANA(&ch) = 200;
  desc.wait = 0;
  do_focus(&ch, old, 0, 0);
  assert(GET_MANA(&ch) == 105 && desc.wait == PULSE_VIOLENCE);
  assert(affect_calls == 2 && affected == &ch);

  GET_MANA(&ch) = 20;
  do_skill_technique(&ch, low_energy, 0, SPELL_TSURUGI);
  assert(strstr(output, "haven't the energy") != NULL);
  assert(GET_MANA(&ch) == 20 && affect_calls == 2);

  spell_info[SPELL_SOLAR_FLARE].targets = TAR_CHAR_ROOM | TAR_NOT_SELF;
  spell_info[SPELL_SOLAR_FLARE].min_position = POS_STANDING;
  spell_info[SPELL_SOLAR_FLARE].routines = MAG_AFFECTS;
  GET_SKILL(&ch, SPELL_SOLAR_FLARE) = 100;
  target = &victim;
  do_skill_technique(&ch, target_arg, 0, SPELL_SOLAR_FLARE);
  assert(affect_calls == 3 && affected == &victim);
  do_skill_technique(&ch, missing, 0, SPELL_SOLAR_FLARE);
  assert(strstr(output, "Cannot find") != NULL && affect_calls == 3);
  return 0;
}

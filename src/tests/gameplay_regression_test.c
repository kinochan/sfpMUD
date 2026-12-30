/* macOS, from src/: clang -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. tests/gameplay_regression_test.c act.offensive.c act.comm.c act.informative.c act.other.c -Wl,-dead_strip -o /tmp/gameplay_regression_test && /tmp/gameplay_regression_test */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include "comm.h"
#include "interpreter.h"
#include "handler.h"
#include "spells.h"
#include <assert.h>

char buf[MAX_STRING_LENGTH], arg[MAX_STRING_LENGTH];
char *OK = "Okay.\r\n";
static struct room_data room;
struct room_data *world = &room;
room_rnum top_of_world = 0;
struct char_data *character_list;
struct weather_data weather_info;
const char *dirs[] = {"north", "east", "south", "west", "up", "down",
                      "northeast", "northwest", "southeast", "southwest", "\n"};
const char *abbr_dirs[] = {"n", "e", "s", "w", "u", "d",
                           "ne", "nw", "se", "sw", "\n"};
int MIN(int a, int b) { return a < b ? a : b; }
int MAX(int a, int b) { return a > b ? a : b; }
void send_to_room(const char *msg, int target_room) { (void)msg; (void)target_room; }
static struct char_data *target;
static int damage_result, damage_calls, requested_damage, requested_skill, act_calls, combat_mode;
static int hit_calls, hit_type, kill_calls;
static struct char_data *hit_victim;
static int attack_roll = 1;
static int strength_training_roll = 100, strength_combat_roll = 10000;
int pk_allowed = 1;
static char last_act[MAX_STRING_LENGTH], last_speech[MAX_INPUT_LENGTH];
static char last_message[MAX_STRING_LENGTH];
static char transcript[MAX_STRING_LENGTH];
struct descriptor_data *descriptor_list;
char *class_abbrevs2[] = {"Human", "Namek", "Icer", "Saiyan"};
const char *class_abbrevs[] = {"Hu", "Na", "Ic", "Sa"};

void basic_mud_log(const char *format, ...) { (void)format; }
void send_to_char(const char *msg, struct char_data *ch)
{
  (void)ch;
  snprintf(last_message, sizeof(last_message), "%s", msg);
  strncat(transcript, msg, sizeof(transcript) - strlen(transcript) - 1);
}
void half_chop(char *string, char *first, char *rest)
{
  *first = *rest = '\0';
  sscanf(string, "%s %[^\n]", first, rest);
}
long find_class_bitvector(char arg_char) { (void)arg_char; return 0; }
void hit(struct char_data *ch, struct char_data *victim, int type)
{ (void)ch; hit_victim = victim; hit_type = type; hit_calls++; }
void raw_kill(struct char_data *victim, struct char_data *ch)
{ (void)victim; (void)ch; kill_calls++; }
void check_killer(struct char_data *ch, struct char_data *victim)
{ (void)ch; (void)victim; }
void set_fighting(struct char_data *ch, struct char_data *victim)
{
  FIGHTING(ch) = victim;
  GET_POS(ch) = POS_FIGHTING;
}
void act(const char *str, int hide, struct char_data *ch, struct obj_data *obj,
         const void *vict, int type)
{
  (void)hide; (void)ch; (void)obj; (void)type;
  if (combat_mode && vict)
    assert(((const struct char_data *)vict)->player.name != NULL);
  snprintf(last_act, sizeof(last_act), "%s", str);
  act_calls++;
}
void skip_spaces(char **str) { while (**str == ' ') (*str)++; }
int str_cmp(const char *a, const char *b) { return strcasecmp(a, b); }
char *one_argument(char *argument, char *first_arg)
{
  strcpy(first_arg, argument);
  return argument + strlen(argument);
}
int number(int from, int to)
{
  if (from == 1 && to == 100) return strength_training_roll;
  if (from == 1 && to == 10000) return strength_combat_roll;
  if (from == 1 && to == 101) return attack_roll;
  return from;
}
void advance_level(struct char_data *ch) { (void)ch; }
void affect_total(struct char_data *ch) { (void)ch; }
void speech_mtrigger(struct char_data *ch, char *text)
{
  (void)ch;
  snprintf(last_speech, sizeof(last_speech), "%s", text);
}
void speech_wtrigger(struct char_data *ch, char *text) { (void)ch; (void)text; }
struct char_data *get_char_room(char *name, room_rnum target_room)
{
  (void)name; (void)target_room;
  return target;
}
char *two_arguments(char *argument, char *first_arg, char *second_arg)
{
  *first_arg = *second_arg = '\0';
  sscanf(argument, "%s %s", first_arg, second_arg);
  return argument + strlen(argument);
}
struct char_data *get_char_room_vis(struct char_data *ch, char *name)
{
  (void)ch; (void)name;
  return target;
}
int damage(struct char_data *ch, struct char_data *victim, int amount, int skill)
{
  (void)ch;
  damage_calls++;
  requested_damage = amount;
  requested_skill = skill;
  if (damage_result < 0) {
    free(victim);
    target = NULL;
  }
  return damage_result;
}

ACMD(do_kamehame);
ACMD(do_bigbang);
ACMD(do_finalflash);
ACMD(do_choukame);
ACMD(do_disk);
ACMD(do_kiblast);
ACMD(do_masenko);
ACMD(do_renzo);
ACMD(do_makanko);
ACMD(do_kishot);
ACMD(do_dball);
ACMD(do_kousen);
ACMD(do_say);
ACMD(do_osay);
ACMD(do_pushup);
ACMD(do_situp);
ACMD(do_benchpress);
ACMD(do_charge);
ACMD(do_powerup);
ACMD(do_powerdown);
ACMD(do_who);
ACMD(do_kill);
ACMD(do_knee);
ACMD(do_elbow);
ACMD(do_sweep);
ACMD(do_tailwhip);
ACMD(do_roundhouse);
ACMD(do_zanelb);
ACMD(do_hellf);
ACMD(do_kikoho);
ACMD(do_kick);
ACMD(do_punch);

static int charged_attack_pulses(int skill)
{
  switch (skill) {
  case SKILL_KIBLAST:
  case SKILL_MAKANKO: return 1;
  case SKILL_KAMEHAME:
  case SKILL_BIGBANG: return 2;
  case SKILL_CHOUKAME:
  case SKILL_FINALFLASH: return 3;
  default: return 0;
  }
}

static void init_player(struct char_data *ch, struct player_special_data *specials)
{
  memset(ch, 0, sizeof(*ch));
  memset(specials, 0, sizeof(*specials));
  ch->player_specials = specials;
  ch->player.name = "Tester";
  ch->player.chclass = CLASS_saiyan;
  GET_LEVEL(ch) = 100;
  GET_UBS(ch) = 40;
  SET_BIT(PLR_FLAGS(ch), PLR_LARM | PLR_RARM);
  memset(&room, 0, sizeof(room));
}

static void test_attacks(void)
{
  struct char_data ch;
  struct player_special_data specials;
  struct descriptor_data desc = {0};
  struct attack {
    void (*command)(struct char_data *, char *, int, int);
    int skill, cost;
  } attacks[] = {
    {do_kamehame, SKILL_KAMEHAME, 100},
    {do_bigbang, SKILL_BIGBANG, 75},
    {do_finalflash, SKILL_FINALFLASH, 125},
    {do_choukame, SKILL_CHOUKAME, 150},
    {do_disk, SKILL_DISK, 75},
    {do_kiblast, SKILL_KIBLAST, 300}
  };
  struct attack other_attacks[] = {
    {do_masenko, SKILL_MASENKO, 100},
    {do_renzo, SKILL_RENZO, 50},
    {do_makanko, SKILL_MAKANKO, 150},
    {do_kishot, SKILL_KISHOT, 25},
    {do_dball, SKILL_DBALL, 200},
    {do_kousen, SKILL_KOUSEN, 75}
  };
  char argument[] = "target";
  size_t i;
  int delay, pulse;

  combat_mode = 1;
  for (i = 0; i < sizeof(attacks) / sizeof(attacks[0]); i++) {
    init_player(&ch, &specials);
    ch.desc = &desc;
    desc.wait = 0;
    GET_SKILL(&ch, attacks[i].skill) = 100;
    GET_MANA(&ch) = attacks[i].cost;
    target = calloc(1, sizeof(*target));
    assert(target);
    target->player.name = "Target";
    GET_POS(target) = POS_STANDING;
    target->in_room = ch.in_room;
    damage_result = -1;
    damage_calls = act_calls = 0;
    attacks[i].command(&ch, argument, 0, 0);
    delay = charged_attack_pulses(attacks[i].skill);
    if (delay) {
      assert(damage_calls == 0);
      assert(ch.char_specials.pending_ki_skill == attacks[i].skill);
      assert(ch.char_specials.combat_wait == delay);
      assert(desc.wait == PULSE_VIOLENCE * delay);
      assert(GET_MANA(&ch) == 0);
      for (pulse = 0; pulse < delay; pulse++) {
        assert(advance_charged_ki_attack(&ch));
        if (pulse < delay - 1)
          assert(damage_calls == 0);
      }
    }
    assert(damage_calls == 1 && target == NULL && act_calls == (delay ? 1 : 0));
    assert(GET_MANA(&ch) == 0 && desc.wait > 0);
  }

  init_player(&ch, &specials);
  GET_SKILL(&ch, SKILL_FINALFLASH) = 100;
  GET_MANA(&ch) = 124;
  damage_calls = 0;
  do_finalflash(&ch, argument, 0, 0);
  assert(damage_calls == 0 && GET_MANA(&ch) == 124);

  GET_MANA(&ch) = 125;
  target = calloc(1, sizeof(*target));
  assert(target);
  target->player.name = "Target";
  GET_POS(target) = POS_STANDING;
  damage_result = 7;
  act_calls = 0;
  do_finalflash(&ch, argument, 0, 0);
  while (advance_charged_ki_attack(&ch))
    ;
  assert(damage_calls == 1 && GET_MANA(&ch) == 0 && act_calls == 1);

  GET_MANA(&ch) = 125;
  damage_result = 0;
  GET_SKILL(&ch, SKILL_FINALFLASH) = 1;
  act_calls = 0;
  attack_roll = 101;
  do_finalflash(&ch, argument, 0, 0);
  while (advance_charged_ki_attack(&ch))
    ;
  assert(GET_MANA(&ch) == 0 && act_calls == 1 && requested_damage == 0);
  attack_roll = 1;
  free(target);
  target = NULL;

  for (i = 0; i < sizeof(other_attacks) / sizeof(other_attacks[0]); i++) {
    init_player(&ch, &specials);
    GET_SKILL(&ch, other_attacks[i].skill) = 100;
    GET_MANA(&ch) = other_attacks[i].cost - 1;
    damage_calls = 0;
    other_attacks[i].command(&ch, argument, 0, 0);
    assert(damage_calls == 0 && GET_MANA(&ch) == other_attacks[i].cost - 1);
  }

  init_player(&ch, &specials);
  ch.desc = &desc;
  GET_SKILL(&ch, SKILL_KISHOT) = 100;
  GET_MANA(&ch) = 25;
  target = calloc(1, sizeof(*target));
  assert(target);
  target->player.name = "Target";
  damage_result = 7;
  damage_calls = 0;
  do_kishot(&ch, argument, 0, 0);
  assert(damage_calls == 1 && requested_damage > 0 &&
         requested_skill == SKILL_KISHOT && GET_MANA(&ch) == 0);

  GET_MANA(&ch) = 25;
  GET_SKILL(&ch, SKILL_KISHOT) = 1;
  damage_result = 0;
  do_kishot(&ch, argument, 0, 0);
  assert(requested_damage == 0 && GET_MANA(&ch) == 0);

  GET_MANA(&ch) = 25;
  GET_SKILL(&ch, SKILL_KISHOT) = 100;
  damage_result = -1;
  do_kishot(&ch, argument, 0, 0);
  assert(target == NULL && GET_MANA(&ch) == 0);
  combat_mode = 0;
}

static void test_charged_attack_lost_target(void)
{
  struct char_data ch;
  struct player_special_data specials;
  struct descriptor_data desc = {0};

  init_player(&ch, &specials);
  ch.desc = &desc;
  GET_SKILL(&ch, SKILL_KAMEHAME) = 100;
  GET_MANA(&ch) = 500;
  target = calloc(1, sizeof(*target));
  assert(target);
  target->player.name = "Target";
  GET_POS(target) = POS_STANDING;
  target->in_room = ch.in_room;

  damage_calls = 0;
  do_kamehame(&ch, "target", 0, 0);
  assert(GET_MANA(&ch) == 400);
  assert(advance_charged_ki_attack(&ch));
  target->in_room++;
  assert(advance_charged_ki_attack(&ch));
  assert(damage_calls == 0);
  assert(ch.char_specials.pending_ki_skill == 0);
  assert(strstr(last_message, "target is no longer here") != NULL);

  free(target);
  target = NULL;
}

static void test_attack_damage_paths(void)
{
  struct char_data ch;
  struct player_special_data specials;
  struct descriptor_data desc = {0};
  struct attack {
    void (*command)(struct char_data *, char *, int, int);
    int skill, cost;
  } attacks[] = {
    {do_sweep, SKILL_SWEEP, 0}, {do_tailwhip, SKILL_TAILWHIP, 0},
    {do_knee, SKILL_KNEE, 0}, {do_elbow, SKILL_ELBOW, 0},
    {do_roundhouse, SKILL_ROUNDHOUSE, 0}, {do_zanelb, SKILL_ZANELB, 0},
    {do_hellf, SKILL_HELLF, 0}, {do_kamehame, SKILL_KAMEHAME, 100},
    {do_bigbang, SKILL_BIGBANG, 75}, {do_finalflash, SKILL_FINALFLASH, 125},
    {do_choukame, SKILL_CHOUKAME, 150}, {do_disk, SKILL_DISK, 75},
    {do_masenko, SKILL_MASENKO, 100}, {do_renzo, SKILL_RENZO, 50},
    {do_makanko, SKILL_MAKANKO, 150}, {do_kishot, SKILL_KISHOT, 25},
    {do_kikoho, SKILL_KIKOHO, 0}, {do_dball, SKILL_DBALL, 200},
    {do_kousen, SKILL_KOUSEN, 75}, {do_kiblast, SKILL_KIBLAST, 300}
  };
  size_t i;
  int outcome, delay, pulse;

  combat_mode = 1;
  for (i = 0; i < sizeof(attacks) / sizeof(attacks[0]); i++) {
    for (outcome = 0; outcome < 3; outcome++) {
      init_player(&ch, &specials);
      ch.desc = &desc;
      desc.wait = 0;
      SET_BIT(PLR_FLAGS(&ch), PLR_LLEG | PLR_RLEG | PLR_TAIL);
      GET_SKILL(&ch, attacks[i].skill) = 100;
      GET_MANA(&ch) = 10000;
      GET_HIT(&ch) = 100000;
      GET_LBS(&ch) = 40;
      target = calloc(1, sizeof(*target));
      assert(target);
      target->player.name = "Target";
      GET_POS(target) = POS_STANDING;
      target->in_room = ch.in_room;
      attack_roll = outcome == 1 ? 101 : 1;
      damage_result = outcome == 0 ? 7 : outcome == 1 ? 0 : -1;
      damage_calls = act_calls = 0;
      attacks[i].command(&ch, "target", 0, 0);
      delay = charged_attack_pulses(attacks[i].skill);
      if (delay) {
        assert(damage_calls == 0);
        for (pulse = 0; pulse < delay; pulse++)
          assert(advance_charged_ki_attack(&ch));
      }
      assert(damage_calls == 1 && requested_skill == attacks[i].skill);
      assert((requested_damage > 0) == (outcome != 1));
      assert(GET_MANA(&ch) == 10000 - attacks[i].cost && desc.wait > 0);
      assert(act_calls == (delay ? 1 : 0));
      if (target)
        free(target);
      target = NULL;
    }
  }
  attack_roll = 1;
  combat_mode = 0;
}

static void test_basic_attacks(void)
{
  struct char_data ch, victim;
  struct player_special_data specials, victim_specials;
  struct descriptor_data desc = {0};
  struct {
    void (*command)(struct char_data *, char *, int, int);
    int type, limbs, one_limb;
  } attacks[] = {
    {do_kick, TYPE_KICK, PLR_LLEG | PLR_RLEG, PLR_LLEG},
    {do_punch, TYPE_PUNCH, PLR_LARM | PLR_RARM, PLR_LARM}
  };
  size_t i;

  for (i = 0; i < sizeof(attacks) / sizeof(attacks[0]); i++) {
    init_player(&ch, &specials);
    memset(&victim, 0, sizeof(victim));
    memset(&victim_specials, 0, sizeof(victim_specials));
    victim.player_specials = &victim_specials;
    ch.desc = &desc;
    SET_BIT(PLR_FLAGS(&ch), attacks[i].limbs);
    target = &victim;
    hit_calls = 0;
    desc.wait = 0;
    attacks[i].command(&ch, "target", 0, 0);
    assert(hit_calls == 1 && hit_victim == &victim && hit_type == attacks[i].type);
    assert(desc.wait > 0);

    FIGHTING(&ch) = &victim;
    target = NULL;
    attacks[i].command(&ch, "", 0, 0);
    assert(hit_calls == 2 && hit_victim == &victim);
    attacks[i].command(&ch, "missing", 0, 0);
    assert(hit_calls == 2);

    target = &ch;
    attacks[i].command(&ch, "self", 0, 0);
    assert(hit_calls == 2);
    target = &victim;
    REMOVE_BIT(PLR_FLAGS(&ch), attacks[i].limbs);
    attacks[i].command(&ch, "target", 0, 0);
    assert(hit_calls == 2);
    SET_BIT(PLR_FLAGS(&ch), attacks[i].one_limb);
    attacks[i].command(&ch, "target", 0, 0);
    assert(hit_calls == 3);

    pk_allowed = 0;
    attacks[i].command(&ch, "target", 0, 0);
    assert(hit_calls == 3 && strstr(last_message, "murder"));
    SET_BIT(MOB_FLAGS(&victim), MOB_ISNPC);
    attacks[i].command(&ch, "target", 0, 0);
    assert(hit_calls == 4);
    pk_allowed = 1;
  }
  target = NULL;
}

static void test_speech(void)
{
  struct char_data ch;
  struct player_special_data specials;
  void (*commands[])(struct char_data *, char *, int, int) = {do_say, do_osay};
  const char *input[] = {".", "..", "..."};
  const char *expected[] = {".", "..", "."};
  size_t i, j;

  init_player(&ch, &specials);
  for (i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
    for (j = 0; j < sizeof(input) / sizeof(input[0]); j++) {
      char *text = strdup(input[j]);
      assert(text);
      commands[i](&ch, text, 0, 0);
      assert(strcmp(last_speech, expected[j]) == 0);
      free(text);
    }
  }
}

static void test_melee_skills(void)
{
  struct char_data ch, victim;
  struct player_special_data specials;
  struct descriptor_data desc = {0};
  struct {
    void (*command)(struct char_data *, char *, int, int);
    int skill;
  } skills[] = {{do_knee, SKILL_KNEE}, {do_elbow, SKILL_ELBOW}};
  size_t i;

  for (i = 0; i < sizeof(skills) / sizeof(skills[0]); i++) {
    init_player(&ch, &specials);
    memset(&victim, 0, sizeof(victim));
    ch.desc = &desc;
    SET_BIT(PLR_FLAGS(&ch), PLR_LLEG | PLR_RLEG);
    GET_SKILL(&ch, skills[i].skill) = 100;
    target = &victim;
    damage_result = 25;
    damage_calls = 0;
    desc.wait = 0;
    skills[i].command(&ch, "target", 0, 0);
    assert(damage_calls == 1 && requested_damage > 0 &&
           requested_skill == skills[i].skill && desc.wait > 0);

    GET_SKILL(&ch, skills[i].skill) = 1;
    damage_calls = 0;
    skills[i].command(&ch, "target", 0, 0);
    assert(damage_calls == 1 && requested_damage == 0 &&
           requested_skill == skills[i].skill);
  }
  target = NULL;
}

static void test_kill_self(void)
{
  struct char_data ch, other;
  struct player_special_data specials, other_specials;
  char messages[8][MAX_STRING_LENGTH];
  int i, j;

  init_player(&ch, &specials);
  init_player(&other, &other_specials);
  target = &ch;
  hit_calls = kill_calls = act_calls = 0;
  for (i = 0; i < 8; i++) {
    do_kill(&ch, "self", 0, 0);
    snprintf(messages[i], sizeof(messages[i]), "%s", last_message);
    for (j = 0; j < i; j++)
      assert(strcmp(messages[i], messages[j]) != 0);
  }
  do_kill(&ch, "self", 0, 0);
  assert(strcmp(last_message, messages[0]) == 0);
  assert(hit_calls == 0 && kill_calls == 0 && act_calls == 0);

  target = &other;
  do_kill(&other, "me", 0, 0);
  assert(strcmp(last_message, messages[0]) == 0);
  GET_LEVEL(&other) = LVL_IMPL;
  do_kill(&other, "self", 0, 0);
  assert(strcmp(last_message, messages[1]) == 0 && kill_calls == 0);

  target = &other;
  GET_POS(&ch) = POS_STANDING;
  do_kill(&ch, "opponent", 0, 0);
  assert(hit_calls == 1 && kill_calls == 0);
  GET_LEVEL(&ch) = LVL_IMPL;
  do_kill(&ch, "opponent", 0, 0);
  assert(kill_calls == 1);
  SET_BIT(MOB_FLAGS(&ch), MOB_ISNPC);
  target = &ch;
  do_kill(&ch, "self", 0, 0);
  assert(strstr(last_message, "You hit yourself") != NULL);
  target = NULL;
}

static void test_charge(void)
{
  struct char_data ch;
  struct player_special_data specials;
  struct char_data opponent = {0};
  struct descriptor_data desc = {0};

  init_player(&ch, &specials);
  GET_MANA(&ch) = GET_MAX_MANA(&ch) = 1000;
  ch.desc = &desc;
  FIGHTING(&ch) = &opponent;
  do_charge(&ch, "low", 0, 0);
  assert(GET_MANA(&ch) == 900 && AFF_FLAGGED(&ch, AFF_CHARGEL));
  assert(ch.char_specials.combat_wait == 2);
  assert(desc.wait == PULSE_VIOLENCE * 2);
  do_charge(&ch, "high", 0, 0);
  assert(GET_MANA(&ch) == 700 && AFF_FLAGGED(&ch, AFF_CHARGEH));
  assert(!AFF_FLAGGED(&ch, AFF_CHARGEL | AFF_CHARGEM));
  do_charge(&ch, "invert", 0, 0);
  assert(GET_MANA(&ch) == 1000);
  assert(ch.char_specials.combat_wait == 2);
  assert(desc.wait == PULSE_VIOLENCE * 2);
  assert(!AFF_FLAGGED(&ch, AFF_CHARGEL | AFF_CHARGEM | AFF_CHARGEH));
  ch.char_specials.combat_wait = 0;
  desc.wait = 0;
  GET_MANA(&ch) = 299;
  do_charge(&ch, "high", 0, 0);
  assert(GET_MANA(&ch) == 299);
  assert(ch.char_specials.combat_wait == 0 && desc.wait == 0);
  assert(!AFF_FLAGGED(&ch, AFF_CHARGEL | AFF_CHARGEM | AFF_CHARGEH));
}

static void test_who_order(void)
{
  struct char_data chars[4];
  struct player_special_data specials[4];
  struct descriptor_data descs[4] = {0};
  char *names[] = {"Lowbie", "Wizard", "Veteran", "Tuskino"};
  long long levels[] = {5, LVL_IMMORT, 500, LVL_1000013};
  char *low, *wizard, *veteran, *owner, *staff, *warriors;
  int i;

  for (i = 0; i < 4; i++) {
    init_player(&chars[i], &specials[i]);
    chars[i].player.name = names[i];
    chars[i].player.title = "";
    chars[i].player.level = levels[i];
    chars[i].desc = &descs[i];
    descs[i].character = &chars[i];
    descs[i].connected = CON_PLAYING;
    descs[i].next = i < 3 ? &descs[i + 1] : NULL;
  }
  descriptor_list = descs;

  transcript[0] = '\0';
  do_who(&chars[0], "", 0, 0);
  staff = strstr(transcript, "Staff");
  owner = strstr(transcript, "&16T&09u");
  wizard = strstr(transcript, "Wizard");
  warriors = strstr(transcript, "Warriors &15]");
  veteran = strstr(transcript, "Veteran");
  low = strstr(transcript, "Lowbie");
  assert(staff && owner && wizard && warriors && veteran && low);
  assert(staff < owner && owner < wizard && wizard < warriors);
  assert(warriors < veteran && veteran < low);
  assert(strstr(transcript, "4 &15warriors") == NULL);
  assert(strstr(transcript, "&144&00 &15warriors") != NULL);

  transcript[0] = '\0';
  do_who(&chars[0], "-s", 0, 0);
  assert(strstr(transcript, "format:") == NULL);
  assert(strstr(transcript, "Wizard") < strstr(transcript, "Veteran"));
  descriptor_list = NULL;
}

static void test_powerup_buildup(void)
{
  struct char_data ch, opponent = {0};
  struct player_special_data specials;

  init_player(&ch, &specials);
  character_list = &ch;
  ch.next = NULL;
  SET_SKILL(&ch, SKILL_POWERUP, 100);
  GET_POS(&ch) = POS_STANDING;
  GET_MAX_MANA(&ch) = 1000;
  GET_MANA(&ch) = 0;
  do_powerup(&ch, "", 0, 0);
  assert(GET_MANA(&ch) == 0 && ch.char_specials.powerup_ticks == 4);
  assert(!ch.char_specials.powerup_in_combat);
  assert(strstr(last_act, "&16black aura") != NULL);
  assert(!strcmp(current_aura(&ch)->label, "Black"));
  GET_AURA(&ch) = AURA_GREEN;
  assert(!strcmp(current_aura(&ch)->code, "&10"));
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);
  assert(!strcmp(current_aura(&ch)->label, "Yellow"));
  SET_BIT(PLR_FLAGS(&ch), PLR_ssjg);
  assert(!strcmp(current_aura(&ch)->label, "Red"));
  SET_BIT(PLR_FLAGS(&ch), PLR_ssjBlue);
  assert(!strcmp(current_aura(&ch)->label, "Blue"));
  /* The same flags mean other forms for non-Saiyans. */
  ch.player.chclass = CLASS_Human;
  assert(!strcmp(current_aura(&ch)->label, "Green"));
  perform_powerup_tick();
  assert(GET_MANA(&ch) == 250);
  do_powerup(&ch, "", 0, 0);
  assert(ch.char_specials.powerup_ticks == 3);

  interrupt_powerup(&ch);
  perform_powerup_tick();
  assert(GET_MANA(&ch) == 250 && ch.char_specials.powerup_ticks == 0);

  FIGHTING(&ch) = &opponent;
  GET_MANA(&ch) = 900;
  do_powerup(&ch, "", 0, 0);
  assert(ch.char_specials.powerup_ticks == 1);
  assert(ch.char_specials.powerup_in_combat);
  perform_powerup_tick();
  assert(GET_MANA(&ch) == 1000 && ch.char_specials.powerup_ticks == 0);

  /* An uneven maximum must still reach each description in order. */
  GET_MAX_MANA(&ch) = 1003;
  GET_MANA(&ch) = 0;
  do_powerup(&ch, "", 0, 0);
  assert(strstr(last_act, "begins powering up") != NULL);
  perform_powerup_tick();
  assert(strstr(last_act, "keeps powering up!&00") != NULL);
  perform_powerup_tick();
  assert(strstr(last_act, "Rocks begin floating") != NULL);
  perform_powerup_tick();
  assert(strstr(last_act, "ground cracks") != NULL);
  perform_powerup_tick();
  assert(strstr(last_act, "one last scream") != NULL);

  SET_SKILL(&ch, SKILL_POWERDOWN, 100);
  GET_MAX_MANA(&ch) = 2000000000;
  GET_MANA(&ch) = 2000000000;
  do_powerdown(&ch, "50", 0, 0);
  assert(GET_MANA(&ch) == 1000000000);
  do_powerdown(&ch, "30%", 0, 0);
  assert(GET_MANA(&ch) == 600000000);
  do_powerdown(&ch, "80", 0, 0);
  do_powerdown(&ch, "100", 0, 0);
  do_powerdown(&ch, "-5", 0, 0);
  do_powerdown(&ch, "junk", 0, 0);
  assert(GET_MANA(&ch) == 600000000);
  do_powerup(&ch, "", 0, 0);
  do_powerdown(&ch, "", 0, 0);
  assert(GET_MANA(&ch) == 0 && ch.char_specials.powerup_ticks == 0);
  character_list = NULL;
}

static void test_training(void)
{
  struct char_data ch;
  struct player_special_data specials;
  void (*commands[])(struct char_data *, char *, int, int) = {do_pushup, do_benchpress};
  const struct { int flag, cost; } levels[] = {
    {ROOM_GRAV100, 150}, {ROOM_GRAV200, 250},
    {ROOM_GRAV300, 350}, {ROOM_GRAV400, 450}
  };
  const struct { int flag, cost; } situp_levels[] = {
    {ROOM_GRAV10, 10}, {ROOM_GRAV100, 30}, {ROOM_GRAV200, 40},
    {ROOM_GRAV300, 80}, {ROOM_GRAV400, 150}
  };
  size_t i, j;

  for (i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
    for (j = 0; j < sizeof(levels) / sizeof(levels[0]); j++) {
      init_player(&ch, &specials);
      room.room_flags = levels[j].flag;
      GET_MOVE(&ch) = levels[j].cost - 1;
      commands[i](&ch, "", 0, 0);
      assert(GET_MOVE(&ch) == levels[j].cost - 1 && GET_EXP(&ch) == 0);
      GET_MOVE(&ch) = levels[j].cost;
      commands[i](&ch, "", 0, 0);
      assert(GET_MOVE(&ch) == 0 && GET_EXP(&ch) > 0);
    }
    init_player(&ch, &specials);
    room.room_flags = ROOM_GRAV100;
    GET_MOVE(&ch) = 600;
    commands[i](&ch, "", 0, 0);
    assert(GET_MOVE(&ch) == 450 && GET_EXP(&ch) > 0);

    init_player(&ch, &specials);
    GET_MOVE(&ch) = 16;
    commands[i](&ch, "", 0, 0);
    assert(GET_MOVE(&ch) == 6 && GET_EXP(&ch) > 0);
  }

  for (i = 0; i < sizeof(situp_levels) / sizeof(situp_levels[0]); i++) {
    init_player(&ch, &specials);
    room.room_flags = situp_levels[i].flag;
    ch.real_abils.ubs = 40;
    ch.real_abils.lbs = 40;
    GET_MOVE(&ch) = situp_levels[i].cost - 1;
    do_situp(&ch, "", 0, 0);
    assert(GET_MOVE(&ch) == situp_levels[i].cost - 1 && GET_EXP(&ch) == 0);
    assert(specials.saved.strength_training_actions == 0);

    GET_MOVE(&ch) = situp_levels[i].cost;
    do_situp(&ch, "", 0, 0);
    assert(GET_MOVE(&ch) == 0 && GET_EXP(&ch) > 0);
    assert(specials.saved.strength_training_actions == 1);
    assert(ch.real_abils.ubs == 40 && ch.real_abils.lbs == 40);
  }

  init_player(&ch, &specials);
  room.room_flags = ROOM_SPIRIT;
  GET_MOVE(&ch) = 549;
  do_benchpress(&ch, "", 0, 0);
  assert(GET_MOVE(&ch) == 549 && GET_EXP(&ch) == 0);
  GET_MOVE(&ch) = 550;
  do_benchpress(&ch, "", 0, 0);
  assert(GET_MOVE(&ch) == 0 && GET_EXP(&ch) > 0);

  init_player(&ch, &specials);
  GET_MOVE(&ch) = 16;
  do_pushup(&ch, "", 0, 0);
  assert(specials.saved.strength_training_actions == 1);
  GET_MOVE(&ch) = 16;
  do_situp(&ch, "", 0, 0);
  assert(specials.saved.strength_training_actions == 2);
  GET_MOVE(&ch) = 16;
  do_benchpress(&ch, "", 0, 0);
  assert(specials.saved.strength_training_actions == 3);

  init_player(&ch, &specials);
  ch.real_abils.ubs = ch.real_abils.lbs = 40;
  GET_UBS(&ch) = GET_LBS(&ch) = 40;
  GET_MOVE(&ch) = 60;
  GET_EXP(&ch) = GET_LEVEL(&ch) * 2000;
  SET_BIT(PRF_FLAGS(&ch), PRF_CAMP);
  strength_training_roll = 1;
  do_pushup(&ch, "", 0, 0);
  assert(GET_LEVEL(&ch) == 100 && GET_EXP(&ch) == 200000);
  assert(ch.real_abils.ubs == 40 && ch.real_abils.lbs == 40);
  assert(specials.saved.strength_training_actions == 0);

  init_player(&ch, &specials);
  GET_MOVE(&ch) = 9;
  GET_EXP(&ch) = GET_LEVEL(&ch) * 2000;
  do_pushup(&ch, "", 0, 0);
  assert(GET_LEVEL(&ch) == 100 && GET_EXP(&ch) == 200000);
  assert(specials.saved.strength_training_actions == 0);
  strength_training_roll = 100;

  init_player(&ch, &specials);
  ch.real_abils.ubs = ch.real_abils.lbs = 40;
  GET_UBS(&ch) = GET_LBS(&ch) = 40;
  GET_MOVE(&ch) = 10;
  GET_EXP(&ch) = GET_LEVEL(&ch) * 2000 - 1;
  do_situp(&ch, "", 0, 0);
  assert(GET_LEVEL(&ch) == 101 && GET_EXP(&ch) == 1);
  assert(ch.real_abils.ubs == 40 && ch.real_abils.lbs == 40);
  assert(strstr(last_message, "new level") != NULL);
}

static void test_strength_training_growth(void)
{
  struct char_data ch;
  struct player_special_data specials;
  int i;

  init_player(&ch, &specials);
  ch.real_abils.str = 15;
  strength_training_roll = 20;
  for (i = 0; i < 99; i++)
    strength_training_action(&ch, TRUE);
  assert(ch.real_abils.str == 15);
  assert(specials.saved.strength_training_actions == 99);
  strength_training_action(&ch, TRUE);
  assert(ch.real_abils.str == 16);
  assert(specials.saved.strength_training_actions == 0);

  strength_training_roll = 21;
  for (i = 0; i < 100; i++)
    strength_training_action(&ch, TRUE);
  assert(ch.real_abils.str == 16);
  assert(specials.saved.strength_training_actions == 0);

  strength_combat_roll = 10000;
  strength_training_action(&ch, FALSE);
  assert(ch.real_abils.str == 16);
  strength_combat_roll = 1;
  strength_training_action(&ch, FALSE);
  assert(ch.real_abils.str == 17);

  ch.real_abils.str = 100;
  strength_training_action(&ch, FALSE);
  assert(ch.real_abils.str == 100);
  strength_training_roll = 100;
  strength_combat_roll = 10000;
}

int main(void)
{
  test_attacks();
  test_charged_attack_lost_target();
  test_attack_damage_paths();
  test_basic_attacks();
  test_speech();
  test_melee_skills();
  test_kill_self();
  test_training();
  test_strength_training_growth();
  test_charge();
  test_who_order();
  test_powerup_buildup();
  return 0;
}

/* macOS, from src/: clang -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. tests/combat_scaling_test.c fight.c utils.c -Wl,-dead_strip -o /tmp/combat_scaling_test && /tmp/combat_scaling_test */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include "comm.h"
#include "spells.h"
#include <assert.h>
#include <limits.h>

int player_combat_damage(const struct char_data *ch,
                         const struct char_data *victim, int multiplier);
void strength_training_action(struct char_data *ch, int strenuous)
{
  (void)ch;
  (void)strenuous;
}
int player_technique_damage(struct char_data *ch, struct char_data *victim,
                            int dam, int attacktype);
int apply_combat_damage(struct char_data *ch, struct char_data *victim,
                        int dam, int attacktype);
int skill_message(int dam, struct char_data *ch, struct char_data *victim,
                  int attacktype);
void dam_message(int dam, struct char_data *ch, struct char_data *victim,
                 int attacktype);
struct message_list fight_messages[MAX_MESSAGES];
struct str_app_type str_app[101];
FILE *logfile;
char buf2[MAX_STRING_LENGTH];
static struct char_data *message_attacker, *message_victim;
static char attacker_damage[128], victim_damage[128], room_damage[128];
static char attacker_action[512], victim_action[512], room_action[512];
static int attacker_count, victim_count, room_count;

unsigned long circle_random(void) { return 20; }

void send_to_char(const char *text, struct char_data *ch)
{
  if (!strstr(text, " damage"))
    return;
  if (ch == message_attacker) {
    snprintf(attacker_damage, sizeof(attacker_damage), "%s", text);
    attacker_count++;
  } else if (ch == message_victim) {
    snprintf(victim_damage, sizeof(victim_damage), "%s", text);
    victim_count++;
  }
}

void act(const char *text, int hide, struct char_data *ch, struct obj_data *obj,
         const void *victim, int type)
{
  (void)hide; (void)ch; (void)obj; (void)victim;
  if (type == TO_CHAR)
    snprintf(attacker_action, sizeof(attacker_action), "%s", text);
  if ((type & ~TO_SLEEP) == TO_VICT)
    snprintf(victim_action, sizeof(victim_action), "%s", text);
  if (type == TO_NOTVICT) {
    snprintf(room_action, sizeof(room_action), "%s", text);
    if (strstr(text, " damage")) {
      snprintf(room_damage, sizeof(room_damage), "%s", text);
      room_count++;
    }
  }
}

static void reset_damage_messages(void)
{
  attacker_damage[0] = victim_damage[0] = room_damage[0] = '\0';
  attacker_action[0] = victim_action[0] = room_action[0] = '\0';
  attacker_count = victim_count = room_count = 0;
}

static void test_attack_messages(void)
{
  struct char_data attacker = {0}, victim = {0};
  struct player_special_data attacker_specials = {0}, victim_specials = {0};
  struct msg_type messages = {"attacker", "victim", "room"};
  struct message_type entry = {messages, messages, messages, messages, NULL};
  int skills[] = {
    SKILL_BACKSTAB, SKILL_SWEEP, SKILL_TAILWHIP, SKILL_KNEE, SKILL_ELBOW,
    SKILL_ROUNDHOUSE, SKILL_ZANELB, SKILL_HELLF, SKILL_KAMEHAME,
    SKILL_BIGBANG, SKILL_FINALFLASH, SKILL_CHOUKAME, SKILL_DISK,
    SKILL_MASENKO, SKILL_RENZO, SKILL_MAKANKO, SKILL_KISHOT, SKILL_KIKOHO,
    SKILL_DBALL, SKILL_KOUSEN, SKILL_KIBLAST
  };
  struct { int skill, message_type; } legacy[] = {
    {SKILL_DISK, 5}, {SKILL_KIKOHO, 6}, {SKILL_MASENKO, 8},
    {SKILL_DBALL, 10}, {SKILL_HELLF, 22}, {SKILL_KAMEHAME, 32},
    {SKILL_MAKANKO, 54}, {SKILL_CHOUKAME, 55}, {SKILL_BIGBANG, 56}
  };
  size_t i;
  int registered;

  attacker.player_specials = &attacker_specials;
  victim.player_specials = &victim_specials;
  message_attacker = &attacker;
  message_victim = &victim;
  fight_messages[0].number_of_attacks = 1;
  fight_messages[0].msg = &entry;
  for (i = 0; i < sizeof(skills) / sizeof(skills[0]); i++) {
    for (registered = 0; registered <= 1; registered++) {
      fight_messages[0].a_type = registered ? skills[i] : 0;
      GET_POS(&victim) = POS_FIGHTING;
      reset_damage_messages();
      assert(skill_message(1250000, &attacker, &victim, skills[i]));
      assert(strstr(attacker_damage, "1,250,000 damage") != NULL);
      assert(strcmp(attacker_damage, victim_damage) == 0);
      assert(strstr(room_damage, "1,250,000 damage") != NULL);
      assert(attacker_count == 1 && victim_count == 1 && room_count == 1);
      assert(attacker_action[0]);

      GET_POS(&victim) = POS_DEAD;
      reset_damage_messages();
      assert(skill_message(625000, &attacker, &victim, skills[i]));
      assert(strstr(attacker_damage, "625,000 damage") != NULL);
      assert(strcmp(attacker_damage, victim_damage) == 0);
      assert(strstr(room_damage, "625,000 damage") != NULL);
      assert(attacker_count == 1 && victim_count == 1 && room_count == 1);

      GET_POS(&victim) = POS_FIGHTING;
      reset_damage_messages();
      assert(skill_message(0, &attacker, &victim, skills[i]));
      assert(!attacker_damage[0] && !victim_damage[0] && !room_damage[0]);
      assert(attacker_action[0]);
    }
  }
  for (i = 0; i < sizeof(legacy) / sizeof(legacy[0]); i++) {
    fight_messages[0].a_type = legacy[i].message_type;
    reset_damage_messages();
    assert(skill_message(1250000, &attacker, &victim, legacy[i].skill));
    assert(strcmp(attacker_action, "attacker") == 0);
    assert(attacker_count == 1 && victim_count == 1 && room_count == 1);
  }

  fight_messages[0].a_type = TYPE_HIT;
  reset_damage_messages();
  assert(skill_message(625000, &attacker, &victim, TYPE_HIT));
  assert(attacker_count == 1 && victim_count == 1 && room_count == 1);
  reset_damage_messages();
  dam_message(625000, &attacker, &victim, TYPE_HIT);
  assert(strstr(attacker_action, "[&14625000") != NULL);
  assert(strstr(victim_action, "[&09625000") != NULL);
  assert(strstr(room_action, "[&14625000") != NULL);
  reset_damage_messages();
  dam_message(0, &attacker, &victim, TYPE_HIT);
  assert(strstr(room_action, "[&14") == NULL);
  reset_damage_messages();
  dam_message(625000, &attacker, &victim, TYPE_KICK);
  assert(strstr(attacker_action, "kick") != NULL);
  assert(strstr(attacker_action, "[&14625000") != NULL);
  assert(strstr(victim_action, "[&09625000") != NULL);
  assert(strstr(room_action, "[&14625000") != NULL);
  reset_damage_messages();
  dam_message(625000, &attacker, &victim, TYPE_PUNCH);
  assert(strstr(attacker_action, "punch") != NULL);
  assert(strstr(attacker_action, "[&14625000") != NULL);

  fight_messages[0].a_type = SPELL_POISON;
  reset_damage_messages();
  assert(skill_message(1250000, &attacker, &victim, SPELL_POISON));
  assert(!attacker_damage[0] && !victim_damage[0] && !room_damage[0]);
  message_attacker = message_victim = NULL;
}

static void test_melee_attack_bonuses(void)
{
  struct char_data attacker = {0}, victim = {0}, mob = {0};
  struct obj_data weapon = {0}, wrist = {0};
  int skills[] = {SKILL_KNEE, SKILL_ELBOW};
  size_t i;

  GET_POS(&victim) = GET_POS(&mob) = POS_FIGHTING;
  SET_BIT(MOB_FLAGS(&mob), MOB_ISNPC);
  GET_MAX_HIT(&attacker) = 1;
  GET_DAMROLL(&attacker) = 19;
  for (i = 0; i < sizeof(skills) / sizeof(skills[0]); i++) {
    assert(player_technique_damage(&attacker, &victim, 1, skills[i]) == 25);
    assert(player_technique_damage(&attacker, &mob, 1, skills[i]) == 25);
    assert(player_technique_damage(&attacker, &mob, 0, skills[i]) == 0);
  }

  GET_OBJ_TYPE(&weapon) = ITEM_WEAPON;
  GET_OBJ_VAL(&weapon, 1) = 1;
  GET_OBJ_VAL(&weapon, 2) = 6;
  GET_OBJ_TYPE(&wrist) = ITEM_ATTACH;
  GET_OBJ_VAL(&wrist, 1) = 1;
  GET_OBJ_VAL(&wrist, 2) = 6;
  GET_EQ(&attacker, WEAR_WIELD) = &weapon;
  GET_EQ(&attacker, WEAR_WRIST_L) = &wrist;
  str_app[0].todam = 4;
  for (i = 0; i < sizeof(skills) / sizeof(skills[0]); i++)
    assert(player_technique_damage(&attacker, &mob, 1, skills[i]) == 38);
  str_app[0].todam = 0;

  GET_DAMROLL(&attacker) = INT_MAX;
  assert(player_technique_damage(&attacker, &mob, 1, SKILL_KNEE) == INT_MAX);

  SET_BIT(MOB_FLAGS(&attacker), MOB_ISNPC);
  GET_HIT(&victim) = 100;
  assert(apply_combat_damage(&attacker, &victim, 17, SKILL_ELBOW) == 17);
  assert(GET_HIT(&victim) == 83);
}

int main(void)
{
  struct char_data attacker = {0}, victim = {0}, mob = {0};
  int equal, tired, weaker;

  GET_LEVEL(&attacker) = GET_LEVEL(&victim) = 1000000;
  GET_MANA(&attacker) = GET_MANA(&victim) = 28000000;
  GET_POS(&victim) = GET_POS(&mob) = POS_FIGHTING;
  GET_MAX_MANA(&attacker) = GET_MAX_MANA(&victim) = 28000000;
  GET_MAX_HIT(&attacker) = GET_MAX_HIT(&victim) = 30000000;
  GET_MOVE(&attacker) = GET_MAX_MOVE(&attacker) = 50000000;
  equal = player_combat_damage(&attacker, &victim, 100);
  assert(equal == 1000000);
  assert(player_combat_damage(&attacker, &victim, 200) == 2 * equal);
  assert(player_technique_damage(&attacker, &victim, 1, SKILL_KISHOT) == 1800000);
  assert(player_technique_damage(&attacker, &victim, 1, SKILL_RENZO) == 1400000);
  assert(player_technique_damage(&attacker, &victim, 1, SKILL_FINALFLASH) == 2300000);
  assert(player_technique_damage(&attacker, &victim, 1, SKILL_KNEE) == 1250000);
  assert(player_technique_damage(&attacker, &victim, 1, SKILL_ELBOW) == 1250000);
  GET_STR(&attacker) = 1000;
  assert(player_technique_damage(&attacker, &victim, 1, SKILL_KISHOT) == 1800000);
  GET_STR(&attacker) = 0;
  GET_MANA(&attacker) /= 2;
  assert(player_technique_damage(&attacker, &victim, 1, SKILL_KISHOT) == 900000);
  GET_MANA(&attacker) = GET_MAX_MANA(&attacker);
  GET_MAX_MANA(&attacker) *= 2;
  GET_MANA(&attacker) = GET_MAX_MANA(&attacker);
  assert(player_technique_damage(&attacker, &victim, 1, SKILL_KISHOT) > 1800000);
  GET_MAX_MANA(&attacker) /= 2;
  GET_MANA(&attacker) = GET_MAX_MANA(&attacker);
  GET_HIT(&victim) = 30000000;
  SET_BIT(AFF_FLAGS(&victim), AFF_BARRIER);
  assert(apply_combat_damage(&attacker, &victim, 1, SKILL_KNEE) == 625000);
  assert(GET_HIT(&victim) == 29375000);
  REMOVE_BIT(AFF_FLAGS(&victim), AFF_BARRIER);
  GET_HIT(&victim) = 30000000;
  assert(apply_combat_damage(&attacker, &victim, 1, SKILL_KAMEHAME) == 2500000);
  assert(GET_HIT(&victim) == 27500000);
  SET_BIT(AFF_FLAGS(&victim), AFF_BARRIER);
  assert(apply_combat_damage(&attacker, &victim, 1, SKILL_KAMEHAME) == 1250000);
  assert(GET_HIT(&victim) == 26250000);
  REMOVE_BIT(AFF_FLAGS(&victim), AFF_BARRIER);
  GET_HIT(&victim) = INT_MIN;
  assert(apply_combat_damage(&attacker, &victim, 1, SKILL_KAMEHAME) == 2500000);
  assert(GET_HIT(&victim) == INT_MIN);
  SET_BIT(AFF_FLAGS(&attacker), AFF_CHARGEM);
  assert(player_technique_damage(&attacker, &victim, 1, SKILL_KAMEHAME) ==
         3750000);
  assert(!AFF_FLAGGED(&attacker, AFF_CHARGEM));
  SET_BIT(AFF_FLAGS(&attacker), AFF_CHARGEH);
  assert(player_technique_damage(&attacker, &victim, 1, SKILL_KISHOT) == 3600000);
  assert(!AFF_FLAGGED(&attacker, AFF_CHARGEH));
  SET_BIT(AFF_FLAGS(&attacker), AFF_CHARGEH);
  assert(player_technique_damage(&attacker, &victim, 0, SKILL_KAMEHAME) == 0);
  assert(!AFF_FLAGGED(&attacker, AFF_CHARGEH));
  SET_BIT(AFF_FLAGS(&attacker), AFF_CHARGEL);
  player_technique_damage(&attacker, &victim, 1, SKILL_KNEE);
  assert(AFF_FLAGGED(&attacker, AFF_CHARGEL));
  REMOVE_BIT(AFF_FLAGS(&attacker), AFF_CHARGEL);

  GET_MOVE(&attacker) /= 2;
  tired = player_combat_damage(&attacker, &victim, 100);
  assert(tired < equal && tired > 0);
  GET_MOVE(&attacker) = GET_MAX_MOVE(&attacker);
  GET_MANA(&attacker) /= 2;
  weaker = player_combat_damage(&attacker, &victim, 100);
  assert(weaker < equal && weaker > 0);

  GET_LEVEL(&mob) = GET_LEVEL(&attacker);
  SET_BIT(MOB_FLAGS(&mob), MOB_ISNPC);
  GET_MANA(&attacker) = GET_MAX_MANA(&attacker);
  assert(player_combat_damage(&attacker, &mob, 100) == equal);
  assert(player_technique_damage(&attacker, &mob, 1, SKILL_KNEE) == 1250000);
  assert(player_technique_damage(&attacker, &mob, 1, SKILL_ELBOW) == 1250000);
  GET_MAX_HIT(&attacker) = INT_MAX;
  assert(player_combat_damage(&attacker, &mob, 10000) == INT_MAX);
  test_melee_attack_bonuses();
  test_attack_messages();
  return 0;
}

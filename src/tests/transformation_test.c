/* macOS, from src/: clang -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. tests/transformation_test.c transformation.c act.informative.c act.other.c utils.c -Wl,-dead_strip -o /tmp/transformation_test && /tmp/transformation_test */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include "comm.h"
#include "interpreter.h"
#include "transformation.h"
#include <assert.h>
#include <limits.h>
#ifdef CIRCLE_UNIX
#include <sys/stat.h>
#endif

char buf[MAX_STRING_LENGTH];
char arg[MAX_STRING_LENGTH];
struct char_data *character_list;
struct descriptor_data *descriptor_list;
static struct room_data test_rooms[3];
struct room_data *world = test_rooms;
FILE *logfile;
const char *class_abbrevs[] = {[CLASS_Human] = "Human", [CLASS_saiyan] = "Saiyan", [CLASS_HALF_BREED] = "&14Half&09-&14Breed&00"};
const char *god[] = {"None"};
static char last_message[MAX_STRING_LENGTH];
static char last_observer_message[MAX_STRING_LENGTH];
static struct char_data *message_viewers[5];
static int viewer_messages[5], global_messages;
static char viewer_message_text[5][MAX_STRING_LENGTH];
static int capture_form_act, form_char_acts, form_room_acts;

void send_to_char(const char *msg, struct char_data *ch)
{ (void)ch; snprintf(last_message, sizeof(last_message), "%s", msg); }
void send_to_room(const char *msg, int room)
{ (void)msg; (void)room; }
void send_to_all(const char *msg)
{ (void)msg; global_messages++; }
void perform_act(const char *str, struct char_data *ch, struct obj_data *obj,
                 const void *vict, struct char_data *to)
{
  int i;

  (void)ch; (void)obj; (void)vict;
  for (i = 0; i < 5; i++)
    if (to == message_viewers[i]) {
      viewer_messages[i]++;
      snprintf(last_observer_message, sizeof(last_observer_message), "%s", str);
      snprintf(viewer_message_text[i], sizeof(viewer_message_text[i]), "%s", str);
      return;
    }
  assert(0 && "unexpected transformation message recipient");
}
void act(const char *str, int hide, struct char_data *ch,
         struct obj_data *obj, const void *vict, int type)
{
  (void)str; (void)hide; (void)ch; (void)obj; (void)vict;
  if (capture_form_act && type == TO_CHAR)
    form_char_acts++;
  if (capture_form_act && type == TO_ROOM)
    form_room_acts++;
}
unsigned long circle_random(void) { return 0; }
char *one_argument(char *argument, char *first_arg)
{
  strcpy(first_arg, argument);
  return argument + strlen(argument);
}

ACMD(do_boost);
ACMD(do_snamek);
ACMD(do_janemba);
ACMD(do_transform);
ACMD(do_ssj);
ACMD(do_mystic);
ACMD(do_upgrade);
ACMD(do_perfection);
ACMD(do_majinmorph);
ACMD(do_score);
ACMD(do_status);

static void check_box_width(char *output, size_t width)
{
  const char *src = last_message;
  char *dst = output, *line, *end;

  assert(strstr(src, "&15o&12------------------------------------------------------------&15o&00\r\n"));
  while (*src) {
    if (src[0] == '&' && isdigit((unsigned char)src[1]) &&
        isdigit((unsigned char)src[2]))
      src += 3;
    else
      *dst++ = *src++;
  }
  *dst = '\0';
  for (line = output; *line; line = end + 2) {
    end = strstr(line, "\r\n");
    assert(end && (size_t)(end - line) == width);
    assert((line[0] == '|' && end[-1] == '|') ||
           (line[0] == 'o' && end[-1] == 'o'));
  }
  assert(output[0] == 'o');
}

static void check_box(char *output)
{
  check_box_width(output, 62);
}

static void compact_spaces(char *text)
{
  char *read = text, *write = text;
  while (*read) {
    if (*read != ' ' || write == text || write[-1] != ' ')
      *write++ = *read;
    read++;
  }
  *write = '\0';
}

static void init_char(struct char_data *ch, struct player_special_data *specials, int class)
{
  memset(ch, 0, sizeof(*ch));
  memset(specials, 0, sizeof(*specials));
  ch->player.name = "Tester";
  ch->player.chclass = class;
  ch->player_specials = specials;
  GET_POS(ch) = POS_STANDING;
  GET_MAX_HIT(ch) = 100;
  GET_MAX_MANA(ch) = 100;
  GET_HITROLL(ch) = 3;
  GET_DAMROLL(ch) = 4;
  GET_DEX(ch) = 10;
}

static void check_base(struct char_data *ch)
{
  assert(GET_MAX_HIT(ch) == 100);
  assert(GET_MAX_MANA(ch) == 100);
  assert(GET_HITROLL(ch) == 3);
  assert(GET_DAMROLL(ch) == 4);
  assert(GET_DEX(ch) == 10);
  assert(!has_any_transformation_flag(ch));
}

static void finish_ssj_buildup(struct char_data *ch)
{
  struct char_data *previous = character_list;
  int i;

  character_list = ch;
  for (i = 0; i < 3 && ch->char_specials.pending_ssj_transform; i++)
    perform_ssj_transform_tick();
  character_list = previous;
}

static void init_ssj3(struct char_data *ch, struct player_special_data *specials,
                      int class, long long level)
{
  init_char(ch, specials, class);
  GET_LEVEL(ch) = level;
  GET_MAX_HIT(ch) = GET_HIT(ch) = 1000;
  GET_MAX_MANA(ch) = GET_MANA(ch) = 1000;
  GET_MAX_MOVE(ch) = GET_MOVE(ch) = 1000;
  GET_RAGE(ch) = 100;
  transform(ch, 1, 2, 2, 5, 5, 0, 0, 40, 100000);
  transform(ch, 2, 3, 3, 10, 10, 0, 0, 50, 450000);
  transform(ch, 3, 2, 2, 15, 15, 0, 0, 60, 2200000);
  assert(get_transformed(ch) == PLR_trans3);
  GET_HIT(ch) = GET_MAX_HIT(ch);
  GET_MANA(ch) = GET_MAX_MANA(ch);
}

static void test_ssj3_drain(void)
{
  struct char_data ch, other;
  struct player_special_data specials, other_specials;
  const struct { long long level; int percent; } tiers[] = {
    {999, 5}, {1000, 3}, {9999, 3}, {10000, 1}
  };
  char revert[] = "revert";
  char third[] = "third";
  size_t i;

  for (i = 0; i < sizeof(tiers) / sizeof(tiers[0]); i++) {
    long long power;
    init_ssj3(&ch, &specials, i == 1 ? CLASS_HALF_BREED : CLASS_saiyan,
              tiers[i].level);
    power = calculate_power_level(&ch, FALSE);
    character_list = &ch;
    perform_ssj3_tick();
    assert(GET_MANA(&ch) == 2000 && calculate_power_level(&ch, FALSE) == power);
    assert(GET_MOVE(&ch) == 1000 - 10 * tiers[i].percent);
    assert(get_transformed(&ch) == PLR_trans3);
  }

  init_ssj3(&ch, &specials, CLASS_saiyan, 999);
  character_list = &ch;
  GET_MOVE(&ch) = 50;
  perform_ssj3_tick();
  assert(GET_MOVE(&ch) == 0 && GET_MANA(&ch) == 3000);
  assert(get_transformed(&ch) == PLR_trans2 && !PLR_FLAGGED(&ch, PLR_trans3));
  assert(GET_MAX_HIT(&ch) == 3000 && GET_MAX_MANA(&ch) == 3000);
  assert(GET_HIT(&ch) == 2000);
  assert(GET_HITROLL(&ch) == 13 && GET_DAMROLL(&ch) == 14);
  perform_ssj3_tick();
  assert(GET_MOVE(&ch) == 0 && GET_MANA(&ch) == 3000);

  transform(&ch, 3, 2, 2, 15, 15, 0, 0, 60, 2200000);
  GET_HIT(&ch) = 4000;
  GET_MANA(&ch) = 100;
  GET_MOVE(&ch) = 1000;
  perform_ssj3_tick();
  assert(GET_MANA(&ch) == 100 && GET_MOVE(&ch) == 950);
  assert(get_transformed(&ch) == PLR_trans3);
  GET_MANA(&ch) = 0;
  perform_ssj3_tick();
  assert(GET_MANA(&ch) == 0 && GET_MOVE(&ch) == 900);
  assert(get_transformed(&ch) == PLR_trans3);
  GET_MOVE(&ch) = 0;
  perform_ssj3_tick();
  assert(get_transformed(&ch) == PLR_trans2);
  assert(GET_HIT(&ch) == 4000 && GET_MAX_HIT(&ch) == 3000);
  do_ssj(&ch, revert, 0, 0);
  assert(get_transformed(&ch) == PLR_trans1);
  assert(GET_MAX_HIT(&ch) == 2000 && GET_MAX_MANA(&ch) == 2000);
  assert(GET_HITROLL(&ch) == 8 && GET_DAMROLL(&ch) == 9);
  do_ssj(&ch, revert, 0, 0);
  assert(!has_any_transformation_flag(&ch));
  assert(GET_MAX_HIT(&ch) == 1000 && GET_MAX_MANA(&ch) == 1000);
  assert(GET_HITROLL(&ch) == 3 && GET_DAMROLL(&ch) == 4);

  init_ssj3(&ch, &specials, CLASS_saiyan, 10000);
  GET_MANA(&ch) = 1;
  GET_MAX_MOVE(&ch) = GET_MOVE(&ch) = 1;
  character_list = &ch;
  perform_ssj3_tick();
  assert(GET_MANA(&ch) == 1 && GET_MOVE(&ch) == 0);
  assert(get_transformed(&ch) == PLR_trans2);

  init_ssj3(&ch, &specials, CLASS_saiyan, 999);
  GET_MAX_MANA(&ch) = GET_MANA(&ch) = INT_MAX;
  GET_MAX_MOVE(&ch) = GET_MOVE(&ch) = 101;
  character_list = &ch;
  perform_ssj3_tick();
  assert(GET_MANA(&ch) == INT_MAX && GET_MOVE(&ch) == 96);

  GET_MAX_MOVE(&ch) = GET_MOVE(&ch) = INT_MAX;
  perform_ssj3_tick();
  assert(GET_MANA(&ch) == INT_MAX && GET_MOVE(&ch) == INT_MAX - 107374182);

  init_ssj3(&ch, &specials, CLASS_saiyan, 999);
  GET_MAX_HIT(&ch) = INT_MAX;
  GET_MOVE(&ch) = 0;
  character_list = &ch;
  perform_ssj3_tick();
  assert(GET_MAX_HIT(&ch) == INT_MAX && get_transformed(&ch) == PLR_trans2);

  init_ssj3(&ch, &specials, CLASS_saiyan, 999);
  transform(&ch, 5, 2, 2, 20, 20, 0, 0, 70, 14150000);
  init_char(&other, &other_specials, CLASS_Human);
  SET_BIT(PLR_FLAGS(&other), PLR_trans3);
  GET_MANA(&other) = GET_MOVE(&other) = 100;
  ch.next = &other;
  character_list = &ch;
  perform_ssj3_tick();
  assert(get_transformed(&ch) == PLR_ssjg && GET_MANA(&ch) == 2000);
  assert(GET_MANA(&other) == 100 && GET_MOVE(&other) == 100);

  init_char(&ch, &specials, CLASS_saiyan);
  GET_LEVEL(&ch) = 10000;
  GET_MAX_HIT(&ch) = 1000;
  GET_MAX_MANA(&ch) = 100000;
  GET_MAX_MOVE(&ch) = GET_MOVE(&ch) = 1000;
  GET_RAGE(&ch) = 100;
  transform(&ch, 1, 2, 2, 5, 5, 0, 0, 40, 100000);
  transform(&ch, 2, 3, 3, 10, 10, 0, 0, 50, 450000);
  GET_MANA(&ch) = GET_MAX_MANA(&ch);
  GET_RAGE(&ch) = 0;
  do_ssj(&ch, third, 0, 0);
  assert(get_transformed(&ch) == PLR_trans2);
  GET_RAGE(&ch) = 100;
  do_ssj(&ch, third, 0, 0);
  finish_ssj_buildup(&ch);
  assert(get_transformed(&ch) == PLR_trans3);
  character_list = &ch;
  perform_ssj3_tick();
  assert(GET_MANA(&ch) == 300000 && GET_MOVE(&ch) == 990);
  character_list = NULL;
}

static void test_power_and_revert(void)
{
  struct char_data ch;
  struct player_special_data specials;
  char revert[] = "revert", second[] = "second";
  char score[MAX_STRING_LENGTH];
  const char *fields[] = {
    "Name:", "Level:", "Race:", "Sex:", "Strength:", "Dexterity:",
    "Upper Body Strength:", "Constitution:", "Lower Body Strength:", "Hitroll:",
    "Wisdom:", "Damroll:", "Intelligence:", "Rage:", "Age:", "Height:",
    "Charisma:", "Armor Class:", "Str+:", "Zenni Carried:", "Zenni In Bank:",
    "Experience:", "Experience TNL:", "God:", "See 'Status'"
  };
  size_t i;
  long log_size;

  init_char(&ch, &specials, CLASS_HALF_BREED);
  GET_LEVEL(&ch) = 10011;
  GET_STR(&ch) = 15;
  GET_DAMROLL(&ch) = 65;
  GET_HITROLL(&ch) = 55;
  GET_MAX_HIT(&ch) = 1000182;
  GET_HIT(&ch) = 500091;
  GET_MAX_MANA(&ch) = GET_MANA(&ch) = 1200606;
  GET_MOVE(&ch) = 25000000;
  GET_MAX_MOVE(&ch) = 50000000;
  GET_GOLD(&ch) = 1234567;
  GET_BANK_GOLD(&ch) = 7654321;
  GET_EXP(&ch) = 3000000001LL;
  GET_RAGE(&ch) = 100;
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);

  do_score(&ch, "", 0, 0);
  check_box(score);
  compact_spaces(score);
  assert(strstr(score, "Maximum Power Level: 3,004,811,756") != NULL);
  assert(strstr(score, "Current Power Level: 3,004,811,756") != NULL);
  assert(strstr(score, "KI: 1,200,606 / 1,200,606") != NULL);
  assert(strstr(score, "Health: 500,091 / 1,000,182") != NULL);
  assert(strstr(score, "Stamina: 25,000,000 / 50,000,000") != NULL);
  assert(strstr(score, "Level: 10,011") != NULL);
  assert(strstr(score, "Zenni Carried: 1,234,567") != NULL);
  assert(strstr(score, "Zenni In Bank: 7,654,321") != NULL);
  assert(strstr(score, "Experience: 3,000,000,001") != NULL);
  assert(strstr(score, "Experience TNL: -2,979,978,001") != NULL);
  assert(strstr(score, "Transformation: Super Saiya-jin") != NULL);
  assert(strstr(score, "Race: Half-Breed") != NULL);
  assert(strstr(score, "-1290155540") == NULL);
  for (i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
    assert(strstr(score, fields[i]) != NULL);
  do_ssj(&ch, revert, 0, 0);
  assert(GET_MAX_HIT(&ch) == 500091 && GET_HIT(&ch) == 500091);
  assert(GET_MAX_MANA(&ch) == 600303 && GET_MANA(&ch) == 600303);
  do_score(&ch, "", 0, 0);
  check_box(score);
  compact_spaces(score);
  assert(strstr(score, "Transformation: None") != NULL);

  GET_MAX_HIT(&ch) = 1000182;
  GET_MAX_MANA(&ch) = GET_MANA(&ch) = 1200606;
  GET_DAMROLL(&ch) = 65;
  GET_RAGE(&ch) = 0;
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);
  do_ssj(&ch, second, 0, 0);
  assert(get_transformed(&ch) == PLR_trans1);
  GET_RAGE(&ch) = 100;
  do_ssj(&ch, second, 0, 0);
  finish_ssj_buildup(&ch);
  assert(get_transformed(&ch) == PLR_trans2);
  assert(GET_MAX_HIT(&ch) == 1500273 && GET_MAX_MANA(&ch) == 1800909);

  init_char(&ch, &specials, CLASS_saiyan);
  GET_RAGE(&ch) = 100;
  GET_LEVEL(&ch) = 1;
  GET_MANA(&ch) = 10;
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);
  do_ssj(&ch, second, 0, 0);
  assert(get_transformed(&ch) == PLR_trans1);
  assert(strstr(last_message, "%s") == NULL);
  assert(strstr(last_message, "do not have the power") != NULL);

  GET_MAX_HIT(&ch) = 201;
  GET_HIT(&ch) = 101;
  GET_MAX_MANA(&ch) = 201;
  GET_MANA(&ch) = 402;
  do_ssj(&ch, revert, 0, 0);
  assert(GET_MAX_HIT(&ch) == 100 && GET_HIT(&ch) == 101);
  assert(GET_MAX_MANA(&ch) == 100 && GET_MANA(&ch) == 200);

  init_char(&ch, &specials, CLASS_HALF_BREED);
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);
  GET_MAX_HIT(&ch) = 200;
  GET_HIT(&ch) = 80;
  do_ssj(&ch, revert, 0, 0);
  assert(GET_MAX_HIT(&ch) == 100 && GET_HIT(&ch) == 80);

  init_char(&ch, &specials, CLASS_saiyan);
  GET_RAGE(&ch) = 100;
  GET_MAX_HIT(&ch) = INT_MAX / 2 + 1;
  transform(&ch, 1, 2, 2, 5, 5, 0, 0, 40, 100000);
  assert(!has_any_transformation_flag(&ch));
  assert(GET_MAX_HIT(&ch) == INT_MAX / 2 + 1 && GET_MAX_MANA(&ch) == 100);

  init_char(&ch, &specials, CLASS_saiyan);
  GET_RAGE(&ch) = 100;
  transform(&ch, 1, 2, 2, 5, 5, 0, 0, 40, 100000);
  GET_MAX_MANA(&ch) = INT_MAX;
  transform(&ch, 2, 3, 3, 10, 10, 0, 0, 50, 450000);
  assert(get_transformed(&ch) == PLR_trans1);
  assert(GET_MAX_HIT(&ch) == 200 && GET_MAX_MANA(&ch) == INT_MAX);

  init_char(&ch, &specials, CLASS_saiyan);
  GET_RAGE(&ch) = 100;
  transform(&ch, 1, 2, 2, 5, 5, 0, 0, 40, 100000);
  GET_MAX_MANA(&ch) = 0;
  GET_HIT(&ch) = 17;
  GET_MANA(&ch) = 17;
  log_size = ftell(logfile);
  do_ssj(&ch, revert, 0, 0);
  assert(GET_HIT(&ch) == 17 && GET_MANA(&ch) == 17 && ftell(logfile) > log_size);
}

static void test_status_and_ssj_views(void)
{
  struct char_data ch;
  struct player_special_data specials;
  char output[MAX_STRING_LENGTH];
  char *aura;

  init_char(&ch, &specials, CLASS_saiyan);
  GET_EYE(&ch) = EYE_ICYBLUE;
  GET_AURA(&ch) = AURA_PURPLE;
  GET_HAIRL(&ch) = HAIRL_LONG;
  GET_HAIRC(&ch) = HAIRC_BLUE;
  SET_BIT(PLR_FLAGS(&ch), PLR_RARM | PLR_LLEG);
  do_status(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "Eye Color: Icy Blue"));
  assert(strstr(output, "Aura Color: Purple"));
  assert(strstr(output, "Hair Length: Long"));
  assert(strstr(output, "Hair Color: Blue"));
  assert(strstr(output, "Right Arm: Perfect"));
  assert(strstr(output, "Left Arm: Severed"));
  assert(strstr(output, "Right Leg: Severed"));
  assert(strstr(output, "Left Leg: Perfect"));
  assert(strstr(output, "AFFECTIONS"));
  assert(strstr(output, "None"));

  do_ssj(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "Current Form: None"));
  assert(strstr(output, "First 100,000"));
  assert(strstr(output, "Second 450,000"));
  assert(strstr(output, "Third 2,200,000"));
  assert(strstr(output, "Fourth 50,000,000"));
  assert(strstr(output, "God 14,150,000"));
  assert(strstr(output, "Blue 46,500,000"));
  assert(!strstr(output, "SSJ3 UPKEEP"));
  assert(!strstr(output, "SSJ1-4 time accumulates"));
  assert(strstr(output, "HELP SSJ"));
  assert(strstr(output, "Rage is required"));

  SET_BIT(PLR_FLAGS(&ch), PLR_trans1 | PLR_trans2 | PLR_trans3 |
                          PLR_ssjg | PLR_ssjBlue);
  SET_BIT(AFF_FLAGS(&ch), AFF_INVISIBLE | AFF_CHARGEM);
  do_status(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  aura = strstr(output, "Aura Color: Blue");
  assert(aura && !strstr(aura + 1, "Aura Color:"));
  assert(strstr(output, "Hair Color: Blue"));
  assert(strstr(output, "Super Saiya-Jin Blue Form"));
  assert(strstr(output, "You are invisible"));
  assert(strstr(output, "energy charged"));
  do_ssj(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "Current Form: Super Saiya-jin BLUE"));

  init_char(&ch, &specials, CLASS_saiyan);
  SET_BIT(PLR_FLAGS(&ch), PLR_trans4);
  do_status(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "Super Saiya-Jin Form 4"));
  assert(strstr(output, "Hair Color: Black"));
  do_ssj(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "Current Form: Super Saiya-jin 4"));

  init_char(&ch, &specials, CLASS_HALF_BREED);
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1 | PLR_trans2);
  do_ssj(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "Current Form: Super Saiya-jin 2"));
}

static void test_compact_score_extremes(void)
{
  struct char_data ch;
  struct player_special_data specials;
  char output[MAX_STRING_LENGTH];

  init_char(&ch, &specials, CLASS_HALF_BREED);
  GET_LEVEL(&ch) = 4;
  GET_HIT(&ch) = INT_MIN;
  GET_MAX_HIT(&ch) = INT_MAX;
  GET_HITROLL(&ch) = INT_MIN;
  GET_DAMROLL(&ch) = INT_MIN;
  GET_AC(&ch) = INT_MIN;
  GET_EXP(&ch) = LLONG_MAX;
  do_score(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "Health: -2,147,483,648 / 2,147,483,647"));
  assert(strstr(output, "Hitroll: -2,147,483,648"));
  assert(strstr(output, "Damroll: -2,147,483,648"));
  assert(strstr(output, "Armor Class: -2,147,483,648"));
  assert(strstr(output, "Experience: 9,223,372,036,854,775,807"));

  init_char(&ch, &specials, CLASS_Human);
  SET_BIT(PLR_FLAGS(&ch), PLR_trans3);
  do_score(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "Transformation: Unlocked Power Boost Ultimate level"));
}

static void test_other_form_views(void)
{
  struct char_data ch;
  struct player_special_data specials;
  char output[MAX_STRING_LENGTH];
  const struct {
    void (*command)(struct char_data *, char *, int, int);
    int class;
    const char *title, *second_form;
    const char *stages[7];
  } cases[] = {
    {do_mystic, CLASS_Human, "MYSTIC FORM", NULL,
      {"Powerup 100,000,001", NULL}},
    {do_boost, CLASS_Human, "BOOST FORMS", "Super",
      {"Powerup 800,000", "Super 4,000,000", "Ultimate 12,000,000", "Final 50,000,000", NULL}},
    {do_snamek, CLASS_Namek, "NAMEK FORMS", "Second",
      {"First 1,000,000", "Second 2,000,000", "Third 30,000,000", "Ultimate 200,000,000", NULL}},
    {do_janemba, CLASS_demon, "JANEMBA FORMS", "Second",
      {"First 800,000", "Second 5,000,000", "Third 10,000,000", "Fourth 25,000,000", NULL}},
    {do_transform, CLASS_icer, "ICER FORMS", "Second",
      {"First 800,000", "Second 1,600,000", "Third 3,500,000",
       "Fourth 50,000,000", "Gold 1,000,000,000", NULL}},
    {do_upgrade, CLASS_ANDROID, "ANDROID UPGRADES", "2.0",
      {"1.0 800,001", "2.0 16,000,001", "3.0 32,000,001",
       "4.0 64,000,001", "5.0 128,000,001", "6.0 128,050,001", NULL}},
    {do_perfection, CLASS_BIODROID, "PERFECTION FORMS", "Imperfect",
      {"Hatch 800,001", "Imperfect 10,000,002",
       "Perfect 40,000,004", "Super 200,000,008", NULL}},
    {do_majinmorph, CLASS_MAJIN, "MAJIN FORMS", "Evil",
      {"Good 800,001", "Evil 5,000,001", "Super 10,000,001", "Panks 25,000,001", NULL}}
  };
  size_t i, j;

  for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    init_char(&ch, &specials, cases[i].class);
    cases[i].command(&ch, "", 0, 0);
    check_box(output);
    compact_spaces(output);
    assert(strstr(output, cases[i].title));
    assert(strstr(output, "Power Level Required:"));
    assert(strstr(output, "None"));
    if (cases[i].class == CLASS_ANDROID)
      assert(!strstr(output, "FORMMASTERY"));
    else
      assert(strstr(output, "HELP FORMMASTERY"));
    for (j = 0; cases[i].stages[j]; ++j)
      assert(strstr(output, cases[i].stages[j]));
    if (cases[i].second_form) {
      char current[80];
      SET_BIT(PLR_FLAGS(&ch), PLR_trans1 | PLR_trans2);
      cases[i].command(&ch, "", 0, 0);
      check_box(output);
      compact_spaces(output);
      snprintf(current, sizeof(current), "%s: %s",
               cases[i].class == CLASS_ANDROID ? "Highest Upgrade" : "Current Form",
               cases[i].second_form);
      assert(strstr(output, current));
    } else {
      SET_BIT(PRF_FLAGS(&ch), PRF_MYSTIC);
      do_mystic(&ch, "", 0, 0);
      check_box(output);
      compact_spaces(output);
      assert(strstr(output, "Current Form: Mystic"));
      assert(strstr(output, "mystic revert"));
    }
  }

  init_char(&ch, &specials, CLASS_ANDROID);
  do_upgrade(&ch, "latest", 0, 0);
  check_box(output);
  assert(strstr(output, "6.0"));
  do_upgrade(&ch, "info", 0, 0);
  check_box(output);
  assert(strstr(output, "Internal Sensors: Basic"));
  do_upgrade(&ch, "minor", 0, 0);
  check_box(output);
  assert(strstr(output, "1.0, 2.0, 3.0"));
}

static void test_status_mastery(void)
{
  static const struct {
    int class_id, index;
    const char *label;
  } forms[] = {
    {CLASS_Namek, 8, "Namek Ultimate"},
    {CLASS_icer, 19, "Icer Gold"},
    {CLASS_BIODROID, 23, "Bio Super"},
    {CLASS_MAJIN, 28, "Majin Panks"}
  };
  struct char_data ch;
  struct player_special_data specials;
  struct descriptor_data desc = {0};
  char output[MAX_STRING_LENGTH];
  size_t i;

  init_char(&ch, &specials, CLASS_saiyan);
  specials.saved.ssj1_seconds = 599;
  specials.saved.ssj1_milliseconds = 999;
  specials.saved.ssj2_seconds = 2400;
  specials.saved.ssj3_seconds = 3600;
  specials.saved.ssj3_milliseconds = 1;
  specials.saved.ssj4_time_ms = 3600001;
  specials.saved.ssj_blue_time_ms = 86399000;
  specials.form_mastery_state = 1;
  specials.form_mastery_ms[31] = 4800000;
  do_status(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "TRANSFORMATION MASTERY"));
  assert(strstr(output, "SSJ 1 09:59 / >20:00"));
  assert(strstr(output, "SSJ 2 40:00 / >40:00"));
  assert(strstr(output, "SSJ 3 Mastered"));
  assert(strstr(output, "SSJ 4 Mastered"));
  assert(strstr(output, "SSJ God 80:00 / >80:00"));
  assert(strstr(output, "Blue shortcut time 23:59:59 / 24:00:00"));
  assert(strstr(output, "46,500,000 base power"));
  assert(!strstr(output, "Mystic"));
  specials.saved.ssj_blue_time_ms = 86400000;
  do_status(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "Blue shortcut time 24 hours reached"));
  specials.form_mastery_ms[31]++;
  do_status(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "SSJ God Mastered"));
  specials.form_mastery_state = -1;
  do_status(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "SSJ God Unavailable"));
  assert(strstr(output, "SSJ 3 Mastered"));

  init_char(&ch, &specials, CLASS_HALF_BREED);
  specials.form_mastery_state = 1;
  specials.form_mastery_ms[30] = 1200001;
  do_status(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "SSJ 3 00:00 / >60:00"));
  assert(strstr(output, "Mystic Mastered"));
  assert(!strstr(output, "SSJ 4"));
  assert(!strstr(output, "Blue shortcut"));

  init_char(&ch, &specials, CLASS_demon);
  specials.form_mastery_state = 1;
  specials.form_mastery_ms[0] = 60000;
  specials.form_mastery_ms[10] = 1200001;
  do_status(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(!strstr(output, "Boost"));
  assert(strstr(output, "Janemba First Mastered"));
  assert(strstr(output, "Janemba Fourth 00:00 / >80:00"));
  assert(!strstr(output, "Mystic"));
  assert(!strstr(output, "Namek First"));

  init_char(&ch, &specials, CLASS_icer);
  specials.form_mastery_state = 1;
  do_status(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "Icer Gold 00:00 / >100:00"));

  for (i = 0; i < sizeof(forms) / sizeof(forms[0]); i++) {
    char expected[80];
    init_char(&ch, &specials, forms[i].class_id);
    specials.form_mastery_state = 1;
    specials.form_mastery_ms[forms[i].index] =
        (forms[i].index % 5 + 1) * 1200000LL + 1;
    do_status(&ch, "", 0, 0);
    check_box(output);
    compact_spaces(output);
    snprintf(expected, sizeof(expected), "%s Mastered", forms[i].label);
    assert(strstr(output, expected));
    assert(!strstr(output, "Boost"));
    if (forms[i].class_id == CLASS_Namek)
      assert(strstr(output, "Mystic 00:00 / >20:00"));
    else
      assert(!strstr(output, "Mystic"));
  }

  init_char(&ch, &specials, CLASS_ANDROID);
  specials.form_mastery_state = 1;
  do_status(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(!strstr(output, "Mystic"));
  assert(!strstr(output, "Boost Powerup"));
  assert(strstr(output, "No transformation mastery available"));
  init_char(&ch, &specials, CLASS_demon);
  specials.form_mastery_state = -1;
  do_status(&ch, "", 0, 0);
  check_box(output);
  assert(strstr(output, "mastery unavailable"));

  init_char(&ch, &specials, CLASS_Human);
  ch.desc = &desc;
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);
  specials.form_mastery_state = 1;
  specials.form_last_update_ms = 1;
  specials.form_tracked_index = 1;
  do_status(&ch, "", 0, 0);
  check_box(output);
  compact_spaces(output);
  assert(strstr(output, "Boost Powerup Mastered"));
  assert(strstr(output, "Mystic 00:00 / >20:00"));

  init_char(&ch, &specials, CLASS_TRUFFLE);
  specials.form_mastery_state = 1;
  do_status(&ch, "", 0, 0);
  check_box(output);
  assert(!strstr(output, "Boost"));
  assert(!strstr(output, "Mystic"));
  assert(strstr(output, "No transformation mastery available"));
}

static void test_form_thresholds(void)
{
  struct char_data ch;
  struct player_special_data specials;
  struct descriptor_data desc = {0};
  const struct {
    void (*command)(struct char_data *, char *, int, int);
    int class, previous, flag;
    char *argument;
    int minimum;
  } cases[] = {
    {do_ssj, CLASS_saiyan, 0, PLR_trans1, "first", 100000},
    {do_ssj, CLASS_saiyan, PLR_trans1, PLR_trans2, "second", 450000},
    {do_ssj, CLASS_saiyan, PLR_trans2, PLR_trans3, "third", 2200000},
    {do_ssj, CLASS_saiyan, PLR_trans3, PLR_trans4, "fourth", 50000000},
    {do_ssj, CLASS_saiyan, PLR_trans3, PLR_ssjg, "god", 14150000},
    {do_ssj, CLASS_saiyan, PLR_ssjg, PLR_ssjBlue, "blue", 46500000},
    {do_mystic, CLASS_Human, 0, PRF_MYSTIC, "powerup", 100000001},
    {do_boost, CLASS_Human, 0, PLR_trans1, "powerup", 800000},
    {do_boost, CLASS_Human, PLR_trans1, PLR_trans2, "super", 4000000},
    {do_boost, CLASS_Human, PLR_trans2, PLR_trans3, "ultimate", 12000000},
    {do_boost, CLASS_Human, PLR_trans3, PLR_trans4, "final", 50000000},
    {do_snamek, CLASS_Namek, 0, PLR_trans1, "first", 1000000},
    {do_snamek, CLASS_Namek, PLR_trans1, PLR_trans2, "second", 2000000},
    {do_snamek, CLASS_Namek, PLR_trans2, PLR_trans3, "third", 30000000},
    {do_snamek, CLASS_Namek, PLR_trans3, PLR_trans4, "ultimate", 200000000},
    {do_janemba, CLASS_demon, 0, PLR_trans1, "first", 800000},
    {do_janemba, CLASS_demon, PLR_trans1, PLR_trans2, "second", 5000000},
    {do_janemba, CLASS_demon, PLR_trans2, PLR_trans3, "third", 10000000},
    {do_janemba, CLASS_demon, PLR_trans3, PLR_trans4, "fourth", 25000000},
    {do_upgrade, CLASS_ANDROID, 0, PLR_trans1, "1.0", 800001},
    {do_upgrade, CLASS_ANDROID, 0, PLR_trans2, "2.0", 16000001},
    {do_upgrade, CLASS_ANDROID, 0, PLR_trans3, "3.0", 32000001},
    {do_upgrade, CLASS_ANDROID, 0, PLR_trans4, "4.0", 64000001},
    {do_upgrade, CLASS_ANDROID, 0, PLR_trans5, "5.0", 128000001},
    {do_upgrade, CLASS_ANDROID, 0, PLR_trans6, "6.0", 128050001},
    {do_perfection, CLASS_BIODROID, 0, PLR_trans1, "hatch", 800001},
    {do_perfection, CLASS_BIODROID, PLR_trans1, PLR_trans2, "imperfect", 10000002},
    {do_perfection, CLASS_BIODROID, PLR_trans2, PLR_trans3, "perfect", 40000004},
    {do_perfection, CLASS_BIODROID, PLR_trans3, PLR_trans4, "super", 200000008},
    {do_majinmorph, CLASS_MAJIN, 0, PLR_trans1, "good", 800001},
    {do_majinmorph, CLASS_MAJIN, PLR_trans1, PLR_trans2, "evil", 5000001},
    {do_majinmorph, CLASS_MAJIN, PLR_trans2, PLR_trans3, "super", 10000001},
    {do_majinmorph, CLASS_MAJIN, PLR_trans3, PLR_trans4, "panks", 25000001},
    {do_transform, CLASS_icer, 0, PLR_trans1, "first", 800000},
    {do_transform, CLASS_icer, PLR_trans1, PLR_trans2, "second", 1600000},
    {do_transform, CLASS_icer, PLR_trans2, PLR_trans3, "third", 3500000},
    {do_transform, CLASS_icer, PLR_trans3, PLR_trans4, "fourth", 50000000},
    {do_transform, CLASS_icer, PLR_trans4, PLR_trans5, "gold", 1000000000}
  };
  size_t i;
  int above;

  for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    for (above = 0; above <= 1; ++above) {
      int power = cases[i].minimum - 1 + above;
      init_char(&ch, &specials, cases[i].class);
      ch.desc = &desc;
      desc.wait = 0;
      GET_LEVEL(&ch) = 4;
      GET_RAGE(&ch) = 100;
      GET_MANA(&ch) = power - power % 4;
      GET_DAMROLL(&ch) = power % 4;
      SET_BIT(PLR_FLAGS(&ch), cases[i].previous);
      cases[i].command(&ch, cases[i].argument, 0, 0);
      if (above && ((cases[i].command == do_ssj &&
          (cases[i].flag == PLR_trans1 || cases[i].flag == PLR_trans2 ||
           cases[i].flag == PLR_trans3 || cases[i].flag == PLR_trans4 ||
           cases[i].flag == PLR_ssjg)) ||
          (cases[i].command != do_ssj && cases[i].command != do_upgrade))) {
        int pulse;
        assert(ch.char_specials.pending_ssj_transform);
        if (cases[i].command == do_mystic)
          assert(!PRF_FLAGGED(&ch, cases[i].flag));
        else
          assert(!PLR_FLAGGED(&ch, cases[i].flag));
        if (cases[i].previous)
          assert(PLR_FLAGGED(&ch, cases[i].previous));
        assert(desc.wait == PULSE_VIOLENCE * 3);
        GET_POS(&ch) = POS_STUNNED;
        character_list = &ch;
        for (pulse = 0; pulse < 2; ++pulse) {
          perform_ssj_transform_tick();
          if (cases[i].command == do_mystic)
            assert(!PRF_FLAGGED(&ch, cases[i].flag));
          else
            assert(!PLR_FLAGGED(&ch, cases[i].flag));
        }
        perform_ssj_transform_tick();
        if (cases[i].command == do_mystic)
          assert(PRF_FLAGGED(&ch, cases[i].flag));
        else
          assert(PLR_FLAGGED(&ch, cases[i].flag));
        assert(!ch.char_specials.pending_ssj_transform);
        character_list = NULL;
      }
      if (cases[i].command == do_mystic)
        assert(!!PRF_FLAGGED(&ch, cases[i].flag) == above);
      else
        assert(!!PLR_FLAGGED(&ch, cases[i].flag) == above);
    }
  }
}

static void test_ssj1_death_cancels_buildup(void)
{
  struct char_data ch;
  struct player_special_data specials;
  char first[] = "first";

  init_char(&ch, &specials, CLASS_saiyan);
  GET_LEVEL(&ch) = 4;
  GET_MANA(&ch) = 100000;
  GET_RAGE(&ch) = 100;
  do_ssj(&ch, first, 0, 0);
  assert(ch.char_specials.pending_ssj_transform);

  character_list = &ch;
  GET_POS(&ch) = POS_DEAD;
  perform_ssj_transform_tick();
  assert(!ch.char_specials.pending_ssj_transform);
  assert(!PLR_FLAGGED(&ch, PLR_trans1));
  character_list = NULL;
}

static void test_ssj1_mastery(void)
{
  struct char_data ch;
  struct player_special_data specials;
  struct descriptor_data desc = {0};
  char first[] = "first";
  char revert[] = "revert";
  int seconds;

  init_char(&ch, &specials, CLASS_HALF_BREED);
  ch.desc = &desc;
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);
  update_ssj_time(&ch, 100000);
  update_ssj_time(&ch, 700000);
  assert(specials.saved.ssj1_seconds == 600);

  update_ssj_time(&ch, 800400);
  ch.desc = NULL;
  update_ssj_time(&ch, 0);
  ch.desc = &desc;
  update_ssj_time(&ch, 5000000);
  update_ssj_time(&ch, 5499600);
  assert(specials.saved.ssj1_seconds == 1200);
  assert(specials.saved.ssj1_milliseconds == 0);
  REMOVE_BIT(PLR_FLAGS(&ch), PLR_trans1);
  update_ssj_time(&ch, 5499600);
  update_ssj_time(&ch, 6000000);
  assert(specials.saved.ssj1_seconds == 1200);

  GET_LEVEL(&ch) = 4;
  GET_MANA(&ch) = 100000;
  GET_RAGE(&ch) = 100;
  do_ssj(&ch, first, 0, 0);
  assert(ch.char_specials.pending_ssj_transform_pulses == 3);
  assert(desc.wait == 3 * PULSE_VIOLENCE);
  cancel_ssj_transform(&ch);

  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);
  update_ssj_time(&ch, 6000000);
  update_ssj_time(&ch, 6000001);
  REMOVE_BIT(PLR_FLAGS(&ch), PLR_trans1);
  update_ssj_time(&ch, 6000001);
  assert(specials.saved.ssj1_seconds == 1200);
  assert(specials.saved.ssj1_milliseconds == 1);
  desc.wait = 0;
  do_ssj(&ch, first, 0, 0);
  assert(ch.char_specials.pending_ssj_transform_pulses == 1);
  assert(ch.char_specials.combat_wait == 1);
  assert(desc.wait == PULSE_VIOLENCE);
  character_list = &ch;
  perform_ssj_transform_tick();
  assert(PLR_FLAGGED(&ch, PLR_trans1));
  assert(!ch.char_specials.pending_ssj_transform);
  character_list = NULL;

  seconds = specials.saved.ssj1_seconds;
  ch.player.chclass = CLASS_Human;
  update_ssj_time(&ch, 7000000);
  update_ssj_time(&ch, 8000000);
  assert(specials.saved.ssj1_seconds == seconds);

  init_char(&ch, &specials, CLASS_saiyan);
  ch.desc = &desc;
  GET_RAGE(&ch) = 100;
  transform(&ch, 1, 2, 2, 5, 5, 0, 0, 40, 100000);
  assert(specials.ssj_last_update_ms != 0);
  specials.ssj_last_update_ms -= 2500;
  do_ssj(&ch, revert, 0, 0);
  assert(specials.saved.ssj1_seconds >= 2);
  assert(specials.ssj_last_update_ms == 0);
  seconds = specials.saved.ssj1_seconds;
  transform(&ch, 1, 2, 2, 5, 5, 0, 0, 40, 100000);
  specials.ssj_last_update_ms -= 2500;
  transform(&ch, 2, 3, 3, 10, 10, 0, 0, 50, 450000);
  assert(specials.saved.ssj1_seconds >= seconds + 2);
  assert(specials.ssj_last_update_ms != 0 && specials.ssj_tracked_level == 2);
  assert(PLR_FLAGGED(&ch, PLR_trans2));
}

static void test_higher_ssj_mastery(void)
{
  struct char_data ch, viewer;
  struct player_special_data specials, viewer_specials;
  struct descriptor_data desc = {0}, viewer_desc = {0};
  char second[] = "second", third[] = "third";
  int level;

  init_char(&ch, &specials, CLASS_HALF_BREED);
  ch.desc = &desc;
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);
  update_ssj_time(&ch, 100000);
  update_ssj_time(&ch, 200000);
  REMOVE_BIT(PLR_FLAGS(&ch), PLR_trans1);
  SET_BIT(PLR_FLAGS(&ch), PLR_trans2);
  update_ssj_time(&ch, 200000);
  update_ssj_time(&ch, 320500);
  REMOVE_BIT(PLR_FLAGS(&ch), PLR_trans2);
  SET_BIT(PLR_FLAGS(&ch), PLR_trans3);
  update_ssj_time(&ch, 320500);
  update_ssj_time(&ch, 370750);
  assert(specials.saved.ssj1_seconds == 100);
  assert(specials.saved.ssj2_seconds == 120 && specials.saved.ssj2_milliseconds == 500);
  assert(specials.saved.ssj3_seconds == 50 && specials.saved.ssj3_milliseconds == 250);
  ch.desc = NULL;
  update_ssj_time(&ch, 0);
  ch.desc = &desc;
  update_ssj_time(&ch, 900000);
  update_ssj_time(&ch, 900750);
  assert(specials.saved.ssj3_seconds == 51 && specials.saved.ssj3_milliseconds == 0);
  REMOVE_BIT(PLR_FLAGS(&ch), PLR_trans3);
  SET_BIT(PLR_FLAGS(&ch), PLR_ssjg);
  update_ssj_time(&ch, 900750);
  update_ssj_time(&ch, 950750);
  assert(specials.saved.ssj3_seconds == 51);

  for (level = 2; level <= 3; level++) {
    int *seconds, *milliseconds, pulse;
    int previous = level == 2 ? PLR_trans1 : PLR_trans2;
    int target = level == 2 ? PLR_trans2 : PLR_trans3;
    const char *form = level == 2 ? "Super Saiya-jin 2" : "Super Saiya-jin 3";
    char *command = level == 2 ? second : third;

    init_char(&ch, &specials, level == 2 ? CLASS_saiyan : CLASS_HALF_BREED);
    init_char(&viewer, &viewer_specials, CLASS_Human);
    ch.desc = &desc;
    desc.character = &ch;
    desc.next = &viewer_desc;
    viewer.desc = &viewer_desc;
    viewer_desc.character = &viewer;
    descriptor_list = &desc;
    message_viewers[0] = &viewer;
    memset(viewer_messages, 0, sizeof(viewer_messages));
    GET_LEVEL(&ch) = 4;
    GET_MANA(&ch) = 2200000;
    GET_RAGE(&ch) = 100;
    SET_BIT(PLR_FLAGS(&ch), previous);
    specials.saved.ssj1_seconds = 1201;
    specials.saved.ssj2_seconds = 2400;
    specials.saved.ssj3_seconds = 3600;
    seconds = level == 2 ? &specials.saved.ssj2_seconds : &specials.saved.ssj3_seconds;
    milliseconds = level == 2 ? &specials.saved.ssj2_milliseconds : &specials.saved.ssj3_milliseconds;

    do_ssj(&ch, command, 0, 0);
    assert(ch.char_specials.pending_ssj_transform == level);
    assert(ch.char_specials.pending_ssj_transform_pulses == 3);
    assert(desc.wait == 3 * PULSE_VIOLENCE);
    character_list = &ch;
    for (pulse = 0; pulse < PASSES_PER_SEC; pulse++)
      perform_ssj_transform_messages();
    assert(strstr(last_message, form));
    assert(strstr(last_observer_message, form) && viewer_messages[0] == 1);
    for (pulse = 0; pulse < PASSES_PER_SEC; pulse++)
      perform_ssj_transform_messages();
    assert(strstr(last_message, form) && viewer_messages[0] == 2);
    assert(PLR_FLAGGED(&ch, previous) && !PLR_FLAGGED(&ch, target));
    cancel_ssj_transform(&ch);

    *seconds = level == 2 ? 2400 : 3600;
    *milliseconds = 1;
    do_ssj(&ch, command, 0, 0);
    assert(ch.char_specials.pending_ssj_transform_pulses == 1);
    assert(desc.wait == PULSE_VIOLENCE && ch.char_specials.combat_wait == 1);
    perform_ssj_transform_tick();
    assert(!ch.char_specials.pending_ssj_transform);
    assert(PLR_FLAGGED(&ch, target) && !PLR_FLAGGED(&ch, previous));
    assert(strstr(last_message, form) && viewer_messages[0] == 3);
    character_list = NULL;
    descriptor_list = NULL;
    desc.next = NULL;

    init_char(&ch, &specials, CLASS_saiyan);
    ch.desc = &desc;
    GET_LEVEL(&ch) = 4;
    GET_MANA(&ch) = 2200000;
    GET_RAGE(&ch) = 100;
    SET_BIT(PLR_FLAGS(&ch), previous);
    do_ssj(&ch, command, 0, 0);
    GET_MANA(&ch) = 0;
    finish_ssj_buildup(&ch);
    assert(PLR_FLAGGED(&ch, previous) && !PLR_FLAGGED(&ch, target));
    assert(strstr(last_message, "do not have the power"));

    GET_MANA(&ch) = 2200000;
    do_ssj(&ch, command, 0, 0);
    GET_POS(&ch) = POS_DEAD;
    finish_ssj_buildup(&ch);
    assert(!ch.char_specials.pending_ssj_transform);
    assert(PLR_FLAGGED(&ch, previous) && !PLR_FLAGGED(&ch, target));

    GET_POS(&ch) = POS_STANDING;
    do_ssj(&ch, command, 0, 0);
    GET_RAGE(&ch) = 0;
    finish_ssj_buildup(&ch);
    assert(PLR_FLAGGED(&ch, previous) && !PLR_FLAGGED(&ch, target));
    assert(strstr(last_message, "RAGE"));
  }

  init_char(&ch, &specials, CLASS_saiyan);
  ch.desc = &desc;
  GET_LEVEL(&ch) = 4;
  GET_MANA(&ch) = 2200000;
  GET_RAGE(&ch) = 100;
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);
  do_ssj(&ch, second, 0, 0);
  REMOVE_BIT(PLR_FLAGS(&ch), PLR_trans1);
  finish_ssj_buildup(&ch);
  assert(!has_any_transformation_flag(&ch));
  assert(strstr(last_message, "unmet transformation requirements"));

  init_ssj3(&ch, &specials, CLASS_saiyan, 999);
  ch.desc = &desc;
  sync_ssj_time(&ch);
  specials.ssj_last_update_ms -= 2500;
  GET_MOVE(&ch) = 0;
  character_list = &ch;
  perform_ssj3_tick();
  assert(specials.saved.ssj3_seconds >= 2 && specials.ssj_tracked_level == 2);
  character_list = NULL;
}

static void test_ssj4_and_blue(void)
{
  struct char_data ch;
  struct player_special_data specials;
  struct descriptor_data desc = {0};
  int pulse;

  init_ssj3(&ch, &specials, CLASS_saiyan, 4);
  ch.desc = &desc;
  GET_MANA(&ch) = 50000000;
  GET_RAGE(&ch) = 79;
  do_ssj(&ch, "fourth", 0, 0);
  assert(!ch.char_specials.pending_ssj_transform);
  GET_RAGE(&ch) = 80;
  specials.saved.ssj4_time_ms = 3600000;
  do_ssj(&ch, "fourth", 0, 0);
  assert(ch.char_specials.pending_ssj_transform == 4);
  assert(ch.char_specials.pending_ssj_transform_pulses == 3);
  character_list = &ch;
  for (pulse = 0; pulse < PASSES_PER_SEC; pulse++)
    perform_ssj_transform_messages();
  assert(strstr(last_message, "Super Saiya-jin 4"));
  cancel_ssj_transform(&ch);
  assert(PLR_FLAGGED(&ch, PLR_trans3) && !PLR_FLAGGED(&ch, PLR_trans4));

  specials.saved.ssj4_time_ms = 3600001;
  do_ssj(&ch, "fourth", 0, 0);
  assert(ch.char_specials.pending_ssj_transform_pulses == 1);
  perform_ssj_transform_tick();
  character_list = NULL;
  assert(PLR_FLAGGED(&ch, PLR_trans4) && !PLR_FLAGGED(&ch, PLR_trans3));
  assert(GET_MAX_HIT(&ch) == 16000 && GET_MAX_MANA(&ch) == 16000);
  assert(GET_HITROLL(&ch) == 53 && GET_DAMROLL(&ch) == 54);
  specials.ssj_last_update_ms -= 2500;

  specials.saved.ssj_blue_time_ms = 86400000;
  do_ssj(&ch, "first", 0, 0);
  do_ssj(&ch, "god", 0, 0);
  do_ssj(&ch, "blue", 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans4) && !ch.char_specials.pending_ssj_transform);
  GET_HIT(&ch) = 13500;
  GET_MANA(&ch) = 8100;
  do_ssj(&ch, "revert", 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans3) && !PLR_FLAGGED(&ch, PLR_trans4));
  assert(specials.saved.ssj4_time_ms >= 3602501 && specials.ssj_tracked_level == 3);
  assert(GET_MAX_HIT(&ch) == 2000 && GET_HIT(&ch) == 13500);
  assert(GET_MAX_MANA(&ch) == 2000 && GET_MANA(&ch) == 1012);
  assert(GET_HITROLL(&ch) == 18 && GET_DAMROLL(&ch) == 19);
  GET_MANA(&ch) = 100000000;
  do_ssj(&ch, "god", 0, 0);
  finish_ssj_buildup(&ch);
  assert(PLR_FLAGGED(&ch, PLR_ssjg));
  do_ssj(&ch, "blue", 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_ssjBlue));
  do_ssj(&ch, "revert", 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_ssjg) && !PLR_FLAGGED(&ch, PLR_ssjBlue));

  init_ssj3(&ch, &specials, CLASS_HALF_BREED, 4);
  ch.desc = &desc;
  GET_MANA(&ch) = 50000000;
  do_ssj(&ch, "fourth", 0, 0);
  assert(!ch.char_specials.pending_ssj_transform && PLR_FLAGGED(&ch, PLR_trans3));

  init_ssj3(&ch, &specials, CLASS_saiyan, 4);
  ch.desc = &desc;
  GET_MANA(&ch) = 50000000;
  do_ssj(&ch, "fourth", 0, 0);
  GET_MANA(&ch) = 49999980;
  finish_ssj_buildup(&ch);
  assert(PLR_FLAGGED(&ch, PLR_trans3) && !PLR_FLAGGED(&ch, PLR_trans4));
  GET_MANA(&ch) = 50000000;
  do_ssj(&ch, "fourth", 0, 0);
  GET_RAGE(&ch) = 79;
  finish_ssj_buildup(&ch);
  assert(PLR_FLAGGED(&ch, PLR_trans3) && !PLR_FLAGGED(&ch, PLR_trans4));

  init_char(&ch, &specials, CLASS_saiyan);
  ch.desc = &desc;
  GET_LEVEL(&ch) = 4;
  GET_RAGE(&ch) = 80;
  GET_DAMROLL(&ch) = 0;
  GET_MANA(&ch) = 46500000;
  specials.saved.ssj_blue_time_ms = 86399999;
  do_ssj(&ch, "blue", 0, 0);
  assert(!has_any_transformation_flag(&ch));
  specials.saved.ssj_blue_time_ms = 86400000;
  GET_MANA(&ch) = 46499996;
  GET_DAMROLL(&ch) = 3;
  do_ssj(&ch, "blue", 0, 0);
  assert(!has_any_transformation_flag(&ch));
  GET_MANA(&ch) = 46500000;
  GET_DAMROLL(&ch) = 0;
  GET_RAGE(&ch) = 79;
  do_ssj(&ch, "blue", 0, 0);
  assert(!has_any_transformation_flag(&ch));
  GET_RAGE(&ch) = 80;
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);
  do_ssj(&ch, "blue", 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans1) && !PLR_FLAGGED(&ch, PLR_ssjBlue));
  REMOVE_BIT(PLR_FLAGS(&ch), PLR_trans1);
  SET_BIT(PRF_FLAGS(&ch), PRF_MYSTIC);
  do_ssj(&ch, "blue", 0, 0);
  assert(!has_any_transformation_flag(&ch));
  REMOVE_BIT(PRF_FLAGS(&ch), PRF_MYSTIC);
  do_ssj(&ch, "blue", 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_ssjBlue));
  assert(GET_MAX_HIT(&ch) == 400 && GET_MAX_MANA(&ch) == 400);
  specials.saved.ssj_blue_time_ms = 86397499;
  specials.ssj_last_update_ms -= 2501;
  do_ssj(&ch, "revert", 0, 0);
  assert(!has_any_transformation_flag(&ch));
  assert(specials.saved.ssj_blue_time_ms >= 86400000);

  init_char(&ch, &specials, CLASS_HALF_BREED);
  ch.desc = &desc;
  GET_LEVEL(&ch) = 4;
  GET_RAGE(&ch) = 80;
  GET_MANA(&ch) = 46500000;
  specials.saved.ssj_blue_time_ms = 86400000;
  do_ssj(&ch, "blue", 0, 0);
  assert(!has_any_transformation_flag(&ch));
}

static void test_ssj4_and_blue_time(void)
{
  struct char_data ch;
  struct player_special_data specials;
  struct descriptor_data desc = {0};

  init_char(&ch, &specials, CLASS_saiyan);
  ch.desc = &desc;
  SET_BIT(PLR_FLAGS(&ch), PLR_trans3);
  update_ssj_time(&ch, 1000);
  update_ssj_time(&ch, 2000);
  REMOVE_BIT(PLR_FLAGS(&ch), PLR_trans3);
  SET_BIT(PLR_FLAGS(&ch), PLR_trans4);
  update_ssj_time(&ch, 2000);
  update_ssj_time(&ch, 602500);
  REMOVE_BIT(PLR_FLAGS(&ch), PLR_trans4);
  SET_BIT(PLR_FLAGS(&ch), PLR_ssjBlue);
  update_ssj_time(&ch, 602500);
  update_ssj_time(&ch, 1203000);
  assert(specials.saved.ssj3_seconds == 1);
  assert(specials.saved.ssj4_time_ms == 600500);
  assert(specials.saved.ssj_blue_time_ms == 600500);

  ch.desc = NULL;
  update_ssj_time(&ch, 0);
  ch.desc = &desc;
  update_ssj_time(&ch, 9000000);
  update_ssj_time(&ch, 9000500);
  assert(specials.saved.ssj_blue_time_ms == 601000);
  REMOVE_BIT(PLR_FLAGS(&ch), PLR_ssjBlue);
  update_ssj_time(&ch, 9000500);
  update_ssj_time(&ch, 10000000);
  assert(specials.saved.ssj4_time_ms == 600500);
  assert(specials.saved.ssj_blue_time_ms == 601000);

  SET_BIT(PLR_FLAGS(&ch), PLR_trans4);
  specials.saved.ssj4_time_ms = LONG_MAX - 1;
  update_ssj_time(&ch, 10000000);
  update_ssj_time(&ch, 10000010);
  assert(specials.saved.ssj4_time_ms == LONG_MAX);
}

static void test_god_mastery(void)
{
  struct char_data ch;
  struct player_special_data specials;
  struct descriptor_data desc = {0};

  init_ssj3(&ch, &specials, CLASS_saiyan, 4);
  ch.desc = &desc;
  GET_MANA(&ch) = 50000000;
  specials.form_mastery_state = 1;
  specials.form_mastery_ms[31] = 4800000;
  do_ssj(&ch, "god", 0, 0);
  assert(ch.char_specials.pending_ssj_transform == 5);
  assert(ch.char_specials.pending_ssj_transform_pulses == 3);
  character_list = &ch;
  for (int i = 0; i < PASSES_PER_SEC; i++)
    perform_ssj_transform_messages();
  assert(strstr(last_message, "Super Saiya-jin God"));
  character_list = NULL;
  cancel_ssj_transform(&ch);

  specials.form_mastery_ms[31]++;
  do_ssj(&ch, "god", 0, 0);
  assert(ch.char_specials.pending_ssj_transform_pulses == 1);
  finish_ssj_buildup(&ch);
  assert(PLR_FLAGGED(&ch, PLR_ssjg) && specials.ssj_tracked_level == 5);
  specials.ssj_last_update_ms = 1000;
  update_ssj_time(&ch, 1500);
  assert(specials.form_mastery_ms[31] == 4800501);
  ch.desc = NULL;
  update_ssj_time(&ch, 0);
  ch.desc = &desc;
  update_ssj_time(&ch, 100000);
  update_ssj_time(&ch, 100250);
  assert(specials.form_mastery_ms[31] == 4800751);
  REMOVE_BIT(PLR_FLAGS(&ch), PLR_ssjg);
  update_ssj_time(&ch, 100250);
  update_ssj_time(&ch, 200000);
  assert(specials.form_mastery_ms[31] == 4800751);

  init_ssj3(&ch, &specials, CLASS_saiyan, 4);
  ch.desc = &desc;
  GET_MANA(&ch) = 50000000;
  do_ssj(&ch, "god", 0, 0);
  GET_MANA(&ch) = 0;
  finish_ssj_buildup(&ch);
  assert(PLR_FLAGGED(&ch, PLR_trans3) && !PLR_FLAGGED(&ch, PLR_ssjg));
  GET_MANA(&ch) = 50000000;
  do_ssj(&ch, "god", 0, 0);
  ch.desc = NULL;
  finish_ssj_buildup(&ch);
  assert(!ch.char_specials.pending_ssj_transform && !PLR_FLAGGED(&ch, PLR_ssjg));
  ch.desc = &desc;
  do_ssj(&ch, "god", 0, 0);
  GET_RAGE(&ch) = 69;
  finish_ssj_buildup(&ch);
  assert(PLR_FLAGGED(&ch, PLR_trans3) && !PLR_FLAGGED(&ch, PLR_ssjg));
  GET_RAGE(&ch) = 100;
  do_ssj(&ch, "god", 0, 0);
  GET_CLASS(&ch) = CLASS_Human;
  finish_ssj_buildup(&ch);
  assert(!ch.char_specials.pending_ssj_transform && !PLR_FLAGGED(&ch, PLR_ssjg));

  init_ssj3(&ch, &specials, CLASS_saiyan, 4);
  ch.desc = &desc;
  GET_MANA(&ch) = 50000000;
  specials.form_mastery_state = -1;
  last_message[0] = '\0';
  do_ssj(&ch, "god", 0, 0);
  assert(!ch.char_specials.pending_ssj_transform);
  assert(strstr(last_message, "mastery is unavailable"));
}

static void test_other_stage_mastery_thresholds(void)
{
  static const int flags[] = {0, PLR_trans1, PLR_trans2, PLR_trans3,
                              PLR_trans4, PLR_trans5};
  static char *const arguments[] = {NULL, "first", "second", "third", "fourth", "gold"};
  struct char_data ch;
  struct player_special_data specials;
  struct descriptor_data desc = {0};
  int stage;

  for (stage = 2; stage <= 5; stage++) {
    init_char(&ch, &specials, CLASS_icer);
    ch.desc = &desc;
    GET_LEVEL(&ch) = 4;
    GET_MANA(&ch) = 1000000000;
    SET_BIT(PLR_FLAGS(&ch), flags[stage - 1]);
    specials.form_mastery_state = 1;
    specials.form_mastery_ms[15 + stage - 1] = stage * 1200000LL;
    do_transform(&ch, arguments[stage], 0, 0);
    assert(ch.char_specials.pending_ssj_transform_pulses == 3);
    cancel_ssj_transform(&ch);
    specials.form_mastery_ms[15 + stage - 1]++;
    do_transform(&ch, arguments[stage], 0, 0);
    assert(ch.char_specials.pending_ssj_transform_pulses == 1);
    finish_ssj_buildup(&ch);
    assert(PLR_FLAGGED(&ch, flags[stage]));
  }
}

static void test_other_form_mastery(void)
{
  static const struct {
    int class_id, index;
    void (*command)(struct char_data *, char *, int, int);
    char *argument;
  } mastered_forms[] = {
    {CLASS_Human, 0, do_boost, "powerup"},
    {CLASS_Namek, 5, do_snamek, "first"},
    {CLASS_demon, 10, do_janemba, "first"},
    {CLASS_icer, 15, do_transform, "first"},
    {CLASS_BIODROID, 20, do_perfection, "hatch"},
    {CLASS_MAJIN, 25, do_majinmorph, "good"},
    {CLASS_HALF_BREED, 30, do_mystic, "powerup"}
  };
  struct char_data ch;
  struct player_special_data specials;
  struct descriptor_data desc = {0};
  size_t i;

  for (i = 0; i < sizeof(mastered_forms) / sizeof(mastered_forms[0]); i++) {
    init_char(&ch, &specials, mastered_forms[i].class_id);
    ch.desc = &desc;
    GET_LEVEL(&ch) = 4;
    GET_MANA(&ch) = 1000000000;
    specials.form_mastery_state = 1;
    specials.form_mastery_ms[mastered_forms[i].index] = 1200001;
    mastered_forms[i].command(&ch, mastered_forms[i].argument, 0, 0);
    assert(ch.char_specials.pending_ssj_transform_pulses == 1);
    finish_ssj_buildup(&ch);
    if (mastered_forms[i].index == 30)
      assert(PRF_FLAGGED(&ch, PRF_MYSTIC));
    else
      assert(PLR_FLAGGED(&ch, PLR_trans1));
  }

  init_char(&ch, &specials, CLASS_Human);
  ch.desc = &desc;
  GET_LEVEL(&ch) = 4;
  GET_MANA(&ch) = 800000;
  do_boost(&ch, "powerup", 0, 0);
  assert(ch.char_specials.pending_ssj_transform_pulses == 3);
  character_list = &ch;
  for (int i = 0; i < PASSES_PER_SEC; i++)
    perform_ssj_transform_messages();
  assert(strstr(last_message, "gather power to transform into"));
  character_list = NULL;
  finish_ssj_buildup(&ch);
  assert(PLR_FLAGGED(&ch, PLR_trans1));
  assert(specials.form_tracked_index == 1);
  specials.form_last_update_ms = 1000;
  update_ssj_time(&ch, 1201000);
  assert(specials.form_mastery_ms[0] == 1200000);
  ch.desc = NULL;
  update_ssj_time(&ch, 0);
  ch.desc = &desc;
  update_ssj_time(&ch, 5000000);
  update_ssj_time(&ch, 5000001);
  assert(specials.form_mastery_ms[0] == 1200001);
  specials.form_last_update_ms = 0;
  do_boost(&ch, "revert", 0, 0);
  specials.form_mastery_ms[0] = 1200000;
  do_boost(&ch, "powerup", 0, 0);
  assert(ch.char_specials.pending_ssj_transform_pulses == 3);
  cancel_ssj_transform(&ch);
  specials.form_mastery_ms[0] = 1200001;
  do_boost(&ch, "powerup", 0, 0);
  assert(ch.char_specials.pending_ssj_transform_pulses == 1);
  finish_ssj_buildup(&ch);
  GET_MANA(&ch) = 4000000;
  do_boost(&ch, "super", 0, 0);
  assert(ch.char_specials.pending_ssj_transform_pulses == 3);
  cancel_ssj_transform(&ch);

  init_char(&ch, &specials, CLASS_demon);
  ch.desc = &desc;
  GET_LEVEL(&ch) = 4;
  GET_MANA(&ch) = 800000;
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);
  update_ssj_time(&ch, 1000);
  update_ssj_time(&ch, 2000);
  assert(specials.form_tracked_index == 0);
  REMOVE_BIT(PLR_FLAGS(&ch), PLR_trans1);
  specials.form_last_update_ms = 0;
  specials.form_mastery_ms[0] = 1200001;
  do_boost(&ch, "powerup", 0, 0);
  assert(ch.char_specials.pending_ssj_transform_pulses == 0);
  assert(specials.form_active_family == 0);
  do_janemba(&ch, "first", 0, 0);
  assert(ch.char_specials.pending_ssj_transform_pulses == 3);
  finish_ssj_buildup(&ch);
  assert(specials.form_active_family == 3);
  assert(specials.form_mastery_ms[10] < 1200001);

  init_char(&ch, &specials, CLASS_HALF_BREED);
  ch.desc = &desc;
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1);
  SET_BIT(PRF_FLAGS(&ch), PRF_MYSTIC);
  update_ssj_time(&ch, 1000);
  update_ssj_time(&ch, 2000);
  assert(specials.saved.ssj1_seconds == 1);
  assert(specials.form_mastery_ms[30] == 1000);
  REMOVE_BIT(PRF_FLAGS(&ch), PRF_MYSTIC);
  update_ssj_time(&ch, 2500);
  update_ssj_time(&ch, 3000);
  assert(specials.saved.ssj1_seconds == 2);
  assert(specials.form_mastery_ms[30] == 1500);

  init_char(&ch, &specials, CLASS_Namek);
  ch.desc = &desc;
  GET_LEVEL(&ch) = 4;
  GET_MANA(&ch) = 1000000;
  do_snamek(&ch, "first", 0, 0);
  GET_MANA(&ch) = 0;
  finish_ssj_buildup(&ch);
  assert(!has_any_transformation_flag(&ch));
  GET_MANA(&ch) = 1000000;
  do_snamek(&ch, "first", 0, 0);
  GET_POS(&ch) = POS_DEAD;
  finish_ssj_buildup(&ch);
  assert(!ch.char_specials.pending_ssj_transform);
  assert(!has_any_transformation_flag(&ch));

  GET_POS(&ch) = POS_STANDING;
  do_snamek(&ch, "first", 0, 0);
  ch.desc = NULL;
  finish_ssj_buildup(&ch);
  assert(!ch.char_specials.pending_ssj_transform);
  assert(!has_any_transformation_flag(&ch));
  ch.desc = &desc;
  do_snamek(&ch, "first", 0, 0);
  GET_CLASS(&ch) = CLASS_Human;
  finish_ssj_buildup(&ch);
  assert(!ch.char_specials.pending_ssj_transform);
  assert(!has_any_transformation_flag(&ch));
}

#ifdef CIRCLE_UNIX
static void test_other_form_persistence(void)
{
  char directory[] = "/tmp/sfp-form-mastery-XXXXXX";
  char original[MAX_STRING_LENGTH];
  struct char_data ch, loaded;
  struct player_special_data specials, loaded_specials;
  struct descriptor_data desc = {0};
  FILE *file;

  assert(getcwd(original, sizeof(original)) && mkdtemp(directory));
  assert(chdir(directory) == 0);
  assert(mkdir("plrobjs", 0700) == 0 && mkdir("plrobjs/P-T", 0700) == 0);
  init_char(&ch, &specials, CLASS_demon);
  ch.desc = &desc;
  GET_IDNUM(&ch) = 123;
  specials.form_mastery_state = 1;
  specials.form_mastery_dirty = 1;
  specials.form_active_class = CLASS_demon;
  specials.form_active_family = 3;
  specials.form_mastery_ms[0] = 1200001;
  specials.form_mastery_ms[10] = 1234567;
  specials.form_mastery_ms[30] = 7654321;
  specials.form_mastery_ms[31] = 4800001;
  save_form_mastery(&ch);
  assert(!specials.form_mastery_dirty);

  init_char(&loaded, &loaded_specials, CLASS_demon);
  loaded.desc = &desc;
  GET_IDNUM(&loaded) = 123;
  do_status(&loaded, "", 0, 0);
  assert(strstr(last_message, "Janemba First") && strstr(last_message, "Mastered"));
  assert(loaded_specials.form_mastery_state == 1);
  SET_BIT(PLR_FLAGS(&loaded), PLR_trans1);
  update_ssj_time(&loaded, 1000);
  assert(loaded_specials.form_mastery_state == 1);
  assert(loaded_specials.form_active_family == 3);
  assert(loaded_specials.form_mastery_ms[0] == 1200001);
  assert(loaded_specials.form_mastery_ms[10] == 1234567);
  assert(loaded_specials.form_mastery_ms[30] == 7654321);
  assert(loaded_specials.form_mastery_ms[31] == 4800001);
  update_ssj_time(&loaded, 1500);
  save_form_mastery(&loaded);
  assert(!loaded_specials.form_mastery_dirty);
  init_char(&loaded, &loaded_specials, CLASS_demon);
  loaded.desc = &desc;
  GET_IDNUM(&loaded) = 123;
  SET_BIT(PLR_FLAGS(&loaded), PLR_trans1);
  update_ssj_time(&loaded, 2000);
  assert(loaded_specials.form_mastery_ms[10] == 1235067);

  init_char(&loaded, &loaded_specials, CLASS_saiyan);
  loaded.desc = &desc;
  GET_IDNUM(&loaded) = 123;
  do_status(&loaded, "", 0, 0);
  assert(strstr(last_message, "SSJ God") && strstr(last_message, "Mastered"));
  assert(loaded_specials.form_mastery_ms[31] == 4800001);

  file = fopen("plrobjs/P-T/tester.mastery.123", "w");
  assert(file && fputs("invalid\n", file) >= 0 && fclose(file) == 0);
  init_char(&loaded, &loaded_specials, CLASS_demon);
  loaded.desc = &desc;
  GET_IDNUM(&loaded) = 123;
  SET_BIT(PLR_FLAGS(&loaded), PLR_trans1);
  update_ssj_time(&loaded, 1000);
  assert(loaded_specials.form_mastery_state == -1);
  loaded_specials.form_mastery_dirty = 1;
  save_form_mastery(&loaded);
  file = fopen("plrobjs/P-T/tester.mastery.123", "r");
  assert(file && fgetc(file) == 'i' && fclose(file) == 0);
  delete_form_mastery("Tester", 123);
  assert(rmdir("plrobjs/P-T") == 0 && rmdir("plrobjs") == 0);
  assert(chdir(original) == 0 && rmdir(directory) == 0);
}
#endif

static void test_other_form_messages(void)
{
  static const struct {
    int class_id, previous;
    void (*command)(struct char_data *, char *, int, int);
    char *argument;
    const char *name;
    int has_completion_description;
  } cases[] = {
    {CLASS_Human, 0, do_boost, "powerup", "Boosted form", 0},
    {CLASS_Namek, PLR_trans1, do_snamek, "second", "Super Namek!! Second Form", 0},
    {CLASS_demon, 0, do_janemba, "first", "Evil Janemba", 0},
    {CLASS_icer, PLR_trans4, do_transform, "gold", "Golden Form", 0},
    {CLASS_BIODROID, 0, do_perfection, "hatch", "Hatched form", 1},
    {CLASS_MAJIN, 0, do_majinmorph, "good", "Good Majin", 1},
    {CLASS_HALF_BREED, 0, do_mystic, "powerup", "Mystic form", 1}
  };
  struct char_data ch, viewers[5];
  struct player_special_data specials, viewer_specials[5];
  struct descriptor_data descriptors[6];
  size_t c;
  int i, pulse;

  test_rooms[0].zone = test_rooms[1].zone = 0;
  test_rooms[2].zone = 1;
  for (c = 0; c < sizeof(cases) / sizeof(cases[0]); c++) {
    memset(descriptors, 0, sizeof(descriptors));
    init_char(&ch, &specials, cases[c].class_id);
    ch.in_room = 0;
    ch.desc = &descriptors[0];
    descriptors[0].character = &ch;
    for (i = 0; i < 5; i++) {
      init_char(&viewers[i], &viewer_specials[i], CLASS_Human);
      viewers[i].in_room = i == 0 || i >= 3 ? 0 : i;
      viewers[i].desc = &descriptors[i + 1];
      descriptors[i + 1].character = &viewers[i];
      descriptors[i].next = &descriptors[i + 1];
      message_viewers[i] = &viewers[i];
    }
    GET_POS(&viewers[3]) = POS_SLEEPING;
    SET_BIT(PLR_FLAGS(&viewers[4]), PLR_WRITING);
    descriptor_list = &descriptors[0];
    character_list = &ch;
    GET_LEVEL(&ch) = 4;
    GET_MANA(&ch) = 1000000000;
    SET_BIT(PLR_FLAGS(&ch), cases[c].previous);
    specials.form_mastery_state = 1;
    memset(viewer_messages, 0, sizeof(viewer_messages));
    memset(viewer_message_text, 0, sizeof(viewer_message_text));
    global_messages = form_char_acts = form_room_acts = 0;
    capture_form_act = 1;
    last_message[0] = '\0';

    cases[c].command(&ch, cases[c].argument, 0, 0);
    assert(ch.char_specials.pending_ssj_transform);
    assert(viewer_messages[0] == 0 && viewer_messages[1] == 0);
    for (pulse = 0; pulse < PASSES_PER_SEC; pulse++)
      perform_ssj_transform_messages();
    assert(strstr(last_message, cases[c].name));
    assert(strstr(viewer_message_text[0], "$n"));
    assert(strstr(viewer_message_text[0], cases[c].name));
    assert(strstr(viewer_message_text[1], "someone powers up"));
    assert(strstr(viewer_message_text[1], cases[c].name));
    assert(viewer_messages[0] == 1 && viewer_messages[1] == 1);
    assert(viewer_messages[2] == 0 && viewer_messages[3] == 0 && viewer_messages[4] == 0);
    assert(global_messages == 0);

    for (pulse = 0; pulse < PASSES_PER_SEC; pulse++)
      perform_ssj_transform_messages();
    assert(viewer_messages[0] == 2 && viewer_messages[1] == 2);
    assert(strstr(last_message, cases[c].name));
    finish_ssj_buildup(&ch);
    assert(!ch.char_specials.pending_ssj_transform);
    assert(viewer_messages[0] == (cases[c].has_completion_description ? 2 : 3));
    assert(viewer_messages[1] == 3 && viewer_messages[2] == 0);
    assert(strstr(viewer_message_text[1], cases[c].name));
    assert(global_messages == 0);
    if (cases[c].has_completion_description)
      assert(form_char_acts == 1 && form_room_acts == 1);
    else
      assert(strstr(last_message, cases[c].name));
    capture_form_act = 0;
    character_list = NULL;
    descriptor_list = NULL;
  }

  init_char(&ch, &specials, CLASS_Namek);
  ch.in_room = 0;
  ch.desc = &descriptors[0];
  GET_LEVEL(&ch) = 4;
  GET_MANA(&ch) = 1000000000;
  specials.form_mastery_state = 1;
  descriptor_list = &descriptors[0];
  character_list = &ch;
  memset(viewer_messages, 0, sizeof(viewer_messages));
  global_messages = 0;
  do_snamek(&ch, "first", 0, 0);
  for (pulse = 0; pulse < 2 * PASSES_PER_SEC; pulse++)
    perform_ssj_transform_messages();
  GET_MANA(&ch) = 0;
  finish_ssj_buildup(&ch);
  assert(!PLR_FLAGGED(&ch, PLR_trans1));
  assert(viewer_messages[0] == 2 && viewer_messages[1] == 2);
  assert(global_messages == 0);

  init_char(&ch, &specials, CLASS_Human);
  ch.in_room = 0;
  ch.desc = &descriptors[0];
  GET_LEVEL(&ch) = 4;
  GET_MANA(&ch) = 1000000000;
  specials.form_mastery_state = 1;
  specials.form_mastery_ms[0] = 1200001;
  memset(viewer_messages, 0, sizeof(viewer_messages));
  do_boost(&ch, "powerup", 0, 0);
  assert(ch.char_specials.pending_ssj_transform_pulses == 1);
  finish_ssj_buildup(&ch);
  assert(PLR_FLAGGED(&ch, PLR_trans1));
  assert(viewer_messages[0] == 1 && viewer_messages[1] == 1);
  assert(global_messages == 0);
  character_list = NULL;
  descriptor_list = NULL;
}

static void test_ssj1_buildup_messages(void)
{
  struct char_data ch, viewers[5];
  struct player_special_data specials;
  struct player_special_data viewer_specials[5];
  struct descriptor_data descriptors[6] = {{0}};
  char first[] = "first";
  int pulse, i;

  init_char(&ch, &specials, CLASS_saiyan);
  ch.in_room = 0;
  ch.desc = &descriptors[0];
  descriptors[0].character = &ch;
  test_rooms[0].zone = test_rooms[1].zone = 0;
  test_rooms[2].zone = 1;
  for (i = 0; i < 5; i++) {
    init_char(&viewers[i], &viewer_specials[i], CLASS_Human);
    viewers[i].in_room = i == 3 ? NOWHERE : i == 4 ? 0 : i;
    viewers[i].desc = &descriptors[i + 1];
    descriptors[i + 1].character = &viewers[i];
    descriptors[i].next = &descriptors[i + 1];
    message_viewers[i] = &viewers[i];
  }
  descriptors[5].connected = CON_CLOSE;
  descriptor_list = &descriptors[0];
  GET_LEVEL(&ch) = 4;
  GET_MANA(&ch) = 100000;
  GET_RAGE(&ch) = 100;
  do_ssj(&ch, first, 0, 0);
  character_list = &ch;
  memset(viewer_messages, 0, sizeof(viewer_messages));
  global_messages = 0;
  last_message[0] = '\0';

  for (pulse = 1; pulse <= 3 * PASSES_PER_SEC; pulse++) {
    perform_ssj_transform_messages();
    assert(!PLR_FLAGGED(&ch, PLR_trans1));
    assert(viewer_messages[0] == (pulse >= PASSES_PER_SEC) + (pulse >= 2 * PASSES_PER_SEC));
    assert(viewer_messages[1] == viewer_messages[0]);
    assert(viewer_messages[2] == 0 && viewer_messages[3] == 0 && viewer_messages[4] == 0);
    assert(global_messages == 0);
    if (pulse < PASSES_PER_SEC)
      assert(last_message[0] == '\0');
    if (pulse == PASSES_PER_SEC) {
      assert(strstr(last_message, "&10earth &12trembles &15and &12shakes"));
      assert(strstr(last_observer_message, "as $n begins to transform into &11Super Saiya-jin"));
    }
    if (pulse == 2 * PASSES_PER_SEC) {
      assert(strstr(last_message, "&11yellow glow &15begins to appear around you"));
      assert(strstr(last_observer_message, "&11yellow glow &15begins to appear around $n"));
    }
    if (pulse == PASSES_PER_SEC || pulse == 2 * PASSES_PER_SEC) {
      assert(strstr(last_message, "&00\r\n"));
      assert(strcmp(last_observer_message + strlen(last_observer_message) - 3, "&00") == 0);
    }
  }
  perform_ssj_transform_tick();
  perform_ssj_transform_tick();
  perform_ssj_transform_tick();
  assert(PLR_FLAGGED(&ch, PLR_trans1));
  assert(strstr(last_message, "&11power grow substantially &15as you achieve"));
  assert(strstr(last_observer_message, "$n's &11power grows substantially"));
  assert(strstr(last_message, "&00\r\n"));
  assert(strcmp(last_observer_message + strlen(last_observer_message) - 3, "&00") == 0);
  assert(viewer_messages[0] == 3 && viewer_messages[1] == 3);
  assert(viewer_messages[2] == 0 && viewer_messages[3] == 0 && viewer_messages[4] == 0);
  assert(global_messages == 0);
  perform_ssj_transform_messages();
  assert(viewer_messages[0] == 3 && viewer_messages[1] == 3);

  init_char(&ch, &specials, CLASS_saiyan);
  ch.in_room = 0;
  ch.desc = &descriptors[0];
  GET_LEVEL(&ch) = 4;
  GET_MANA(&ch) = 100000;
  GET_RAGE(&ch) = 100;
  do_ssj(&ch, first, 0, 0);
  memset(viewer_messages, 0, sizeof(viewer_messages));
  for (pulse = 0; pulse < PASSES_PER_SEC; pulse++)
    perform_ssj_transform_messages();
  assert(viewer_messages[0] == 1 && viewer_messages[1] == 1);
  cancel_ssj_transform(&ch);
  for (pulse = 0; pulse < 3 * PASSES_PER_SEC; pulse++)
    perform_ssj_transform_messages();
  assert(viewer_messages[0] == 1 && viewer_messages[1] == 1 && global_messages == 0);
  assert(strstr(last_message, "interrupted"));

  init_char(&ch, &specials, CLASS_saiyan);
  ch.in_room = 0;
  ch.desc = &descriptors[0];
  GET_LEVEL(&ch) = 4;
  GET_MANA(&ch) = 100000;
  GET_RAGE(&ch) = 100;
  do_ssj(&ch, first, 0, 0);
  memset(viewer_messages, 0, sizeof(viewer_messages));
  for (pulse = 0; pulse < 2 * PASSES_PER_SEC; pulse++)
    perform_ssj_transform_messages();
  GET_RAGE(&ch) = 0;
  perform_ssj_transform_tick();
  perform_ssj_transform_tick();
  perform_ssj_transform_tick();
  assert(!PLR_FLAGGED(&ch, PLR_trans1));
  assert(strstr(last_message, "RAGE"));
  assert(viewer_messages[0] == 2 && viewer_messages[1] == 2);

  init_char(&ch, &specials, CLASS_saiyan);
  ch.in_room = 0;
  ch.desc = &descriptors[0];
  GET_LEVEL(&ch) = 4;
  GET_MANA(&ch) = 100000;
  GET_RAGE(&ch) = 100;
  do_ssj(&ch, first, 0, 0);
  GET_POS(&ch) = POS_DEAD;
  perform_ssj_transform_messages();
  assert(!ch.char_specials.pending_ssj_transform);
  assert(strstr(last_message, "interrupted"));
  assert(viewer_messages[0] == 2 && viewer_messages[1] == 2 && global_messages == 0);
  character_list = NULL;
  descriptor_list = NULL;
}

int main(void)
{
  struct char_data ch;
  struct player_special_data specials;
  char revert[] = "revert";

  logfile = tmpfile();
  assert(logfile);
  init_char(&ch, &specials, CLASS_Human);
  transform_boost(&ch, 1, 2, 2, 5, 2, 800000);
  transform_boost(&ch, 2, 3, 3, 10, 2, 4000000);
  assert(GET_MAX_HIT(&ch) == 300 && GET_HITROLL(&ch) == 5 && GET_DAMROLL(&ch) == 14);
  transform_boost(&ch, 2, 3, 3, 10, 2, 4000000);
  assert(GET_MAX_HIT(&ch) == 300 && GET_DAMROLL(&ch) == 14);
  transform_boost(&ch, 4, 2, 2, 20, 2, 50000000);
  assert(PLR_FLAGGED(&ch, PLR_trans2) && GET_MAX_HIT(&ch) == 300);
  do_boost(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans1) && !PLR_FLAGGED(&ch, PLR_trans2));
  assert(GET_MAX_HIT(&ch) == 200 && GET_MAX_MANA(&ch) == 200);
  assert(GET_HITROLL(&ch) == 5 && GET_DAMROLL(&ch) == 9);
  do_boost(&ch, revert, 0, 0);
  check_base(&ch);

  init_char(&ch, &specials, CLASS_Namek);
  transform_namek(&ch, 1, 2, 2, 5, 2, 2, 1000000);
  transform_namek(&ch, 2, 3, 3, 10, 2, 2, 2000000);
  assert(GET_MAX_HIT(&ch) == 300 && GET_DEX(&ch) == 12);
  do_snamek(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans1) && !PLR_FLAGGED(&ch, PLR_trans2));
  assert(GET_MAX_HIT(&ch) == 200 && GET_MAX_MANA(&ch) == 200);
  assert(GET_HITROLL(&ch) == 5 && GET_DAMROLL(&ch) == 9 && GET_DEX(&ch) == 12);
  do_snamek(&ch, revert, 0, 0);
  check_base(&ch);

  init_char(&ch, &specials, CLASS_demon);
  transform_janemba(&ch, 1, 5000, 5000, 5, 2, 2, 800000);
  transform_janemba(&ch, 2, 15000, 15000, 10, 2, 2, 5000000);
  assert(GET_MAX_HIT(&ch) == 15100 && GET_DEX(&ch) == 12);
  do_janemba(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans1) && !PLR_FLAGGED(&ch, PLR_trans2));
  assert(GET_MAX_HIT(&ch) == 5100 && GET_MAX_MANA(&ch) == 5100);
  assert(GET_HITROLL(&ch) == 5 && GET_DAMROLL(&ch) == 9 && GET_DEX(&ch) == 12);
  do_janemba(&ch, revert, 0, 0);
  check_base(&ch);

  init_char(&ch, &specials, CLASS_icer);
  transform_icer(&ch, 1, 2, 2, 5, 2, 800000);
  transform_icer(&ch, 2, 3, 3, 10, 2, 1600000);
  transform_icer(&ch, 3, 2, 2, 15, 2, 3500000);
  transform_icer(&ch, 4, 2, 2, 20, 2, 50000000);
  transform_icer(&ch, 5, 2, 2, 20, 2, 1000000000);
  assert(PLR_FLAGGED(&ch, PLR_trans5) && GET_MAX_HIT(&ch) == 800);
  do_transform(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans4) && !PLR_FLAGGED(&ch, PLR_trans5));
  assert(GET_MAX_HIT(&ch) == 400 && GET_DAMROLL(&ch) == 24);
  do_transform(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans3) && !PLR_FLAGGED(&ch, PLR_trans4));
  assert(GET_MAX_HIT(&ch) == 400 && GET_DAMROLL(&ch) == 19);
  do_transform(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans2) && !PLR_FLAGGED(&ch, PLR_trans3));
  assert(GET_MAX_HIT(&ch) == 300 && GET_DAMROLL(&ch) == 14);
  do_transform(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans1) && !PLR_FLAGGED(&ch, PLR_trans2));
  assert(GET_MAX_HIT(&ch) == 200 && GET_DAMROLL(&ch) == 9);
  do_transform(&ch, revert, 0, 0);
  check_base(&ch);

  init_char(&ch, &specials, CLASS_ANDROID);
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1 | PLR_trans2 | PLR_trans3 |
          PLR_trans4 | PLR_trans5 | PLR_trans6);
  GET_MAX_HIT(&ch) = GET_MAX_MANA(&ch) = 247100;
  do_upgrade(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans5) && !PLR_FLAGGED(&ch, PLR_trans6));
  assert(GET_MAX_HIT(&ch) == 47100 && GET_MAX_MANA(&ch) == 47100);
  do_upgrade(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans4) && !PLR_FLAGGED(&ch, PLR_trans5));
  assert(GET_MAX_HIT(&ch) == 32100 && GET_MAX_MANA(&ch) == 32100);
  do_upgrade(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans3) && !PLR_FLAGGED(&ch, PLR_trans4));
  assert(GET_MAX_HIT(&ch) == 21100 && GET_MAX_MANA(&ch) == 21100);
  do_upgrade(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans2) && !PLR_FLAGGED(&ch, PLR_trans3));
  assert(GET_MAX_HIT(&ch) == 11600 && GET_MAX_MANA(&ch) == 11600);
  do_upgrade(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans1) && !PLR_FLAGGED(&ch, PLR_trans2));
  assert(GET_MAX_HIT(&ch) == 5100 && GET_MAX_MANA(&ch) == 5100);
  do_upgrade(&ch, revert, 0, 0);
  check_base(&ch);

  init_char(&ch, &specials, CLASS_BIODROID);
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1 | PLR_trans2 | PLR_trans3 | PLR_trans4);
  GET_MAX_HIT(&ch) = GET_MAX_MANA(&ch) = 80100;
  do_perfection(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans3) && !PLR_FLAGGED(&ch, PLR_trans4));
  assert(GET_MAX_HIT(&ch) == 35100 && GET_MAX_MANA(&ch) == 35100);
  do_perfection(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans2) && !PLR_FLAGGED(&ch, PLR_trans3));
  assert(GET_MAX_HIT(&ch) == 15100 && GET_MAX_MANA(&ch) == 15100);
  do_perfection(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans1) && !PLR_FLAGGED(&ch, PLR_trans2));
  assert(GET_MAX_HIT(&ch) == 5100 && GET_MAX_MANA(&ch) == 5100);
  do_perfection(&ch, revert, 0, 0);
  check_base(&ch);

  init_char(&ch, &specials, CLASS_MAJIN);
  SET_BIT(PLR_FLAGS(&ch), PLR_trans1 | PLR_trans2 | PLR_trans3 | PLR_trans4);
  GET_MAX_HIT(&ch) = GET_MAX_MANA(&ch) = 80100;
  do_majinmorph(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans3) && !PLR_FLAGGED(&ch, PLR_trans4));
  assert(GET_MAX_HIT(&ch) == 35100 && GET_MAX_MANA(&ch) == 35100);
  do_majinmorph(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans2) && !PLR_FLAGGED(&ch, PLR_trans3));
  assert(GET_MAX_HIT(&ch) == 15100 && GET_MAX_MANA(&ch) == 15100);
  do_majinmorph(&ch, revert, 0, 0);
  assert(PLR_FLAGGED(&ch, PLR_trans1) && !PLR_FLAGGED(&ch, PLR_trans2));
  assert(GET_MAX_HIT(&ch) == 5100 && GET_MAX_MANA(&ch) == 5100);
  do_majinmorph(&ch, revert, 0, 0);
  check_base(&ch);

  init_char(&ch, &specials, CLASS_saiyan);
  GET_RAGE(&ch) = 100;
  transform(&ch, 1, 2, 2, 5, 5, 0, 0, 40, 100000);
  GET_RAGE(&ch) = 0;
  transform(&ch, 2, 3, 3, 10, 10, 0, 0, 50, 450000);
  assert(PLR_FLAGGED(&ch, PLR_trans1) && GET_MAX_HIT(&ch) == 200);
  test_ssj3_drain();
  test_power_and_revert();
  test_status_and_ssj_views();
  test_compact_score_extremes();
  test_other_form_views();
  test_status_mastery();
  test_form_thresholds();
  test_ssj1_death_cancels_buildup();
  test_ssj1_mastery();
  test_higher_ssj_mastery();
  test_ssj4_and_blue();
  test_ssj4_and_blue_time();
  test_god_mastery();
  test_other_stage_mastery_thresholds();
  test_other_form_mastery();
#ifdef CIRCLE_UNIX
  test_other_form_persistence();
#endif
  test_other_form_messages();
  test_ssj1_buildup_messages();
  fclose(logfile);
  return 0;
}

/* macOS, from src/: clang -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. tests/needs_test.c limits.c magic.c -Wl,-dead_strip -o /tmp/needs_test && /tmp/needs_test */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include "comm.h"
#include "handler.h"
#include "spells.h"
#include <assert.h>

void update_needs(struct char_data *ch);
void point_update(void);
void check_idling(struct char_data *ch);
static int hungry, thirsty;
static int idle_test, idle_saved, idle_extracted;
static struct room_data room;
static struct time_info_data player_age = {.year = 30};
struct room_data *world = &room;
struct char_data *character_list;
struct obj_data *object_list;
int idle_rent_time, idle_max_level, idle_void, free_rent;
char buf[MAX_STRING_LENGTH];

int MAX(int a, int b) { return a > b ? a : b; }
int MIN(int a, int b) { return a < b ? a : b; }
int dice(int count, int size) { (void)size; return count; }
struct time_info_data *age(struct char_data *ch) { (void)ch; return &player_age; }
void update_pos(struct char_data *ch) { (void)ch; }
void update_char_objects(struct char_data *ch) { (void)ch; }
void act(const char *text, int hide, struct char_data *ch, struct obj_data *obj,
         const void *vict, int type)
{ (void)text; (void)hide; (void)ch; (void)obj; (void)vict; (void)type; assert(0); }
int damage(struct char_data *ch, struct char_data *victim, int amount, int type)
{ (void)ch; (void)victim; (void)amount; (void)type; assert(0); return 0; }
void stop_fighting(struct char_data *ch) { (void)ch; assert(0); }
void char_from_room(struct char_data *ch) { assert(idle_test); ch->in_room = NOWHERE; }
void char_to_room(struct char_data *ch, room_rnum room_num) { assert(idle_test); ch->in_room = room_num; }
void extract_char(struct char_data *ch) { assert(idle_test && idle_saved && !ch->desc); idle_extracted++; }
void save_char(struct char_data *ch, sh_int room_num)
{ assert(idle_test && ch->desc && room_num == NOWHERE); idle_saved++; }
void Crash_crashsave(struct char_data *ch) { (void)ch; assert(0); }
void Crash_idlesave(struct char_data *ch) { assert(idle_test && idle_saved && !ch->desc); }
void Crash_rentsave(struct char_data *ch, int cost) { (void)ch; (void)cost; assert(0); }
void mudlog(const char *text, int type, long long level, int file)
{ (void)text; (void)type; (void)level; (void)file; assert(idle_test); }
void obj_from_obj(struct obj_data *obj) { (void)obj; assert(0); }
void obj_to_obj(struct obj_data *obj, struct obj_data *to) { (void)obj; (void)to; assert(0); }
void obj_to_room(struct obj_data *obj, room_rnum room_num) { (void)obj; (void)room_num; assert(0); }
void extract_obj(struct obj_data *obj) { (void)obj; assert(0); }
void timer_otrigger(struct obj_data *obj) { (void)obj; assert(0); }
void core_dump_real(const char *file, ush_int line) { (void)file; (void)line; assert(0); }

void send_to_char(const char *msg, struct char_data *ch)
{
  (void)ch;
  if (strstr(msg, "hungry"))
    ++hungry;
  if (strstr(msg, "thirsty"))
    ++thirsty;
}

int main(void)
{
  struct char_data ch = {0}, opponent = {0}, npc = {0};
  struct player_special_data specials = {0};
  int i;

  ch.player_specials = &specials;
  GET_COND(&ch, FULL) = GET_COND(&ch, THIRST) = 24;
  GET_COND(&ch, DRUNK) = 10;
  for (i = 0; i < 239; ++i)
    update_needs(&ch);
  assert(GET_COND(&ch, FULL) == 1 && GET_COND(&ch, THIRST) == 1);
  update_needs(&ch);
  assert(GET_COND(&ch, FULL) == 0 && GET_COND(&ch, THIRST) == 0);
  assert(hungry == 1 && thirsty == 1 && GET_COND(&ch, DRUNK) == 10);
  for (i = 0; i < 20; ++i)
    update_needs(&ch);
  assert(hungry == 1 && thirsty == 1);

  specials.needs_progress = 0;
  GET_COND(&ch, FULL) = GET_COND(&ch, THIRST) = 24;
  FIGHTING(&ch) = &opponent;
  for (i = 0; i < 95; ++i)
    update_needs(&ch);
  assert(GET_COND(&ch, FULL) == 1 && GET_COND(&ch, THIRST) == 1);
  update_needs(&ch);
  assert(GET_COND(&ch, FULL) == 0 && GET_COND(&ch, THIRST) == 0);

  FIGHTING(&ch) = NULL;
  specials.needs_progress = 0;
  GET_COND(&ch, FULL) = -1;
  GET_COND(&ch, THIRST) = 24;
  for (i = 0; i < 96; ++i) {
    specials.needs_activity = 3;
    update_needs(&ch);
  }
  assert(GET_COND(&ch, FULL) == -1 && GET_COND(&ch, THIRST) == 0);
  assert(specials.needs_activity == 0);
  SET_BIT(MOB_FLAGS(&npc), MOB_ISNPC);
  update_needs(&npc);

  FIGHTING(&ch) = NULL;
  GET_POS(&ch) = POS_STANDING;
  GET_LEVEL(&ch) = 1;
  GET_MAX_HIT(&ch) = 100;
  GET_HIT(&ch) = 150;
  GET_MAX_MANA(&ch) = GET_MANA(&ch) = 100;
  GET_MAX_MOVE(&ch) = GET_MOVE(&ch) = 100;
  character_list = &ch;
  point_update();
  assert(GET_HIT(&ch) == 150);
  mag_points(1, &ch, &ch, SPELL_HEAL, 0);
  assert(GET_HIT(&ch) == 150);
  GET_HIT(&ch) = 80;
  point_update();
  assert(GET_HIT(&ch) > 80 && GET_HIT(&ch) <= 100);
  GET_HIT(&ch) = 80;
  mag_points(1, &ch, &ch, SPELL_HEAL, 0);
  assert(GET_HIT(&ch) == 100);
  character_list = NULL;

  {
    struct descriptor_data desc = {0};
    idle_test = 1;
    ch.player.name = "Idle";
    ch.desc = &desc;
    desc.character = &ch;
    ch.in_room = 0;
    GET_WAS_IN(&ch) = 0;
    ch.char_specials.timer = 0;
    idle_void = idle_rent_time = 0;
    check_idling(&ch);
    assert(idle_saved == 1 && idle_extracted == 1);
    assert(desc.character == NULL && STATE(&desc) == CON_DISCONNECT);
  }
  return 0;
}

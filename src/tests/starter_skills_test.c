/* macOS, from src/: clang -Wno-deprecated-declarations -Wno-format -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. tests/starter_skills_test.c db.c -Wl,-dead_strip -o /tmp/starter_skills_test && /tmp/starter_skills_test */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include "db.h"
#include "handler.h"
#include "spells.h"
#include <assert.h>

extern struct player_index_element *player_table;
extern int top_of_p_table;
void init_char(struct char_data *ch);
void char_to_store(struct char_data *ch, struct char_file_u *st);
void store_to_char(struct char_file_u *st, struct char_data *ch);

void basic_mud_log(const char *format, ...) { (void)format; }
int number(int from, int to) { (void)to; return from; }
void set_title(struct char_data *ch, char *title) { (void)ch; (void)title; }
char *str_dup(const char *source)
{
  char *result = malloc(strlen(source) + 1);
  assert(result);
  return strcpy(result, source);
}
void affect_to_char(struct char_data *ch, struct affected_type *af)
{ (void)ch; (void)af; assert(0); }
void affect_remove(struct char_data *ch, struct affected_type *af)
{ (void)ch; (void)af; assert(0); }
void equip_char(struct char_data *ch, struct obj_data *obj, int pos)
{ (void)ch; (void)obj; (void)pos; assert(0); }
struct obj_data *unequip_char(struct char_data *ch, int pos)
{ (void)ch; (void)pos; assert(0); return NULL; }

static void check_starter_skills(struct char_data *ch)
{
  int i;
  for (i = 1; i <= MAX_SKILLS; i++) {
    int expected = (i == SKILL_KNEE || i == SKILL_ELBOW ||
                    i == SKILL_SWEEP) ? 100 : 0;
    assert(GET_SKILL(ch, i) == expected);
  }
}

static void free_loaded_char(struct char_data *ch)
{
  free(ch->player.name);
  free(ch->player.title);
  free(ch->player.description);
  free(ch->player_specials);
}

int main(void)
{
  struct player_index_element table[2] = {{0}};
  int class;

  player_table = table;
  top_of_p_table = 1;
  for (class = 0; class < NUM_CLASSES; class++) {
    struct char_data ch = {0}, loaded = {0};
    struct char_file_u saved = {0};

    ch.player.name = "Starter";
    ch.player.chclass = class;
    init_char(&ch);
    check_starter_skills(&ch);
    ch.player_specials->saved.ssj1_seconds = 1201;
    ch.player_specials->saved.ssj1_milliseconds = 437;
    ch.player_specials->saved.ssj2_seconds = 789;
    ch.player_specials->saved.ssj2_milliseconds = 123;
    ch.player_specials->saved.ssj3_seconds = 2345;
    ch.player_specials->saved.ssj3_milliseconds = 987;
    ch.player_specials->saved.ssj4_time_ms = 1200001;
    ch.player_specials->saved.ssj_blue_time_ms = 86400000;
    char_to_store(&ch, &saved);
    store_to_char(&saved, &loaded);
    check_starter_skills(&loaded);
    assert(loaded.player_specials->saved.ssj1_seconds == 1201);
    assert(loaded.player_specials->saved.ssj1_milliseconds == 437);
    assert(loaded.player_specials->saved.ssj2_seconds == 789);
    assert(loaded.player_specials->saved.ssj2_milliseconds == 123);
    assert(loaded.player_specials->saved.ssj3_seconds == 2345);
    assert(loaded.player_specials->saved.ssj3_milliseconds == 987);
    assert(loaded.player_specials->saved.ssj4_time_ms == 1200001);
    assert(loaded.player_specials->saved.ssj_blue_time_ms == 86400000);
    free(ch.player_specials);
    free_loaded_char(&loaded);
  }

  {
    struct char_file_u saved = {0};
    struct char_data existing = {0};
    strcpy(saved.name, "Existing");
    saved.player_specials_saved.skills[SKILL_KNEE] = 37;
    store_to_char(&saved, &existing);
    assert(GET_SKILL(&existing, SKILL_KNEE) == 37);
    assert(GET_SKILL(&existing, SKILL_ELBOW) == 0);
    assert(GET_SKILL(&existing, SKILL_SWEEP) == 0);
    free_loaded_char(&existing);
  }

  {
    struct char_file_u saved = {0};
    struct char_data loaded = {0};
    strcpy(saved.name, "OverMax");
    saved.points.max_hit = 100;
    saved.points.hit = 150;
    saved.last_logon = time(NULL) - 2 * SECS_PER_REAL_HOUR;
    store_to_char(&saved, &loaded);
    assert(GET_MAX_HIT(&loaded) == 100 && GET_HIT(&loaded) == 150);
    free_loaded_char(&loaded);
    memset(&loaded, 0, sizeof(loaded));
    saved.points.hit = 80;
    store_to_char(&saved, &loaded);
    assert(GET_MAX_HIT(&loaded) == 100 && GET_HIT(&loaded) == 100);
    free_loaded_char(&loaded);
  }

  return 0;
}

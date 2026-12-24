/* macOS, from src/: clang -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. tests/needs_test.c limits.c -Wl,-dead_strip -o /tmp/needs_test && /tmp/needs_test */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include <assert.h>

void update_needs(struct char_data *ch);
static int hungry, thirsty;

int MAX(int a, int b) { return a > b ? a : b; }
int MIN(int a, int b) { return a < b ? a : b; }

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
  return 0;
}

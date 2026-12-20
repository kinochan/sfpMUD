/* macOS, from src/: clang -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. tests/affect_regression_test.c handler.c -Wl,-dead_strip -o /tmp/affect_regression_test && /tmp/affect_regression_test */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include "handler.h"
#include <assert.h>

void basic_mud_log(const char *format, ...) { (void)format; }
void core_dump_real(const char *file, ush_int line) { (void)file; (void)line; abort(); }
int MAX(int a, int b) { return a > b ? a : b; }
int MIN(int a, int b) { return a < b ? a : b; }

int main(void)
{
  struct char_data ch = {0};
  struct affected_type first = {0}, other = {0}, merged = {0};

  ch.real_abils.str = 10;
  ch.aff_abils = ch.real_abils;
  first.type = 1;
  first.location = APPLY_STR;
  first.duration = 4;
  first.modifier = 3;
  affect_to_char(&ch, &first);

  other.type = 2;
  other.location = APPLY_DEX;
  other.duration = 8;
  affect_join(&ch, &other, FALSE, FALSE, FALSE, FALSE);

  merged.type = 1;
  merged.location = APPLY_STR;
  merged.duration = 2;
  merged.modifier = 2;
  affect_join(&ch, &merged, TRUE, FALSE, TRUE, FALSE);
  assert(ch.affected->type == 1 && ch.affected->duration == 6);
  assert(ch.affected->modifier == 5 && GET_STR(&ch) == 15);
  assert(ch.affected->next && ch.affected->next->type == 2);
  assert(ch.affected->next->next == NULL);

  affect_from_char(&ch, 1);
  affect_from_char(&ch, 2);
  assert(ch.affected == NULL && GET_STR(&ch) == 10);
  return 0;
}

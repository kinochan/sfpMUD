/* macOS, from src/: clang -Wno-deprecated-declarations -Wno-format -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. -Dmain=circle_server_main -c comm.c -o /tmp/prompt_comm_test.o && clang -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. tests/prompt_test.c /tmp/prompt_comm_test.o utils.c -Wl,-dead_strip -o /tmp/prompt_test && /tmp/prompt_test */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include <assert.h>
#include <limits.h>

char *make_prompt(struct descriptor_data *d);

static void plain_prompt(char *output, size_t size, struct descriptor_data *desc)
{
  const char *src = make_prompt(desc);
  size_t used = 0;
  while (*src) {
    if (src[0] == '\033' && src[1] == '[') {
      src += 2;
      while (*src && *src != 'm')
        ++src;
      assert(*src == 'm');
      ++src;
    } else {
      assert(used + 1 < size);
      output[used++] = *src++;
    }
  }
  output[used] = '\0';
}

int main(void)
{
  struct descriptor_data desc = {0};
  struct char_data ch = {0};
  struct player_special_data specials = {0};
  char prompt[512];
  char number[COMMA_NUMBER_SIZE];
  char *editing = NULL;

  assert(!strcmp(format_number_with_commas(0, number), "0"));
  assert(!strcmp(format_number_with_commas(999, number), "999"));
  assert(!strcmp(format_number_with_commas(1000, number), "1,000"));
  assert(!strcmp(format_number_with_commas(-1000, number), "-1,000"));
  assert(!strcmp(format_number_with_commas(1000000, number), "1,000,000"));
  assert(!strcmp(format_number_with_commas(LLONG_MAX, number), "9,223,372,036,854,775,807"));
  assert(!strcmp(format_number_with_commas(LLONG_MIN, number), "-9,223,372,036,854,775,808"));

  desc.character = &ch;
  desc.connected = CON_PLAYING;
  ch.player_specials = &specials;
  ch.player.name = "Tester";
  GET_LEVEL(&ch) = 10011;
  GET_STR(&ch) = 15;
  GET_DAMROLL(&ch) = 65;
  GET_HIT(&ch) = 9949945;
  GET_MAX_HIT(&ch) = 10000000;
  GET_MANA(&ch) = 1200606;
  GET_MAX_MANA(&ch) = 2000000;
  GET_MOVE(&ch) = 50000000;
  GET_MAX_MOVE(&ch) = 100000000;
  SET_BIT(PRF_FLAGS(&ch), PRF_DISPHP | PRF_DISPMANA);

  plain_prompt(prompt, sizeof(prompt), &desc);
  assert(!strcmp(prompt, "\r\n[Power Level: 3,004,811,756]\r\n"
                         "[Health: 99%] [KI: 60%] [Stamina: 50%] "));

  REMOVE_BIT(PRF_FLAGS(&ch), PRF_DISPMANA);
  plain_prompt(prompt, sizeof(prompt), &desc);
  assert(!strcmp(prompt, "\r\n[Power Level: 3,004,811,756]\r\n[Health: 99%] "));

  REMOVE_BIT(PRF_FLAGS(&ch), PRF_DISPHP);
  plain_prompt(prompt, sizeof(prompt), &desc);
  assert(!strcmp(prompt, "[Health: 99%] "));

  GET_LEVEL(&ch) = 1;
  GET_HIT(&ch) = INT_MIN;
  GET_MANA(&ch) = INT_MIN;
  GET_MOVE(&ch) = INT_MIN;
  GET_MAX_HIT(&ch) = INT_MAX;
  GET_MAX_MANA(&ch) = INT_MAX;
  GET_MAX_MOVE(&ch) = INT_MAX;
  SET_BIT(PRF_FLAGS(&ch), PRF_DISPHP | PRF_DISPMANA);
  plain_prompt(prompt, sizeof(prompt), &desc);
  assert(strstr(prompt, "[Health: -100%] [KI: -100%] [Stamina: -100%] ") != NULL);

  GET_MAX_HIT(&ch) = GET_MAX_MANA(&ch) = GET_MAX_MOVE(&ch) = 0;
  plain_prompt(prompt, sizeof(prompt), &desc);
  assert(strstr(prompt, "[Health: 0%] [KI: 0%] [Stamina: 0%] ") != NULL);

  desc.str = &editing;
  assert(!strcmp(make_prompt(&desc), "] "));
  desc.str = NULL;
  desc.showstr_count = 2;
  desc.showstr_page = 1;
  assert(strstr(make_prompt(&desc), "page number (1/2)") != NULL);
  return 0;
}

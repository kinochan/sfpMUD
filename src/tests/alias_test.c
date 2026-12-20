/* macOS, from src/: clang -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. tests/alias_test.c alias.c interpreter.c utils.c -Wl,-dead_strip -o /tmp/alias_test && /tmp/alias_test */
#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include "interpreter.h"
#include <assert.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>

char buf[MAX_STRING_LENGTH], arg[MAX_STRING_LENGTH];
FILE *logfile;
static int errors;

void send_to_char(const char *message, struct char_data *ch)
{
  (void)ch;
  if (strstr(message, "could not be") || strstr(message, "cannot be saved"))
    errors++;
}

ACMD(do_alias);
void free_alias(struct alias_data *alias);

static void clear_aliases(struct char_data *ch)
{
  struct alias_data *alias;
  while ((alias = GET_ALIASES(ch)) != NULL) {
    GET_ALIASES(ch) = alias->next;
    free_alias(alias);
  }
}

static void change_alias(struct char_data *ch, const char *text)
{
  char input[MAX_INPUT_LENGTH];
  snprintf(input, sizeof(input), "%s", text);
  do_alias(ch, input, 0, 0);
}

static void expect_file(const char *expected)
{
  char content[1024];
  FILE *file = fopen("plrobjs/K-O/kenshin.alias", "r");
  size_t size;
  assert(file);
  size = fread(content, 1, sizeof(content) - 1, file);
  assert(!ferror(file) && fclose(file) == 0);
  content[size] = '\0';
  assert(strcmp(content, expected) == 0);
}

int main(void)
{
  char directory[] = "/tmp/sfp-alias-test-XXXXXX";
  char original[PATH_MAX];
  struct char_data ch = {0};
  struct player_special_data specials = {0};
  struct rlimit limit;
  pid_t child;
  int status;
  FILE *file;

  logfile = stderr;
  assert(getcwd(original, sizeof(original)) && mkdtemp(directory));
  assert(chdir(directory) == 0);
  assert(mkdir("plrobjs", 0700) == 0 && mkdir("plrobjs/K-O", 0700) == 0);
  ch.player.name = "Kenshin";
  ch.player_specials = &specials;
  read_aliases(&ch);
  assert(!GET_ALIASES(&ch));

  change_alias(&ch, "greet say hello");
  expect_file("5\ngreet\n9\nsay hello\n0\n");
  change_alias(&ch, "greet say hello $1;look");
  change_alias(&ch, "heal cast heal");
  clear_aliases(&ch);
  read_aliases(&ch);
  assert(GET_ALIASES(&ch) && !strcmp(GET_ALIASES(&ch)->alias, "heal"));
  assert(GET_ALIASES(&ch)->next &&
         !strcmp(GET_ALIASES(&ch)->next->replacement, " say hello $1;look"));
  assert(GET_ALIASES(&ch)->next->type == ALIAS_COMPLEX);
  read_aliases(&ch);
  assert(GET_ALIASES(&ch)->next && !GET_ALIASES(&ch)->next->next);

  change_alias(&ch, "heal");
  clear_aliases(&ch);
  read_aliases(&ch);
  assert(GET_ALIASES(&ch) && !strcmp(GET_ALIASES(&ch)->alias, "greet"));
  assert(!GET_ALIASES(&ch)->next);
  change_alias(&ch, "greet");
  clear_aliases(&ch);
  read_aliases(&ch);
  assert(!GET_ALIASES(&ch));
  expect_file("");

  change_alias(&ch, "greet say hello");
  assert(getrlimit(RLIMIT_FSIZE, &limit) == 0);
  child = fork();
  assert(child >= 0);
  if (child == 0) {
    signal(SIGXFSZ, SIG_IGN);
    limit.rlim_cur = 1;
    if (setrlimit(RLIMIT_FSIZE, &limit) != 0)
      _exit(2);
    write_aliases(&ch);
    _exit(errors ? 0 : 1);
  }
  assert(waitpid(child, &status, 0) == child);
  assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
  expect_file("5\ngreet\n9\nsay hello\n0\n");
  clear_aliases(&ch);

  file = fopen("plrobjs/K-O/kenshin.alias", "w");
  assert(file && fputs("5\ngreet\n9\nsay hello\n0\n4\nbad", file) >= 0 &&
         fclose(file) == 0);
  read_aliases(&ch);
  assert(!GET_ALIASES(&ch) && specials.aliases_load_failed && errors > 0);
  change_alias(&ch, "new look");
  expect_file("5\ngreet\n9\nsay hello\n0\n4\nbad");
  clear_aliases(&ch);

  specials.aliases_load_failed = 0;
  file = fopen("plrobjs/K-O/kenshin.alias", "w");
  assert(file && fputs("999999999\nbad\n", file) >= 0 && fclose(file) == 0);
  read_aliases(&ch);
  assert(!GET_ALIASES(&ch) && specials.aliases_load_failed);
  write_aliases(&ch);
  expect_file("999999999\nbad\n");

  delete_aliases("Kenshin");
  assert(access("plrobjs/K-O/kenshin.alias", F_OK) != 0);
  assert(chdir(original) == 0);
  assert(chdir(directory) == 0);
  assert(rmdir("plrobjs/K-O") == 0 && rmdir("plrobjs") == 0);
  assert(chdir(original) == 0 && rmdir(directory) == 0);
  return 0;
}

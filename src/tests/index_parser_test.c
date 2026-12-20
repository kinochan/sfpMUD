/* macOS, from src/: clang -fsanitize=address,undefined -ffunction-sections -fdata-sections -I. tests/index_parser_test.c utils.c -Wl,-dead_strip -o tests/index_parser_test && ./tests/index_parser_test */
#include "../db.c"
#include <assert.h>
#include <sys/wait.h>

FILE *logfile;

static FILE *test_file(const char *text)
{
  FILE *file = tmpfile();
  assert(file != NULL);
  assert(fputs(text, file) >= 0);
  rewind(file);
  return file;
}

static void expect_index_failure(const char *text, size_t entry_size)
{
  pid_t child = fork();
  int status;
  assert(child >= 0);
  if (child == 0) {
    char entry[16];
    FILE *file = test_file(text);
    read_index_entry(file, "test index", entry, entry_size);
    if (strcmp(entry, "$") != 0)
      read_index_entry(file, "test index", entry, entry_size);
    fclose(file);
    _exit(0);
  }
  assert(waitpid(child, &status, 0) == child);
  assert(WIFEXITED(status) && WEXITSTATUS(status) == 1);
}

int main(void)
{
  char entry[32], line[256];
  FILE *file = test_file(" \n\t0.zon  1.zon\n\n  $\n");
  logfile = tmpfile();
  assert(logfile != NULL);

  read_index_entry(file, "test index", entry, sizeof(entry));
  assert(strcmp(entry, "0.zon") == 0);
  read_index_entry(file, "test index", entry, sizeof(entry));
  assert(strcmp(entry, "1.zon") == 0);
  read_index_entry(file, "test index", entry, sizeof(entry));
  assert(strcmp(entry, "$") == 0);
  fclose(file);

  file = test_file("$");
  read_index_entry(file, "test index", entry, sizeof(entry));
  assert(strcmp(entry, "$") == 0);
  fclose(file);

  expect_index_failure("0.zon\n", 16);
  expect_index_failure("filename-too-long\n$", 8);

  file = test_file("* comment\n\nlast line");
  assert(get_line(file, line) == 3 && strcmp(line, "last line") == 0);
  assert(get_line(file, line) == 0);
  fclose(file);

  file = fopen(".", "r");
  assert(file != NULL);
  assert(get_line(file, line) == 0 && ftell(logfile) > 0);
  fclose(file);
  fclose(logfile);
  return 0;
}

/* From src/: cc -ffunction-sections -fdata-sections tests/box_text_test.c class.c -Wl,--gc-sections -o /tmp/box_text_test && /tmp/box_text_test */
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

extern const char *class_menu;

static void check_line(const char *line, size_t length, int ansi)
{
  size_t i = 0, visible = 0;
  char first = '\0', last = '\0';

  while (i < length) {
    if (ansi && line[i] == '\033' && i + 1 < length && line[i + 1] == '[') {
      i += 2;
      while (i < length && line[i] != 'm')
        i++;
      assert(i < length);
      i++;
    } else if (!ansi && line[i] == '&' && i + 2 < length &&
               isdigit((unsigned char)line[i + 1]) &&
               isdigit((unsigned char)line[i + 2])) {
      i += 3;
    } else {
      if (!visible)
        first = line[i];
      last = line[i++];
      visible++;
    }
  }
  assert(visible == 62);
  assert((first == 'o' && last == 'o') || (first == '|' && last == '|'));
  if (first == 'o') {
    const char *prefix = ansi ? "\033[1;37mo\033[1;34m" : "&15o&12";
    const char *suffix = ansi ? "\033[1;37mo\033[0;0m" : "&15o&00";
    size_t prefix_length = strlen(prefix), suffix_length = strlen(suffix);
    assert(length >= prefix_length + suffix_length);
    assert(!strncmp(line, prefix, prefix_length));
    assert(!strncmp(line + length - suffix_length, suffix, suffix_length));
  }
}

int main(int argc, char **argv)
{
  const char *line = class_menu, *end;
  char buffer[512];
  FILE *file;
  int count = 0;

  assert(!strncmp(line, "\r\n", 2));
  line += 2;
  while (*line) {
    end = strstr(line, "\r\n");
    assert(end);
    check_line(line, (size_t)(end - line), 1);
    line = end + 2;
    count++;
  }
  assert(count == 7);
  file = fopen(argc > 1 ? argv[1] : "../lib/text/help/screen", "r");
  assert(file);
  count = 0;
  while (fgets(buffer, sizeof(buffer), file)) {
    size_t length = strcspn(buffer, "\r\n");
    assert(buffer[length] == '\r' || buffer[length] == '\n');
    check_line(buffer, length, 0);
    count++;
  }
  assert(!ferror(file) && fclose(file) == 0 && count > 0);
  return 0;
}

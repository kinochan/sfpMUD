/* ***********************************************************************
*  File: alias.c				A utility to CircleMUD	 *
* Usage: writing/reading player's aliases.				 *
*									 *
* Code done by Jeremy Hess and Chad Thompson				 *
* Modifed by George Greer for inclusion into CircleMUD bpl15.		 *
*									 *
* Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University *
* CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.		 *
*********************************************************************** */

#include "conf.h"
#include "sysdep.h"
#include "structs.h"
#include "utils.h"
#include "interpreter.h"
#include "db.h"
#include "comm.h"

void write_aliases(struct char_data *ch);
void read_aliases(struct char_data *ch);
void delete_aliases(const char *charname);

void write_aliases(struct char_data *ch)
{
  FILE *file;
  char filename[PATH_MAX], temporary[PATH_MAX + 16];
  struct alias_data *alias;
  int fd, error = 0;

  if (ch->player_specials->aliases_load_failed) {
    log("SYSERR: Refusing to overwrite unreadable aliases for %s.", GET_NAME(ch));
    send_to_char("Your aliases could not be loaded; changes cannot be saved. "
                 "Please contact an administrator.\r\n", ch);
    return;
  }
  if (!get_filename(GET_NAME(ch), filename, ALIAS_FILE)) {
    log("SYSERR: Couldn't determine alias filename for %s.", GET_NAME(ch));
    send_to_char("Your aliases could not be saved. Please contact an administrator.\r\n", ch);
    return;
  }
  snprintf(temporary, sizeof(temporary), "%s.tmp.XXXXXX", filename);
  if ((fd = mkstemp(temporary)) < 0) {
    error = errno;
    goto save_error;
  }
  if (!(file = fdopen(fd, "w"))) {
    error = errno;
    close(fd);
    goto remove_temporary;
  }
  for (alias = GET_ALIASES(ch); alias; alias = alias->next) {
    if (!alias->alias || !alias->replacement || !*alias->replacement) {
      error = EINVAL;
      break;
    }
    if (fprintf(file, "%zu\n%s\n%zu\n%s\n%d\n",
                strlen(alias->alias), alias->alias,
                strlen(alias->replacement + 1), alias->replacement + 1,
                alias->type) < 0) {
      error = errno ? errno : EIO;
      break;
    }
  }
  if (fflush(file) == EOF && !error)
    error = errno ? errno : EIO;
  if (fclose(file) == EOF && !error)
    error = errno ? errno : EIO;
  if (!error && rename(temporary, filename) == 0)
    return;
  if (!error)
    error = errno;

remove_temporary:
  if (remove(temporary) < 0 && errno != ENOENT)
    log("SYSERR: Couldn't remove temporary alias file '%s': %s.",
        temporary, strerror(errno));
save_error:
  log("SYSERR: Couldn't save aliases for %s in '%s': %s.",
      GET_NAME(ch), filename, strerror(error));
  send_to_char("Your aliases could not be saved. Please contact an administrator.\r\n", ch);
}

static int read_alias_number(FILE *file, long *number)
{
  char line[64], *end;

  if (!fgets(line, sizeof(line), file))
    return feof(file) && !ferror(file) ? 0 : -1;
  if (!strchr(line, '\n') && !feof(file))
    return -1;
  errno = 0;
  *number = strtol(line, &end, 10);
  if (errno || end == line)
    return -1;
  while (*end && isspace((unsigned char)*end))
    end++;
  return *end ? -1 : 1;
}

static int read_alias_text(FILE *file, char *text, size_t length)
{
  if (fread(text, 1, length, file) != length ||
      memchr(text, '\0', length) || memchr(text, '\n', length) ||
      fgetc(file) != '\n')
    return 0;
  text[length] = '\0';
  return 1;
}

void read_aliases(struct char_data *ch)
{
  FILE *file;
  char filename[PATH_MAX], name[MAX_INPUT_LENGTH], replacement[MAX_INPUT_LENGTH];
  struct alias_data *list = NULL, **tail = &list, *alias;
  long length, type;
  int status;

  if (GET_ALIASES(ch) || ch->player_specials->aliases_load_failed)
    return;
  if (!get_filename(GET_NAME(ch), filename, ALIAS_FILE)) {
    log("SYSERR: Couldn't determine alias filename for %s.", GET_NAME(ch));
    goto load_error;
  }
  if (!(file = fopen(filename, "r"))) {
    if (errno == ENOENT)
      return;
    log("SYSERR: Couldn't open alias file '%s' for %s: %s.",
        filename, GET_NAME(ch), strerror(errno));
    goto load_error;
  }
  while ((status = read_alias_number(file, &length)) == 1) {
    if (length < 1 || length >= (long)sizeof(name) ||
        !read_alias_text(file, name, (size_t)length) ||
        read_alias_number(file, &length) != 1 ||
        length < 0 || length >= (long)sizeof(replacement) - 1)
      goto malformed;
    replacement[0] = ' ';
    if (!read_alias_text(file, replacement + 1, (size_t)length) ||
        read_alias_number(file, &type) != 1 ||
        (type != ALIAS_SIMPLE && type != ALIAS_COMPLEX))
      goto malformed;
    CREATE(alias, struct alias_data, 1);
    alias->alias = str_dup(name);
    alias->replacement = str_dup(replacement);
    alias->type = (int)type;
    *tail = alias;
    tail = &alias->next;
  }
  if (status < 0)
    goto malformed;
  if (fclose(file) == EOF) {
    log("SYSERR: Couldn't finish reading alias file '%s': %s.",
        filename, strerror(errno));
    goto free_list;
  }
  GET_ALIASES(ch) = list;
  return;

malformed:
  log("SYSERR: Invalid or unreadable alias file '%s' for %s.",
      filename, GET_NAME(ch));
  fclose(file);
free_list:
  while (list) {
    alias = list;
    list = list->next;
    free(alias->alias);
    free(alias->replacement);
    free(alias);
  }
load_error:
  ch->player_specials->aliases_load_failed = 1;
  send_to_char("Your aliases could not be loaded. Please contact an administrator.\r\n", ch);
} 

void delete_aliases(const char *charname)
{
  char filename[PATH_MAX];

  if (!get_filename(charname, filename, ALIAS_FILE)) {
    log("SYSERR: Couldn't determine alias filename for %s.", charname);
    return;
  }

  if (remove(filename) < 0 && errno != ENOENT)
    log("SYSERR: deleting alias file %s: %s", filename, strerror(errno));
}


/* ************************************************************************
*   File: transformation.c                              Part of CircleMUD *
*  Usage: Added in for Dragon Ball Transformations                        *
*  (Created by Tuskino)                                                                       *
*  All rights reserved.  See license.doc for complete information.        *
*                                                                         *
*  Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University *
*  CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.               *
*  SFP is based on CircleMUD and this file is to seperate the             *
*  Transformations into a single file to make it easier to modify and add *
************************************************************************ */

#define __TRANSFORMATION_C__

#include "conf.h"
#include "sysdep.h"

#include "structs.h"
#include "utils.h"
#include "comm.h"
#include "interpreter.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "screen.h"
#include "house.h"
#include "dg_scripts.h"
#include "transformation.h"
#include <limits.h>

// Function declarations
ACMD(do_ssj);
ACMD(do_mystic);
ACMD(do_boost);
ACMD(do_snamek);
ACMD(do_janemba);
ACMD(do_transform);
ACMD(do_upgrade);
ACMD(do_perfection);
ACMD(do_majinmorph);

int has_any_transformation_flag(struct char_data *ch);
int transformation_requirements_met(struct char_data *ch, int target_flag);

extern struct descriptor_data *descriptor_list;
extern struct room_data *world;

int MAX_HIT = 0, MAX_MANA = 0, HITROLL = 0, DAMROLL = 0, DEX = 0, STR = 0, RAGE = 0;

struct transformation_revert_stats {
  int flag;
  int max_hit;
  int max_mana;
  int hitroll;
  int damroll;
  int dex;
  int str;
  int rage;
};

static void revert_form_stats(struct char_data *ch,
                              const struct transformation_revert_stats *from,
                              const struct transformation_revert_stats *to,
                              int multiplicative)
{
  int to_max_hit = to ? to->max_hit : (multiplicative ? 1 : 0);
  int to_max_mana = to ? to->max_mana : (multiplicative ? 1 : 0);

  if (multiplicative) {
    GET_MAX_HIT(ch) = GET_MAX_HIT(ch) / from->max_hit * to_max_hit;
    GET_MAX_MANA(ch) = GET_MAX_MANA(ch) / from->max_mana * to_max_mana;
  } else {
    GET_MAX_HIT(ch) += to_max_hit - from->max_hit;
    GET_MAX_MANA(ch) += to_max_mana - from->max_mana;
  }
  GET_HITROLL(ch) += (to ? to->hitroll : 0) - from->hitroll;
  GET_DAMROLL(ch) += (to ? to->damroll : 0) - from->damroll;
  GET_DEX(ch) += (to ? to->dex : 0) - from->dex;
  GET_STR(ch) += (to ? to->str : 0) - from->str;
  GET_RAGE(ch) += (to ? to->rage : 0) - from->rage;
  REMOVE_BIT(PLR_FLAGS(ch), from->flag);
  if (to)
    SET_BIT(PLR_FLAGS(ch), to->flag);
}

static void send_form_revert_message(struct char_data *ch,
                                     const struct transformation_revert_stats *to)
{
  if (to) {
    act("&15You revert to your previous form.&00", FALSE, ch, 0, 0, TO_CHAR);
    act("&09$n reverts to $s previous form.&00", TRUE, ch, 0, 0, TO_ROOM);
  } else {
    act("&15You return to your base form.&00", FALSE, ch, 0, 0, TO_CHAR);
    act("&09$n returns to $s base form.&00", TRUE, ch, 0, 0, TO_ROOM);
  }
}

// SSJ Transformations
struct transformation_attributes ssj1_attributes = {
  .flag = PLR_trans1,
  .max_hit = 2,
  .max_mana = 2,
  .hitroll = 5,
  .damroll = 5,
  .dex = 0,
  .str = 0,
  .rage = 0,
};
struct transformation_attributes ssj2_attributes = {
  .flag = PLR_trans2,
  .max_hit = 3,
  .max_mana = 3,
  .hitroll = 10,
  .damroll = 10,
  .dex = 0,
  .str = 0,
  .rage = 0,
};
struct transformation_attributes ssj3_attributes = {
  .flag = PLR_trans3,
  .max_hit = 2,
  .max_mana = 2,
  .hitroll = 15,
  .damroll = 15,
  .dex = 0,
  .str = 0,
  .rage = 0,
};
struct transformation_attributes ssj4_attributes = {
  .flag = PLR_trans4,
  .max_hit = 16,
  .max_mana = 16,
  .hitroll = 50,
  .damroll = 50,
  .dex = 0,
  .str = 0,
  .rage = 0,
};
struct transformation_attributes ssjgod_attributes = {
  .flag = PLR_ssjg,
  .max_hit = 2,
  .max_mana = 2,
  .hitroll = 20,
  .damroll = 20,
  .dex = 0,
  .str = 0,
  .rage = 0,
};
struct transformation_attributes ssjBlue_attributes = {
  .flag = PLR_ssjBlue,
  .max_hit = 4,
  .max_mana = 4,
  .hitroll = 25,
  .damroll = 25,
  .dex = 0,
  .str = 0,
  .rage = 0,
};
 struct transformation_attributes *get_transformation_attributes(struct char_data *ch) {
  int flag = has_any_transformation_flag(ch);
  if (flag == 0) {
    return NULL;
  }
  switch (flag) {
    case PLR_trans1:
      return &ssj1_attributes;
    case PLR_trans2:
      return &ssj2_attributes;
    case PLR_trans3:
      return &ssj3_attributes;
    case PLR_trans4:
      return &ssj4_attributes;
    case PLR_ssjg:
      return &ssjgod_attributes;
    case PLR_ssjBlue:
      return &ssjBlue_attributes;
    default:
      return NULL;
  }
}
// Human - Boost Attributes
struct human_transformation_attributes boost1_attributes = {
	.flag = PLR_trans1,
	.max_hit = 2,
	.max_mana = 2,
	.hitroll = 2,
	.damroll = 5,
};
struct human_transformation_attributes boost2_attributes = {
	.flag = PLR_trans2,
	.max_hit = 3,
	.max_mana = 3,
	.hitroll = 2,
	.damroll = 10,
};
struct human_transformation_attributes boost3_attributes = {
	.flag = PLR_trans3,
	.max_hit = 4,
	.max_mana = 4,
	.hitroll = 2,
	.damroll = 15,
};
struct human_transformation_attributes boost4_attributes = {
	.flag = PLR_trans4,
	.max_hit = 4,
	.max_mana = 4,
	.hitroll = 2,
	.damroll = 20,
};
 struct human_transformation_attributes *get_human_transformation_attributes(struct char_data *ch) {
  int flag = has_any_transformation_flag(ch);
  if (flag == 0) {
    return NULL;
  }
  switch (flag) {
    case PLR_trans1:
      return &boost1_attributes;
    case PLR_trans2:
      return &boost2_attributes;
    case PLR_trans3:
      return &boost3_attributes;
    case PLR_trans4:
      return &boost4_attributes;
    default:
      return NULL;
  }
}
// Super Namek Transformaton Attributes
struct namek_transformation_attributes snamek1_attributes = {
	.flag = PLR_trans1,
	.max_hit = 2,
	.max_mana = 2,
	.hitroll = 2,
	.damroll = 5,
	.dex = 2,
};
struct namek_transformation_attributes snamek2_attributes = {
	.flag = PLR_trans2,
	.max_hit = 3,
	.max_mana = 3,
	.hitroll = 2,
	.damroll = 10,
	.dex = 2,
};
struct namek_transformation_attributes snamek3_attributes = {
	.flag = PLR_trans3,
	.max_hit = 4,
	.max_mana = 4,
	.hitroll = 2,
	.damroll = 15,
	.dex = 2,
};
struct namek_transformation_attributes snamek4_attributes = {
	.flag = PLR_trans4,
	.max_hit = 4,
	.max_mana = 4,
	.hitroll = 2,
	.damroll = 20,
	.dex = 2,
};
 struct namek_transformation_attributes *get_namek_transformations_attributes(struct char_data *ch) {
	 int flag = has_any_transformation_flag(ch);
	 if (flag == 0) {
		 return NULL;
	 }
	 switch (flag) {
		 case PLR_trans1:
		 return &snamek1_attributes;
		 case PLR_trans2:
		 return &snamek2_attributes;
		 case PLR_trans3:
		 return &snamek3_attributes;
		 case PLR_trans4:
		 return &snamek4_attributes;
		 default:
		 return NULL;
	 }
 }
// Janemba Transformaton Attributes
struct janemba_transformation_attributes janemba1_attributes = {
	.flag = PLR_trans1,
	.max_hit = 5000,
	.max_mana = 5000,
	.hitroll = 2,
	.damroll = 5,
	.dex = 2,
};
struct janemba_transformation_attributes janemba2_attributes = {
	.flag = PLR_trans2,
	.max_hit = 15000,
	.max_mana = 15000,
	.hitroll = 2,
	.damroll = 10,
	.dex = 2,
};
struct janemba_transformation_attributes janemba3_attributes = {
	.flag = PLR_trans3,
	.max_hit = 35000,
	.max_mana = 35000,
	.hitroll = 2,
	.damroll = 15,
	.dex = 2,
};
struct janemba_transformation_attributes janemba4_attributes = {
	.flag = PLR_trans4,
	.max_hit = 80000,
	.max_mana = 80000,
	.hitroll = 2,
	.damroll = 20,
	.dex = 2,
};
 struct janemba_transformation_attributes *get_janemba_transformations_attributes(struct char_data *ch) {
	 int flag = has_any_transformation_flag(ch);
	 if (flag == 0) {
		 return NULL;
	 }
	 switch (flag) {
		 case PLR_trans1:
		 return &janemba1_attributes;
		 case PLR_trans2:
		 return &janemba2_attributes;
		 case PLR_trans3:
		 return &janemba3_attributes;
		 case PLR_trans4:
		 return &janemba4_attributes;
		 default:
		 return NULL;
	 }
 }
// Icer Transformaton Attributes
struct icer_transformation_attributes icer1_attributes = {
	.flag = PLR_trans1,
	.max_hit = 2,
	.max_mana = 2,
	.hitroll = 2,
	.damroll = 5,
};
struct icer_transformation_attributes icer2_attributes = {
	.flag = PLR_trans2,
	.max_hit = 3,
	.max_mana = 3,
	.hitroll = 2,
	.damroll = 10,
};
struct icer_transformation_attributes icer3_attributes = {
	.flag = PLR_trans3,
	.max_hit = 4,
	.max_mana = 4,
	.hitroll = 2,
	.damroll = 15,
};
struct icer_transformation_attributes icer4_attributes = {
	.flag = PLR_trans4,
	.max_hit = 4,
	.max_mana = 4,
	.hitroll = 2,
	.damroll = 20,
};
struct icer_transformation_attributes icer5_attributes = {
	.flag = PLR_trans5,
	.max_hit = 8,
	.max_mana = 8,
	.hitroll = 2,
	.damroll = 20,
};
 struct icer_transformation_attributes *get_icer_transformations_attributes(struct char_data *ch) {
	 int flag = has_any_transformation_flag(ch);
	 if (flag == 0) {
		 return NULL;
	 }
	 switch (flag) {
		 case PLR_trans1:
		 return &icer1_attributes;
		 case PLR_trans2:
		 return &icer2_attributes;
		 case PLR_trans3:
		 return &icer3_attributes;
		 case PLR_trans4:
		 return &icer4_attributes;
         case PLR_trans5:
         return &icer5_attributes;
		 default:
		 return NULL;
	 }
 }
// Flag Handlers
int get_transformed(struct char_data *ch) {
    if (PLR_FLAGGED(ch, PLR_ssjBlue))
		return PLR_ssjBlue;
	else if (PLR_FLAGGED(ch, PLR_ssjg))
		return PLR_ssjg;
	else if (PLR_FLAGGED(ch, PLR_trans6))
        	return PLR_trans6;
	else if (PLR_FLAGGED(ch, PLR_trans5))
	        return PLR_trans5;
	else if (PLR_FLAGGED(ch, PLR_trans4))
        	return PLR_trans4;
	else if (PLR_FLAGGED(ch, PLR_trans3))
	        return PLR_trans3;
	else if (PLR_FLAGGED(ch, PLR_trans2))
        	return PLR_trans2;
	else if (PLR_FLAGGED(ch, PLR_trans1))
	        return PLR_trans1;
	else
        	return 0;
}
int has_any_transformation_flag(struct char_data *ch) {
  int flags[] = {PLR_trans1, PLR_trans2, PLR_trans3, PLR_trans4, PLR_trans5, PLR_trans6, PLR_ssjg, PLR_ssjBlue};
  int num_flags = sizeof(flags) / sizeof(flags[0]);

  for (int i = 0; i < num_flags; i++) {
    if (PLR_FLAGGED(ch, flags[i])) {
      return flags[i];
    }
  }

  return 0;
}
int transformation_requirements_met(struct char_data *ch, int target_flag) {
  // Here, you can add your transformation requirements
if (target_flag == PLR_trans2 && !PLR_FLAGGED(ch, PLR_trans1)) {
    return 0;
  }
if (target_flag == PLR_trans3 && !PLR_FLAGGED(ch, PLR_trans2)) {
	return 0;
}
if (target_flag == PLR_trans4 && !PLR_FLAGGED(ch, PLR_trans3)) {
	return 0;
}
if (target_flag == PLR_trans5 && !PLR_FLAGGED(ch, PLR_trans4)) {
	return 0;
}
if (target_flag == PLR_trans6 && !PLR_FLAGGED(ch, PLR_trans5)) {
	return 0;
}
if (target_flag == PLR_ssjg && !PLR_FLAGGED(ch, PLR_trans3)) {
    return 0;
}
if (target_flag == PLR_ssjBlue && !PLR_FLAGGED(ch, PLR_ssjg)) {
    return 0;
}
  // If no requirements or all requirements met, return 1
  return 1;
}
int GET_TRANSFORMATION_FLAGS(struct char_data *ch) {
    if (!IS_NPC(ch) && ch->transformed != TRANSFORMED_NONE) {
        return ch->transformed;
    }
    return TRANSFORMED_NONE;
}
void remove_transformation(struct char_data *ch) {
    // Set the transformation flag to none
    ch->transformed = TRANSFORMED_NONE;

    // Reset the character's attributes to their original values
    // You should replace the following lines with the actual code to reset the attributes

	
    // You can add any other necessary code here to remove the transformation effects
}
const char *get_transformation_info(struct char_data *ch) {
    int transformed_flag = get_transformed(ch);
    static char buf[MAX_STRING_LENGTH];

    if (transformed_flag != 0) {
        snprintf(buf, sizeof(buf), "&11Current Transformation: %s&00\r\n",
                 class_transformation_name(transformed_flag, GET_CLASS(ch)));
    } else {
        snprintf(buf, sizeof(buf), "&11You are not transformed.&00\r\n");
    }

    return buf;
}
// Begin Transformations
// SSJ Transformation
static int ssj3_drain(int maximum, int percent)
{
  int amount = maximum > 0 ? (int)((long long)maximum * percent / 100) : 0;
  return amount > 0 ? amount : 1;
}

static int ssj_form_maximum(struct char_data *ch, int maximum, int old_multiplier,
                            int new_multiplier, const char *stat)
{
  long long value = (long long)(maximum / old_multiplier) * new_multiplier;

  if (value > INT_MAX) {
    log("SYSERR: SSJ maximum %s exceeds INT_MAX for %s.", stat, GET_NAME(ch));
    send_to_char("Your SSJ maximum stat was capped; please contact an administrator.\r\n", ch);
    return INT_MAX;
  }
  return (int)value;
}

static int scale_ssj_resource(struct char_data *ch, int value, int old_max,
                              int new_max, const char *stat)
{
  long long scaled;

  if (old_max <= 0 || new_max < 0) {
    log("SYSERR: Invalid SSJ %s maximum for %s (%d -> %d).",
        stat, GET_NAME(ch), old_max, new_max);
    send_to_char("Unable to scale a transformation stat; please contact an administrator.\r\n", ch);
    return value;
  }
  scaled = (long long)value * new_max / old_max;
  if (scaled > INT_MAX || scaled < INT_MIN) {
    log("SYSERR: SSJ %s exceeds its storage limit for %s.", stat, GET_NAME(ch));
    send_to_char("A transformation stat was capped; please contact an administrator.\r\n", ch);
    return scaled > INT_MAX ? INT_MAX : INT_MIN;
  }
  return (int)scaled;
}

static void downgrade_ssj(struct char_data *ch,
                          const struct transformation_attributes *from,
                          const struct transformation_attributes *to)
{
  int to_max_hit = to ? to->max_hit : 1;
  int to_max_mana = to ? to->max_mana : 1;
  int old_max_mana = GET_MAX_MANA(ch);

  sync_ssj_time(ch);
  GET_MAX_HIT(ch) = ssj_form_maximum(ch, GET_MAX_HIT(ch), from->max_hit, to_max_hit, "hit");
  GET_MAX_MANA(ch) = ssj_form_maximum(ch, GET_MAX_MANA(ch), from->max_mana, to_max_mana, "mana");
  GET_MANA(ch) = scale_ssj_resource(ch, GET_MANA(ch), old_max_mana, GET_MAX_MANA(ch), "ki");
  GET_HITROLL(ch) += (to ? to->hitroll : 0) - from->hitroll;
  GET_DAMROLL(ch) += (to ? to->damroll : 0) - from->damroll;
  GET_DEX(ch) += (to ? to->dex : 0) - from->dex;
  GET_STR(ch) += (to ? to->str : 0) - from->str;
  GET_RAGE(ch) += (to ? to->rage : 0) - from->rage;
  REMOVE_BIT(PLR_FLAGS(ch), from->flag);
  if (to)
    SET_BIT(PLR_FLAGS(ch), to->flag);
  sync_ssj_time(ch);
}

static void ssj3_exhausted(struct char_data *ch)
{
  downgrade_ssj(ch, &ssj3_attributes, &ssj2_attributes);
  send_to_char("&15You can no longer maintain Super Saiya-jin 3 and drop to Super Saiya-jin 2!&00\r\n", ch);
  act("&15$n can no longer maintain Super Saiya-jin 3 and drops to Super Saiya-jin 2!&00",
      TRUE, ch, 0, 0, TO_ROOM);
}

void perform_ssj3_tick(void) {
  struct char_data *ch;

  for (ch = character_list; ch; ch = ch->next) {
    int percent, move_drain;

    if ((!IS_saiyan(ch) && !IS_HALF_BREED(ch)) || get_transformed(ch) != PLR_trans3)
      continue;

    percent = GET_LEVEL(ch) < 1000 ? 5 : GET_LEVEL(ch) < 10000 ? 3 : 1;
    move_drain = ssj3_drain(GET_MAX_MOVE(ch), percent);
    GET_MOVE(ch) = GET_MOVE(ch) <= move_drain ? 0 : GET_MOVE(ch) - move_drain;

    if (GET_MOVE(ch) == 0)
      ssj3_exhausted(ch);
  }
}
//------------------   Super Saiyan Transfomrations 
#define SSJ4_REQUIRED_POWER 50000000
#define SSJ_BLUE_MASTERY_MS (24L * 60 * 60 * 1000)
#define SSJ_BLUE_BASE_POWER 46500000
#define FORM_PENDING 7
#define FORM_STAGE_MASTERY_MS (20LL * 60 * 1000)
#define FORM_SLOTS 35
/* Mystic has only one stage; reserve its unused second slot for SSJ God. */
#define SSJ_GOD_MASTERY_INDEX 31

enum form_family {
  FORM_BOOST = 1, FORM_NAMEK, FORM_DEMON, FORM_ICER,
  FORM_BIODROID, FORM_MAJIN, FORM_MYSTIC
};

static int form_index(int family, int stage)
{
  if (family < FORM_BOOST || family > FORM_MYSTIC || stage < 1 || stage > 5)
    return -1;
  return (family - 1) * 5 + stage - 1;
}

static long long ssj_mastery_threshold_ms(int level)
{
  static const int minutes[] = {0, 20, 40, 60, 60, 80};
  return (long long)minutes[level] * 60 * 1000;
}

static long long form_mastery_threshold_ms(int stage)
{
  return stage * FORM_STAGE_MASTERY_MS;
}

static int form_mastery_filename(const char *name, long id, char *filename, size_t size)
{
  char base[MAX_STRING_LENGTH];
  int length;

  if (!get_filename(name, base, MASTERY_FILE))
    return FALSE;
  length = snprintf(filename, size, "%s.%ld", base, id);
  return length >= 0 && (size_t)length < size;
}

static int load_form_mastery(struct char_data *ch)
{
  struct player_special_data *specials = ch->player_specials;
  char filename[MAX_STRING_LENGTH], extra;
  long id;
  int family, class_id, i;
  long long values[FORM_SLOTS];
  FILE *file;

  if (specials->form_mastery_state)
    return specials->form_mastery_state > 0;
  if (!form_mastery_filename(GET_NAME(ch), GET_IDNUM(ch), filename, sizeof(filename))) {
    log("SYSERR: Cannot determine transformation mastery filename for %s.", GET_NAME(ch));
    goto error;
  }
  file = fopen(filename, "r");
  if (!file) {
    if (errno == ENOENT) {
      specials->form_mastery_state = 1;
      return TRUE;
    }
    log("SYSERR: Cannot open transformation mastery file '%s': %s.", filename, strerror(errno));
    goto error;
  }
  if (fscanf(file, "FORM1 %ld %d %d", &id, &family, &class_id) != 3 ||
      id != GET_IDNUM(ch) || family < 0 || family > FORM_MAJIN ||
      class_id < 0 || class_id >= NUM_CLASSES)
    goto malformed;
  for (i = 0; i < FORM_SLOTS; i++)
    if (fscanf(file, "%lld", &values[i]) != 1 || values[i] < 0)
      goto malformed;
  if (fscanf(file, " %c", &extra) != EOF || ferror(file))
    goto malformed;
  if (fclose(file) == EOF) {
    log("SYSERR: Cannot close transformation mastery file '%s': %s.", filename, strerror(errno));
    goto error;
  }
  memcpy(specials->form_mastery_ms, values, sizeof(values));
  specials->form_active_family = family;
  specials->form_active_class = class_id;
  specials->form_mastery_state = 1;
  return TRUE;

malformed:
  log("SYSERR: Invalid transformation mastery file '%s' for %s.", filename, GET_NAME(ch));
  fclose(file);
error:
  specials->form_mastery_state = -1;
  send_to_char("Your transformation mastery could not be loaded; please contact an administrator.\r\n", ch);
  return FALSE;
}

void save_form_mastery(struct char_data *ch)
{
  struct player_special_data *specials;
  char filename[MAX_STRING_LENGTH], temporary[MAX_STRING_LENGTH + 16];
  FILE *file;
  int fd, i, error = 0;

  if (!ch || IS_NPC(ch) || !ch->player_specials)
    return;
  specials = ch->player_specials;
  if (specials->form_mastery_state != 1 || !specials->form_mastery_dirty)
    return;
  if (!form_mastery_filename(GET_NAME(ch), GET_IDNUM(ch), filename, sizeof(filename))) {
    log("SYSERR: Cannot determine transformation mastery filename for %s.", GET_NAME(ch));
    send_to_char("Your transformation mastery could not be saved; please contact an administrator.\r\n", ch);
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
  if (fprintf(file, "FORM1 %ld %d %d\n", GET_IDNUM(ch),
              specials->form_active_family, specials->form_active_class) < 0)
    error = errno ? errno : EIO;
  for (i = 0; i < FORM_SLOTS && !error; i++)
    if (fprintf(file, "%lld\n", specials->form_mastery_ms[i]) < 0)
      error = errno ? errno : EIO;
  if (fflush(file) == EOF && !error)
    error = errno ? errno : EIO;
  if (fclose(file) == EOF && !error)
    error = errno ? errno : EIO;
  if (!error && rename(temporary, filename) == 0) {
    specials->form_mastery_dirty = 0;
    return;
  }
  if (!error)
    error = errno;
remove_temporary:
  if (remove(temporary) < 0 && errno != ENOENT)
    log("SYSERR: Cannot remove temporary mastery file '%s': %s.", temporary, strerror(errno));
save_error:
  log("SYSERR: Cannot save transformation mastery for %s in '%s': %s.",
      GET_NAME(ch), filename, strerror(error));
  send_to_char("Your transformation mastery could not be saved; please contact an administrator.\r\n", ch);
}

void delete_form_mastery(const char *name, long id)
{
  char filename[MAX_STRING_LENGTH];

  if (!form_mastery_filename(name, id, filename, sizeof(filename))) {
    log("SYSERR: Cannot determine transformation mastery filename for %s.", name);
    return;
  }
  if (remove(filename) < 0 && errno != ENOENT)
    log("SYSERR: Cannot delete transformation mastery file '%s': %s.", filename, strerror(errno));
}

static int default_form_family(struct char_data *ch)
{
  if (IS_Namek(ch)) return FORM_NAMEK;
  if (IS_icer(ch)) return FORM_ICER;
  if (IS_BIODROID(ch)) return FORM_BIODROID;
  if (IS_MAJIN(ch)) return FORM_MAJIN;
  if (IS_demon(ch) || IS_saiyan(ch) || IS_HALF_BREED(ch) || IS_ANDROID(ch))
    return 0;
  return FORM_BOOST;
}

static int active_form_stage(struct char_data *ch)
{
  switch (get_transformed(ch)) {
    case PLR_trans1: return 1;
    case PLR_trans2: return 2;
    case PLR_trans3: return 3;
    case PLR_trans4: return 4;
    case PLR_trans5: return 5;
    default: return 0;
  }
}

static void add_form_time(struct player_special_data *specials, int index, long long elapsed)
{
  long long *time = &specials->form_mastery_ms[index - 1];
  *time = elapsed >= LLONG_MAX - *time ? LLONG_MAX : *time + elapsed;
  specials->form_mastery_dirty = 1;
}

static void update_form_time(struct char_data *ch, long long now_ms)
{
  struct player_special_data *specials = ch->player_specials;
  int stage, family, index = 0, mystic;
  long long elapsed;

  if (!ch->desc) {
    specials->form_last_update_ms = 0;
    specials->form_tracked_index = 0;
    specials->form_tracked_mystic = 0;
    return;
  }
  if (!now_ms)
    return;
  stage = active_form_stage(ch);
  mystic = PRF_FLAGGED(ch, PRF_MYSTIC);
  if (!specials->form_mastery_state && !mystic &&
      (!stage || IS_saiyan(ch) || IS_HALF_BREED(ch) || IS_ANDROID(ch)))
    return;
  if (!load_form_mastery(ch))
    return;
  if (specials->form_last_update_ms && now_ms > specials->form_last_update_ms) {
    elapsed = now_ms - specials->form_last_update_ms;
    if (specials->form_tracked_index)
      add_form_time(specials, specials->form_tracked_index, elapsed);
    if (specials->form_tracked_mystic)
      add_form_time(specials, form_index(FORM_MYSTIC, 1) + 1, elapsed);
  }
  family = specials->form_active_class == GET_CLASS(ch) ? specials->form_active_family : 0;
  if (!family)
    family = default_form_family(ch);
  if (stage && family && !IS_saiyan(ch) && !IS_HALF_BREED(ch) && !IS_ANDROID(ch))
    index = form_index(family, stage) + 1;
  specials->form_tracked_index = index;
  specials->form_tracked_mystic = mystic;
  specials->form_last_update_ms = (index || mystic) ? now_ms : 0;
}

static long long ssj_now_ms(void)
{
  struct timespec now;

  if (timespec_get(&now, TIME_UTC) != TIME_UTC) {
    log("SYSERR: Unable to read the clock for SSJ time tracking.");
    return 0;
  }
  return (long long)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

static int ssj_time_fields(struct player_special_data *specials, int level,
                           int **seconds, int **milliseconds)
{
  switch (level) {
    case 1:
      *seconds = &specials->saved.ssj1_seconds;
      *milliseconds = &specials->saved.ssj1_milliseconds;
      break;
    case 2:
      *seconds = &specials->saved.ssj2_seconds;
      *milliseconds = &specials->saved.ssj2_milliseconds;
      break;
    case 3:
      *seconds = &specials->saved.ssj3_seconds;
      *milliseconds = &specials->saved.ssj3_milliseconds;
      break;
    default:
      log("SYSERR: Invalid SSJ time tracking level %d.", level);
      return FALSE;
  }
  return TRUE;
}

void update_ssj_time(struct char_data *ch, long long now_ms)
{
  int level = 0, *seconds, *milliseconds;
  struct player_special_data *specials;
  long long elapsed, total_ms;

  if (!ch || IS_NPC(ch) || !ch->player_specials)
    return;

  update_form_time(ch, now_ms);
  specials = ch->player_specials;
  if (!ch->desc || !(IS_saiyan(ch) || IS_HALF_BREED(ch))) {
    specials->ssj_last_update_ms = 0;
    specials->ssj_tracked_level = 0;
    return;
  }

  if (!now_ms)
    return;

  switch (get_transformed(ch)) {
    case PLR_trans1: level = 1; break;
    case PLR_trans2: level = 2; break;
    case PLR_trans3: level = 3; break;
    case PLR_trans4: level = 4; break;
    case PLR_ssjg: if (IS_saiyan(ch)) level = 5; break;
    case PLR_ssjBlue: level = 6; break;
  }
  if (specials->ssj_tracked_level && specials->ssj_last_update_ms &&
      now_ms > specials->ssj_last_update_ms) {
    elapsed = now_ms - specials->ssj_last_update_ms;
    if (specials->ssj_tracked_level == 4 || specials->ssj_tracked_level == 6) {
      long *time_ms = specials->ssj_tracked_level == 4 ?
          &specials->saved.ssj4_time_ms : &specials->saved.ssj_blue_time_ms;
      if (*time_ms < 0) {
        log("SYSERR: Invalid SSJ time for %s.", GET_NAME(ch));
        *time_ms = 0;
      }
      if (elapsed >= (long long)LONG_MAX - *time_ms)
        *time_ms = LONG_MAX;
      else
        *time_ms += (long)elapsed;
    } else if (specials->ssj_tracked_level == 5) {
      if (load_form_mastery(ch))
        add_form_time(specials, SSJ_GOD_MASTERY_INDEX + 1, elapsed);
    } else {
      if (!ssj_time_fields(specials, specials->ssj_tracked_level, &seconds, &milliseconds)) {
        specials->ssj_tracked_level = 0;
        specials->ssj_last_update_ms = 0;
        return;
      }
      if (*seconds < 0 || *milliseconds < 0 || *milliseconds >= 1000) {
        log("SYSERR: Invalid SSJ%d time for %s.", specials->ssj_tracked_level, GET_NAME(ch));
        *seconds = 0;
        *milliseconds = 0;
      }
      total_ms = (long long)*seconds * 1000 + *milliseconds;
      if (elapsed >= (long long)INT_MAX * 1000 - total_ms) {
        *seconds = INT_MAX;
        *milliseconds = 0;
      } else {
        total_ms += elapsed;
        *seconds = (int)(total_ms / 1000);
        *milliseconds = (int)(total_ms % 1000);
      }
    }
  }
  specials->ssj_tracked_level = level;
  specials->ssj_last_update_ms = level ? now_ms : 0;
}

void sync_ssj_time(struct char_data *ch)
{
  update_ssj_time(ch, ssj_now_ms());
}

static int mastery_status_line(char *output, size_t size, size_t *used,
                               const char *name, long long milliseconds,
                               long long threshold, int inclusive)
{
  long long seconds;

  if (milliseconds < 0) {
    log("SYSERR: Invalid transformation mastery time for %s.", name);
    return info_box_line(output, size, used, "&12%-19s &09Unavailable&00", name);
  }
  if (milliseconds > threshold || (inclusive && milliseconds == threshold))
    return info_box_line(output, size, used, "&12%-19s &10%s&00", name,
                         inclusive ? "24 hours reached" : "Mastered");
  seconds = milliseconds / 1000;
  if (inclusive)
    return info_box_line(output, size, used, "&12%-19s &15%02lld:%02lld:%02lld / 24:00:00&00",
                         name, seconds / 3600, seconds / 60 % 60, seconds % 60);
  return info_box_line(output, size, used, "&12%-19s &15%02lld:%02lld / >%02lld:%02lld&00",
                       name, seconds / 60, seconds % 60,
                       threshold / 60000, threshold / 1000 % 60);
}

int append_transformation_mastery(struct char_data *ch, char *output,
                                  size_t size, size_t *used)
{
  static const char *const names[][5] = {
    {NULL},
    {"Boost Powerup", "Boost Super", "Boost Ultimate", "Boost Final", NULL},
    {"Namek First", "Namek Second", "Namek Third", "Namek Ultimate", NULL},
    {"Janemba First", "Janemba Second", "Janemba Third", "Janemba Fourth", NULL},
    {"Icer First", "Icer Second", "Icer Third", "Icer Fourth", "Icer Gold"},
    {"Bio Hatch", "Bio Imperfect", "Bio Perfect", "Bio Super", NULL},
    {"Majin Good", "Majin Evil", "Majin Super", "Majin Panks", NULL}
  };
  struct player_special_data *specials = ch->player_specials;
  int ok = TRUE, family = 0, stage;
  int has_mystic = IS_Human(ch) || IS_Namek(ch) || IS_HALF_BREED(ch);

  if (!specials) {
    log("SYSERR: Missing transformation mastery data for %s.", GET_NAME(ch));
    return FALSE;
  }
  sync_ssj_time(ch);
  ok &= info_box_line(output, size, used, "&14TRANSFORMATION MASTERY&00");
  if (IS_saiyan(ch) || IS_HALF_BREED(ch)) {
    ok &= mastery_status_line(output, size, used, "SSJ 1",
                              (long long)specials->saved.ssj1_seconds * 1000 +
                              specials->saved.ssj1_milliseconds, ssj_mastery_threshold_ms(1), FALSE);
    ok &= mastery_status_line(output, size, used, "SSJ 2",
                              (long long)specials->saved.ssj2_seconds * 1000 +
                              specials->saved.ssj2_milliseconds, ssj_mastery_threshold_ms(2), FALSE);
    ok &= mastery_status_line(output, size, used, "SSJ 3",
                              (long long)specials->saved.ssj3_seconds * 1000 +
                              specials->saved.ssj3_milliseconds, ssj_mastery_threshold_ms(3), FALSE);
    if (IS_saiyan(ch)) {
      ok &= mastery_status_line(output, size, used, "SSJ 4", specials->saved.ssj4_time_ms,
                                ssj_mastery_threshold_ms(4), FALSE);
      if (load_form_mastery(ch))
        ok &= mastery_status_line(output, size, used, "SSJ God",
                                  specials->form_mastery_ms[SSJ_GOD_MASTERY_INDEX],
                                  ssj_mastery_threshold_ms(5), FALSE);
      else
        ok &= info_box_line(output, size, used, "&12SSJ God             &09Unavailable&00");
      ok &= mastery_status_line(output, size, used, "Blue shortcut time",
                                specials->saved.ssj_blue_time_ms, SSJ_BLUE_MASTERY_MS, TRUE);
      ok &= info_box_line(output, size, used, "&15Blue shortcut also requires 46,500,000 base power.&00");
    }
  }
  if (!IS_saiyan(ch)) {
    if (IS_Human(ch)) family = FORM_BOOST;
    else if (IS_demon(ch)) family = FORM_DEMON;
    else if (IS_Namek(ch) || IS_icer(ch) || IS_BIODROID(ch) || IS_MAJIN(ch))
      family = default_form_family(ch);

    if (!family && !has_mystic) {
      ok &= info_box_line(output, size, used, "&09No transformation mastery available.&00");
    } else if (!load_form_mastery(ch)) {
      ok &= info_box_line(output, size, used, "&09Other form mastery unavailable; contact an administrator.&00");
    } else {
      if (family) {
        for (stage = 1; stage <= 5 && names[family][stage - 1]; stage++)
          ok &= mastery_status_line(output, size, used, names[family][stage - 1],
                                    specials->form_mastery_ms[form_index(family, stage)],
                                    form_mastery_threshold_ms(stage), FALSE);
      }
      if (has_mystic)
        ok &= mastery_status_line(output, size, used, "Mystic",
                                  specials->form_mastery_ms[form_index(FORM_MYSTIC, 1)],
                                  form_mastery_threshold_ms(1), FALSE);
    }
  }
  ok &= info_box_line(output, size, used, NULL);
  return ok;
}

void perform_ssj_time_update(void)
{
  struct char_data *ch;
  long long now_ms = ssj_now_ms();

  for (ch = character_list; ch; ch = ch->next)
    update_ssj_time(ch, now_ms);
}

static int can_transform_directly_to_blue(struct char_data *ch)
{
  return IS_saiyan(ch) && ch->player_specials &&
         !has_any_transformation_flag(ch) &&
         !PRF_FLAGGED(ch, PRF_OOZARU | PRF_MYSTIC) &&
         ch->player_specials->saved.ssj_blue_time_ms >= SSJ_BLUE_MASTERY_MS &&
         calculate_power_level(ch, FALSE) >= SSJ_BLUE_BASE_POWER;
}

static int validate_saiyan_transform(
    struct char_data *ch, int level, int max_hit, int max_mana, int rage,
    char **name_out, int *flag_out,
    struct transformation_attributes **attributes_out)
{
  char *name;
  int flag;
  int active_flag, prev_flag;
  struct transformation_attributes *attributes;

  // Check if the character is a half-breed and trying to go past SSJ 3
  if (IS_HALF_BREED(ch) && level > 3) {
    send_to_char("\r\n&15You can't go past &11Super Saiya-jin 3&00\r\n", ch);
    return FALSE;
  }
  if (level > 3 && !IS_saiyan(ch)) {
    send_to_char("Only Saiyans can attain that form.\r\n", ch);
    return FALSE;
  }
  if (IS_HALF_BREED(ch) && PRF_FLAGGED(ch, PRF_MYSTIC) && PLR_FLAGGED(ch, PLR_trans2)) {
    send_to_char("\r\n&15You can't go past &11Super Saiya-jin 2 &15while in &10Mystic &15form! You'll blow up the damn world!", ch);
    return FALSE;
  }
  switch (level) {
    case 1:
      name = "&11Super Saiya-jin&00";
      flag = PLR_trans1;
      break;
    case 2:
      name = "&11Super Saiya-jin 2&00";
      flag = PLR_trans2;
      break;    
      case 3:
      name = "&11Super Saiya-jin 3&00";
      flag = PLR_trans3;
      break;
    case 4:
      name = "&11Super Saiya-jin 4&00";
      flag = PLR_trans4;
      break;
    case 5:
      name = "&11Super Saiya-jin &09GOD&00";
      flag = PLR_ssjg;
      break;
    case 6:
      name = "&11Super Saiya-jin&12 Blue&00";
      flag = PLR_ssjBlue;
      break;
    default:
      send_to_char("&15Invalid transformation level.&00\r\n", ch);
      return FALSE;
  }
  if (PLR_FLAGGED(ch, PLR_trans4) && flag != PLR_trans4) {
    send_to_char("Revert to SSJ3 before changing forms.\r\n", ch);
    return FALSE;
  }
  // Check if the player already has the desired transformation
  if (PLR_FLAGGED(ch, flag)) {
    sprintf(buf, "&15You already have the power of %s.&00", name);
    send_to_char(buf, ch);
    return FALSE;
  }
  if (GET_RAGE(ch) < rage) {
    sprintf(buf, "&15You don't have the &09RAGE&15 to go %s!&00", name);
    send_to_char(buf, ch);
    return FALSE;
  }

  active_flag = has_any_transformation_flag(ch);
  if ((active_flag || level >= 2) &&
      !(level == 6 && can_transform_directly_to_blue(ch)) &&
      !transformation_requirements_met(ch, flag)) {
    sprintf(buf, "\r\n&15You cannot attain the form of %s due to unmet transformation requirements.&00", name);
    send_to_char(buf, ch);
    return FALSE;
  }

  prev_flag = has_any_transformation_flag(ch);
  attributes = prev_flag ? get_transformation_attributes(ch) : NULL;
  if (prev_flag && attributes == NULL) {
    log("SYSERR: Unknown Saiyan transformation flag %d for %s.",
        prev_flag, GET_NAME(ch));
    send_to_char("Unable to change your current transformation.\r\n", ch);
    return FALSE;
  }
  if (max_hit <= 0 || max_mana <= 0 || GET_MAX_HIT(ch) < 0 || GET_MAX_MANA(ch) < 0 ||
      (long long)(GET_MAX_HIT(ch) / (attributes ? attributes->max_hit : 1)) * max_hit > INT_MAX ||
      (long long)(GET_MAX_MANA(ch) / (attributes ? attributes->max_mana : 1)) * max_mana > INT_MAX) {
    log("SYSERR: Saiyan transformation would overflow maximum stats for %s.", GET_NAME(ch));
    send_to_char("Your maximum health or Ki is too high for that transformation.\r\n", ch);
    return FALSE;
  }

  *name_out = name;
  *flag_out = flag;
  *attributes_out = attributes;
  return TRUE;
}

void transform(struct char_data *ch, int level, int max_hit, int max_mana,
               int damroll, int hitroll, int dex, int str, int rage,
               int max_powerlevel)
{
  char *name;
  int flag, prev_flag;
  struct transformation_attributes *attributes;

  if (!validate_saiyan_transform(ch, level, max_hit, max_mana, rage,
                                 &name, &flag, &attributes))
    return;

  sync_ssj_time(ch);
  prev_flag = has_any_transformation_flag(ch);
  if (attributes != NULL) {
    GET_MAX_HIT(ch) /= attributes->max_hit;
    GET_MAX_MANA(ch) /= attributes->max_mana;
    GET_HITROLL(ch) -= attributes->hitroll;
    GET_DAMROLL(ch) -= attributes->damroll;
    GET_DEX(ch) -= attributes->dex;
    GET_STR(ch) -= attributes->str;
    GET_RAGE(ch) -= attributes->rage;
    // Remove transformation flag 
    REMOVE_BIT(PLR_FLAGS(ch), prev_flag);
  }
  /*int power_level = ((GET_STR(ch) * 2) + ((GET_MANA(ch) / 4) * GET_LEVEL(ch)) + GET_DAMROLL(ch));
if (power_level < max_powerlevel) {
    sprintf(buf, "&15You do not have the power to attain that form of %s.&00\r\n", name);
    send_to_char(buf, ch);

    // Add debug information
	sprintf(buf, "&15Debug: Your power level: %u, Required power level: %u&00", power_level, max_powerlevel);
    send_to_char(buf, ch);

    return;
}*/

  SET_BIT(PLR_FLAGS(ch), flag);
  sync_ssj_time(ch);

  GET_MAX_HIT(ch) *= max_hit;
  GET_MAX_MANA(ch) *= max_mana;
  GET_HITROLL(ch) += hitroll;
  GET_DAMROLL(ch) += damroll;
  GET_DEX(ch) += dex;

  if (level != ch->char_specials.pending_ssj_transform) {
    sprintf(buf, "&09%s&15 begins to transform into %s!&00\r\n", GET_NAME(ch), name);
    send_to_room(buf, ch->in_room);

    sprintf(buf, "&15You begin to transform into %s!&00\r\n", name);
    send_to_char(buf, ch);

    sprintf(buf, "&15The &10earth &12trembles &15and &12shakes&15 as someone transforms into %s!&00\r\n", name);
    send_to_all(buf);
  }
// Debug Code
/*sprintf(buf, "Calculated power level: %u, Required power level: %d", power_level, max_powerlevel);
send_to_char(buf, ch);*/
// End Debug Code
}

static const struct ssj_buildup_data {
  struct transformation_attributes *attributes;
  int rage;
  int powerlevel;
} ssj_buildups[] = {
  {NULL, 0, 0},
  {&ssj1_attributes, 40, 100000},
  {&ssj2_attributes, 50, 450000},
  {&ssj3_attributes, 60, 2200000},
  {&ssj4_attributes, 80, SSJ4_REQUIRED_POWER},
  {&ssjgod_attributes, 70, 14150000}
};

struct form_buildup_data {
  void (*command)(struct char_data *, char *, int, int);
  const char *arguments[5];
  const char *names[5];
};

static const struct form_buildup_data form_buildups[] = {
  {NULL, {NULL}, {NULL}},
  {do_boost, {"powerup", "super", "ultimate", "final", NULL},
   {"Boosted form", "Super Power Boost", "Ultimate Power Boost", "Final Power Boost", NULL}},
  {do_snamek, {"first", "second", "third", "ultimate", NULL},
   {"Super Namek", "Super Namek!! Second Form", "Super Namek!! Third Form", "Ultimate Super Namek", NULL}},
  {do_janemba, {"first", "second", "third", "fourth", NULL},
   {"Evil Janemba", "Super Evil Janemba!! First Form", "Super Evil Janemba!! Second Form", "Super Evil Janemba!! Final Form", NULL}},
  {do_transform, {"first", "second", "third", "fourth", "gold"},
   {"Icer First Form", "Icer Second Form", "Icer Third Form", "Icer Fourth Form", "Golden Form"}},
  {do_perfection, {"hatch", "imperfect", "perfect", "super", NULL},
   {"Hatched form", "Imperfect form", "Perfect form", "Super Perfect form", NULL}},
  {do_majinmorph, {"good", "evil", "super", "panks", NULL},
   {"Good Majin", "Evil Majin", "Super Majin", "Panks", NULL}},
  {do_mystic, {"powerup", NULL}, {"Mystic form", NULL}}
};

static int form_stage_flag(int stage)
{
  switch (stage) {
    case 1: return PLR_trans1;
    case 2: return PLR_trans2;
    case 3: return PLR_trans3;
    case 4: return PLR_trans4;
    case 5: return PLR_trans5;
    default: return 0;
  }
}

static int begin_form_transform(struct char_data *ch, int family, int stage)
{
  int index = form_index(family, stage), flag = form_stage_flag(stage), pulses;

  if (IS_NPC(ch))
    return FALSE;
  if (ch->char_specials.completing_form)
    return FALSE;
  if (index < 0 || !form_buildups[family].arguments[stage - 1] ||
      !form_buildups[family].names[stage - 1]) {
    log("SYSERR: Invalid transformation buildup %d/%d.", family, stage);
    send_to_char("Unable to start your transformation; please contact an administrator.\r\n", ch);
    return TRUE;
  }
  if (GET_POS(ch) == POS_DEAD) {
    send_to_char("You cannot transform while dead.\r\n", ch);
    return TRUE;
  }
  if (ch->char_specials.pending_ssj_transform) {
    send_to_char("You are already building up to transform.\r\n", ch);
    return TRUE;
  }
  if (family != FORM_MYSTIC && PLR_FLAGGED(ch, flag)) {
    send_to_char("You already have that transformation.\r\n", ch);
    return TRUE;
  }
  if (family <= FORM_ICER && has_any_transformation_flag(ch) &&
      !transformation_requirements_met(ch, flag)) {
    send_to_char("You do not meet the requirements for that transformation.\r\n", ch);
    return TRUE;
  }
  if (!load_form_mastery(ch)) {
    send_to_char("Your transformation mastery is unavailable; please contact an administrator.\r\n", ch);
    return TRUE;
  }
  pulses = ch->player_specials->form_mastery_ms[index] > form_mastery_threshold_ms(stage) ? 1 : 3;
  ch->char_specials.pending_ssj_transform = FORM_PENDING;
  ch->char_specials.pending_form_family = family;
  ch->char_specials.pending_form_stage = stage;
  ch->char_specials.pending_form_class = GET_CLASS(ch);
  ch->char_specials.pending_ssj_transform_pulses = pulses;
  ch->char_specials.pending_ssj_message_pulses = 0;
  ch->char_specials.combat_wait = pulses;
  WAIT_STATE(ch, PULSE_VIOLENCE * pulses);
  return TRUE;
}

static void begin_ssj_transform(struct char_data *ch, int level)
{
  char *name;
  int flag, pulses, *seconds, *milliseconds;
  const struct ssj_buildup_data *buildup = &ssj_buildups[level];
  struct transformation_attributes *attributes;

  if (GET_POS(ch) == POS_DEAD) {
    send_to_char("You cannot transform while dead.\r\n", ch);
    return;
  }
  if (ch->char_specials.pending_ssj_transform) {
    send_to_char("You are already building up to transform.\r\n", ch);
    return;
  }
  if (!validate_saiyan_transform(ch, level, buildup->attributes->max_hit,
                                 buildup->attributes->max_mana, buildup->rage, &name, &flag,
                                 &attributes))
    return;

  if (level == 4) {
    pulses = ch->player_specials->saved.ssj4_time_ms > ssj_mastery_threshold_ms(level) ? 1 : 3;
  } else if (level == 5) {
    if (!load_form_mastery(ch)) {
      send_to_char("Your transformation mastery is unavailable; please contact an administrator.\r\n", ch);
      return;
    }
    pulses = ch->player_specials->form_mastery_ms[SSJ_GOD_MASTERY_INDEX] >
             ssj_mastery_threshold_ms(level) ? 1 : 3;
  } else {
    if (!ssj_time_fields(ch->player_specials, level, &seconds, &milliseconds)) {
      send_to_char("Unable to start your transformation; please contact an administrator.\r\n", ch);
      return;
    }
    pulses = (long long)*seconds * 1000 + *milliseconds >
             ssj_mastery_threshold_ms(level) ? 1 : 3;
  }
  ch->char_specials.pending_ssj_transform = level;
  ch->char_specials.pending_ssj_transform_pulses = pulses;
  ch->char_specials.pending_ssj_message_pulses = 0;
  ch->char_specials.pending_form_family = 0;
  ch->char_specials.pending_form_stage = 0;
  ch->char_specials.pending_form_class = 0;
  ch->char_specials.completing_form = 0;
  ch->char_specials.combat_wait = pulses;
  WAIT_STATE(ch, PULSE_VIOLENCE * pulses);
}

static void send_transformation_message(struct char_data *ch, const char *personal,
                                        const char *local, const char *distant)
{
  struct descriptor_data *d;

  if (personal)
    send_to_char(personal, ch);
  if (IN_ROOM(ch) == NOWHERE)
    return;

  for (d = descriptor_list; d; d = d->next) {
    struct char_data *viewer = d->character;
    const char *message;

    if (STATE(d) != CON_PLAYING || !viewer || d == ch->desc || viewer == ch ||
        IN_ROOM(viewer) == NOWHERE || !AWAKE(viewer) ||
        PLR_FLAGGED(viewer, PLR_WRITING) ||
        world[IN_ROOM(viewer)].zone != world[IN_ROOM(ch)].zone)
      continue;
    message = IN_ROOM(viewer) == IN_ROOM(ch) ? local : distant;
    if (message)
      perform_act(message, ch, NULL, NULL, viewer);
  }
}

static void send_ssj_message(struct char_data *ch, const char *personal,
                             const char *observers)
{
  send_transformation_message(ch, personal, observers, observers);
}

static void send_form_message(struct char_data *ch, int family, int stage, int phase)
{
  char personal[256], local[256], distant[256];
  const char *name = form_buildups[family].names[stage - 1];
  int has_completion_description = phase == 3 && family >= FORM_BIODROID;

  if (phase == 1) {
    snprintf(personal, sizeof(personal),
             "&15You stand and feel a new &09rage &15fill your body as you concentrate and gather power to transform into &11%s&15!&00\r\n", name);
    snprintf(local, sizeof(local),
             "&09$n &15stands as a new &09rage &15fills $s body, gathering power to transform into &11%s&15!&00", name);
    snprintf(distant, sizeof(distant),
             "&15The &10earth &12trembles &15and &12shakes &15as someone powers up into their &11%s&15!&00", name);
  } else if (phase == 2) {
    snprintf(personal, sizeof(personal),
             "&15Your power rises as you approach &11%s&15!&00\r\n", name);
    snprintf(local, sizeof(local),
             "&09$n's &15power rises as $e approaches &11%s&15!&00", name);
    snprintf(distant, sizeof(distant),
             "&15The ground continues to shake as someone approaches &11%s&15!&00", name);
  } else {
    snprintf(personal, sizeof(personal), "&15You achieve &11%s&15!&00\r\n", name);
    snprintf(local, sizeof(local), "&09$n &15achieves &11%s&15!&00", name);
    snprintf(distant, sizeof(distant), "&15A surge of power marks the arrival of &11%s&15!&00", name);
  }
  send_transformation_message(ch, has_completion_description ? NULL : personal,
                              has_completion_description ? NULL : local, distant);
}

static void send_higher_ssj_message(struct char_data *ch, int level, int phase)
{
  char personal[256], observers[256];
  const char *form = level == 2 ? "Super Saiya-jin 2" :
                     level == 3 ? "Super Saiya-jin 3" :
                     level == 4 ? "Super Saiya-jin 4" : "Super Saiya-jin God";

  if (phase == 1) {
    snprintf(personal, sizeof(personal),
             "&15Your aura surges as you gather power for &11%s&15!&00\r\n", form);
    snprintf(observers, sizeof(observers),
             "&15$n's aura surges as $e gathers power for &11%s&15!&00", form);
  } else if (phase == 2) {
    snprintf(personal, sizeof(personal),
             "&15Your power rises as you approach &11%s&15!&00\r\n", form);
    snprintf(observers, sizeof(observers),
             "&15$n's power rises as $e approaches &11%s&15!&00", form);
  } else {
    snprintf(personal, sizeof(personal),
             "&15You achieve &11%s&15!&00\r\n", form);
    snprintf(observers, sizeof(observers),
             "&15$n achieves &11%s&15!&00", form);
  }
  send_ssj_message(ch, personal, observers);
}

void cancel_ssj_transform(struct char_data *ch)
{
  if (!ch || !ch->char_specials.pending_ssj_transform)
    return;

  ch->char_specials.pending_ssj_transform = 0;
  ch->char_specials.pending_ssj_transform_pulses = 0;
  ch->char_specials.pending_ssj_message_pulses = 0;
  ch->char_specials.pending_form_family = 0;
  ch->char_specials.pending_form_stage = 0;
  ch->char_specials.pending_form_class = 0;
  ch->char_specials.completing_form = 0;
  ch->char_specials.combat_wait = 0;
  send_to_char("Your transformation buildup is interrupted.\r\n", ch);
}

void perform_ssj_transform_messages(void)
{
  struct char_data *ch;

  for (ch = character_list; ch; ch = ch->next) {
    if (!ch->char_specials.pending_ssj_transform)
      continue;
    if (GET_POS(ch) == POS_DEAD ||
        ((ch->char_specials.pending_ssj_transform == FORM_PENDING ||
          ch->char_specials.pending_ssj_transform == 5) && !ch->desc)) {
      cancel_ssj_transform(ch);
      continue;
    }
    if (ch->char_specials.pending_ssj_message_pulses >= 2 * PASSES_PER_SEC)
      continue;
    ch->char_specials.pending_ssj_message_pulses++;
    if (ch->char_specials.pending_ssj_transform == FORM_PENDING) {
      int family = ch->char_specials.pending_form_family;
      int stage = ch->char_specials.pending_form_stage;

      if (form_index(family, stage) < 0 || !form_buildups[family].names[stage - 1]) {
        log("SYSERR: Invalid transformation buildup %d/%d.", family, stage);
        cancel_ssj_transform(ch);
        continue;
      }
      if (ch->char_specials.pending_ssj_message_pulses == PASSES_PER_SEC)
        send_form_message(ch, family, stage, 1);
      else if (ch->char_specials.pending_ssj_message_pulses == 2 * PASSES_PER_SEC)
        send_form_message(ch, family, stage, 2);
      continue;
    }
    if (ch->char_specials.pending_ssj_transform != 1) {
      if (ch->char_specials.pending_ssj_message_pulses == PASSES_PER_SEC)
        send_higher_ssj_message(ch, ch->char_specials.pending_ssj_transform, 1);
      else if (ch->char_specials.pending_ssj_message_pulses == 2 * PASSES_PER_SEC)
        send_higher_ssj_message(ch, ch->char_specials.pending_ssj_transform, 2);
      continue;
    }
    switch (ch->char_specials.pending_ssj_message_pulses) {
      case PASSES_PER_SEC:
        send_ssj_message(ch,
            "&15The &10earth &12trembles &15and &12shakes &15as you begin to transform into &11Super Saiya-jin&15!&00\r\n",
            "&15The &10earth &12trembles &15and &12shakes &15as $n begins to transform into &11Super Saiya-jin&15!&00");
        break;
      case 2 * PASSES_PER_SEC:
        send_ssj_message(ch,
            "&15A &11yellow glow &15begins to appear around you as &07loose rocks &15rise from the ground around you.&00\r\n",
            "&15A &11yellow glow &15begins to appear around $n as &07loose rocks &15rise from the ground around $m.&00");
        break;
    }
  }
}

void perform_ssj_transform_tick(void)
{
  struct char_data *ch;

  for (ch = character_list; ch; ch = ch->next) {
    if (!ch->char_specials.pending_ssj_transform)
      continue;
    if (GET_POS(ch) == POS_DEAD ||
        ((ch->char_specials.pending_ssj_transform == FORM_PENDING ||
          ch->char_specials.pending_ssj_transform == 5) && !ch->desc)) {
      cancel_ssj_transform(ch);
      continue;
    }
    if (ch->char_specials.pending_ssj_transform_pulses > 0)
      ch->char_specials.pending_ssj_transform_pulses--;
    if (ch->char_specials.pending_ssj_transform_pulses == 0) {
      int level = ch->char_specials.pending_ssj_transform;
      if (level == FORM_PENDING) {
        int family = ch->char_specials.pending_form_family;
        int stage = ch->char_specials.pending_form_stage;
        char argument[MAX_INPUT_LENGTH];

        if (!ch->desc || GET_CLASS(ch) != ch->char_specials.pending_form_class ||
            form_index(family, stage) < 0 || !form_buildups[family].arguments[stage - 1] ||
            !form_buildups[family].names[stage - 1]) {
          cancel_ssj_transform(ch);
          continue;
        }
        strcpy(argument, form_buildups[family].arguments[stage - 1]);
        ch->char_specials.completing_form = 1;
        ch->char_specials.combat_wait = 0;
        form_buildups[family].command(ch, argument, 0, 0);
        ch->char_specials.completing_form = 0;
        ch->char_specials.pending_ssj_transform = 0;
        ch->char_specials.pending_ssj_message_pulses = 0;
        ch->char_specials.pending_form_family = 0;
        ch->char_specials.pending_form_stage = 0;
        ch->char_specials.pending_form_class = 0;
        continue;
      }
      const struct ssj_buildup_data *buildup = &ssj_buildups[level];
      struct transformation_attributes *attributes = buildup->attributes;
      int already_transformed = PLR_FLAGGED(ch, attributes->flag);

      ch->char_specials.combat_wait = 0;
      if (level > 1 && calculate_power_level(ch, FALSE) < buildup->powerlevel)
        send_to_char("\r\n&15You do not have the power to attain that form.&00\r\n", ch);
      else
        transform(ch, level, attributes->max_hit, attributes->max_mana,
                  attributes->damroll, attributes->hitroll, attributes->dex,
                  attributes->str, buildup->rage, buildup->powerlevel);
      ch->char_specials.pending_ssj_transform = 0;
      ch->char_specials.pending_ssj_message_pulses = 0;
      if (!already_transformed && PLR_FLAGGED(ch, attributes->flag) && level == 1) {
        send_ssj_message(ch,
            "&15You feel your &11power grow substantially &15as you achieve your first &11Super Saiya-jin &15form!&00\r\n",
            "&15$n's &11power grows substantially &15as $e achieves the first &11Super Saiya-jin &15form!&00");
      } else if (!already_transformed && PLR_FLAGGED(ch, attributes->flag))
        send_higher_ssj_message(ch, level, 3);
    }
  }
}

// Boost Transformations
void transform_boost(struct char_data *ch, int level, int max_hit, int max_mana, int damroll, int hitroll, int max_powerlevel) {
	char *name;
	int flag;
switch (level) {
	case 1:
		name = "&12Boosted&00";
		flag = PLR_trans1;
	break;
	case 2:
		name = "&12Super Power Boost&00";
		flag = PLR_trans2;
	break;
	case 3:
		name = "&12Ultimate Power Boost&00";
		flag = PLR_trans3;
		max_hit *= 2;
		max_mana *= 2;
	break;
	case 4:
		name = "&12Final Power Boost&00";
		flag = PLR_trans4;
		max_hit *= 2;
		max_mana *= 2;
	break;
	default:
		send_to_char("&15Invalid transformation level.&00\r\n", ch);
      return;
  }
    // Check if the player already has the desired transformation
  if (PLR_FLAGGED(ch, flag)) {
    sprintf(buf, "&15You already have the power of %s.&00", name);
    send_to_char(buf, ch);
    return;
  }
// Check if the transformation requirements are met
int active_flag = has_any_transformation_flag(ch);
if (active_flag && !transformation_requirements_met(ch, flag)) {
	 sprintf(buf, "&15You cannot attain the form of %s due to unmet transformation requirements.&00", name);
    send_to_char(buf, ch);
    return;
  }
    // Remove previous transformation flag if any
  int prev_flag = has_any_transformation_flag(ch);
  if (prev_flag) {
// Remove all previous buffs
struct human_transformation_attributes *attributes = get_human_transformation_attributes(ch);
if (attributes == NULL) {
  log("SYSERR: Unknown boost transformation flag %d for %s.", prev_flag, GET_NAME(ch));
  send_to_char("Unable to change your current transformation.\r\n", ch);
  return;
}
if (attributes != NULL) {
  GET_MAX_HIT(ch) /= attributes->max_hit;
  GET_MAX_MANA(ch) /= attributes->max_mana;
  GET_HITROLL(ch) -= attributes->hitroll;
  GET_DAMROLL(ch) -= attributes->damroll;
    // Remove transformation flag 
   REMOVE_BIT(PLR_FLAGS(ch), prev_flag);
  }
}
/*int power_level = ((GET_STR(ch) * 2) + ((GET_MANA(ch) / 4) * GET_LEVEL(ch)) + GET_DAMROLL(ch));
if (power_level < max_powerlevel) {
    sprintf(buf, "&15You do not have the power to attain that form of %s.&00\r\n", name);
    send_to_char(buf, ch);

    // Add debug information
	sprintf(buf, "&15Debug: Your power level: %u, Required power level: %u&00", power_level, max_powerlevel);
    send_to_char(buf, ch);

    return;
}*/
 SET_BIT(PLR_FLAGS(ch), flag);

//	GET_MAX_HIT(ch) = GET_BASE_MAX_HIT(ch) * max_hit;
//	GET_MAX_MANA(ch) = GET_BASE_MAX_MANA(ch) * max_mana;
	GET_MAX_HIT(ch) *= max_hit;
	GET_MAX_MANA(ch) *= max_mana;
	GET_HITROLL(ch) += hitroll;
	GET_DAMROLL(ch) += damroll;
  
if (!ch->char_specials.completing_form) {
sprintf(buf, "&09%s&15 begins to burst with powerup as they boost into %s!&00\r\n", GET_NAME(ch), name);
        send_to_room(buf, ch->in_room);
sprintf(buf, "&15You begin to burts with poower as you boost into %s!&00\r\n", name);
        send_to_char(buf, ch);
sprintf(buf, "&15The &10earth &12trembles &15and &12shakes&15 as someone powers up into their %s!&00\r\n", name);
        send_to_all(buf);
}
// Debug Code
/*sprintf(buf, "Calculated power level: %u, Required power level: %d", power_level, max_powerlevel);
send_to_char(buf, ch);*/
// End Debug Code
}

// Super Namek Transformations
void transform_namek(struct char_data *ch, int level, int max_hit, int max_mana, int damroll, int hitroll, int dex, int max_powerlevel) {
	char *name;
	int flag;
switch (level) {
	case 1:
		name = "&11Super &10Namek!!&00";
		flag = PLR_trans1;
	break;
	case 2:
		name = "&11Super &10Namek!! &15Second Form&00";
		flag = PLR_trans2;
	break;
	case 3:
		name = "11Super &10Namek!! &15Third Form&00";
		flag = PLR_trans3;
		max_hit *= 2;
		max_mana *= 2;
	break;
	case 4:
		name = "&11Super &10Namek!! &09ULTIMATE!&00";
		flag = PLR_trans4;
		max_hit *= 2;
		max_mana *= 2;
	break;
	default:
		send_to_char("&15Invalid transformation level.&00\r\n", ch);
      return;
  }
    // Check if the player already has the desired transformation
  if (PLR_FLAGGED(ch, flag)) {
    sprintf(buf, "&15You already have the power of %s.&00", name);
    send_to_char(buf, ch);
    return;
  }
// Check if the transformation requirements are met
int active_flag = has_any_transformation_flag(ch);
if (active_flag && !transformation_requirements_met(ch, flag)) {
	 sprintf(buf, "&15You cannot attain the form of %s due to unmet transformation requirements.&00", name);
    send_to_char(buf, ch);
    return;
  }
    // Remove previous transformation flag if any
  int prev_flag = has_any_transformation_flag(ch);
  if (prev_flag) {
// Remove all previous buffs
struct namek_transformation_attributes *attributes = get_namek_transformations_attributes(ch);
if (attributes == NULL) {
  log("SYSERR: Unknown Namek transformation flag %d for %s.", prev_flag, GET_NAME(ch));
  send_to_char("Unable to change your current transformation.\r\n", ch);
  return;
}
if (attributes != NULL) {
  GET_MAX_HIT(ch) /= attributes->max_hit;
  GET_MAX_MANA(ch) /= attributes->max_mana;
  GET_HITROLL(ch) -= attributes->hitroll;
  GET_DAMROLL(ch) -= attributes->damroll;
  GET_DEX(ch) -= attributes->dex;
    // Remove transformation flag 
   REMOVE_BIT(PLR_FLAGS(ch), prev_flag);
  }
}
/*int power_level = ((GET_STR(ch) * 2) + ((GET_MANA(ch) / 4) * GET_LEVEL(ch)) + GET_DAMROLL(ch));
if (power_level < max_powerlevel) {
    sprintf(buf, "&15You do not have the power to attain that form of %s.&00\r\n", name);
    send_to_char(buf, ch);
    // Add debug information
	sprintf(buf, "&15Debug: Your power level: %u, Required power level: %u&00", power_level, max_powerlevel);
    send_to_char(buf, ch);
    return;
}*/
 SET_BIT(PLR_FLAGS(ch), flag);
//	GET_MAX_HIT(ch) = GET_BASE_MAX_HIT(ch) * max_hit;
//	GET_MAX_MANA(ch) = GET_BASE_MAX_MANA(ch) * max_mana;
	GET_MAX_HIT(ch) *= max_hit;
	GET_MAX_MANA(ch) *= max_mana;
	GET_HITROLL(ch) += hitroll;
	GET_DAMROLL(ch) += damroll;
	GET_DEX(ch) += dex;
  
if (!ch->char_specials.completing_form) {
sprintf(buf, "\r\n&09%s&15 stands and begins to feel a new &09rage &15fill their body, as they concentrates and build up their power begins to transform and become even more &11powerful!&00\r\n", GET_NAME(ch));
        send_to_room(buf, ch->in_room);
sprintf(buf, "\r\n&15You stand and begin to feel a new &09rage &15fill your body, as you concentrate and build up on your power you begin to transform and become even more &11powerful!&00\r\n");
        send_to_char(buf, ch);
sprintf(buf, "\r\n&15The &10earth &12trembles &15and &12shakes&15 as someone powers up into their %s!&00\r\n", name);
        send_to_all(buf);
}
// Debug Code
/*sprintf(buf, "Calculated power level: %u, Required power level: %d", power_level, max_powerlevel);
send_to_char(buf, ch);*/
// End Debug Code
}

// Super janemba Transformations
void transform_janemba(struct char_data *ch, int level, int max_hit, int max_mana, int damroll, int hitroll, int dex, int max_powerlevel) {
	char *name;
	int flag;
switch (level) {
	case 1:
		name = "&09Evil &01Janemba!!&00";
		flag = PLR_trans1;
	break;
	case 2:
		name = "&11Super &09Evil &09Janemba!! &15First Form&00";
		flag = PLR_trans2;
	break;
	case 3:
		name = "&11Super &09Evil &01Janemba!! &15Second Form&00";
		flag = PLR_trans3;
	break;
	case 4:
		name = "&11Super &09Evil &01Janemba!! &15Final Form&00";
		flag = PLR_trans4;
	break;
	default:
		send_to_char("&15Invalid transformation level.&00\r\n", ch);
      return;
  }
    // Check if the player already has the desired transformation
  if (PLR_FLAGGED(ch, flag)) {
    sprintf(buf, "&15You already have the power of %s.&00", name);
    send_to_char(buf, ch);
    return;
  }
// Check if the transformation requirements are met
int active_flag = has_any_transformation_flag(ch);
if (active_flag && !transformation_requirements_met(ch, flag)) {
	 sprintf(buf, "&15You cannot attain the form of %s due to unmet transformation requirements.&00", name);
    send_to_char(buf, ch);
    return;
  }
    // Remove previous transformation flag if any
  int prev_flag = has_any_transformation_flag(ch);
  if (prev_flag) {
// Remove all previous buffs
struct janemba_transformation_attributes *attributes = get_janemba_transformations_attributes(ch);
if (attributes == NULL) {
  log("SYSERR: Unknown Janemba transformation flag %d for %s.", prev_flag, GET_NAME(ch));
  send_to_char("Unable to change your current transformation.\r\n", ch);
  return;
}
if (attributes != NULL) {
  GET_MAX_HIT(ch) -= attributes->max_hit;
  GET_MAX_MANA(ch) -= attributes->max_mana;
  GET_HITROLL(ch) -= attributes->hitroll;
  GET_DAMROLL(ch) -= attributes->damroll;
  GET_DEX(ch) -= attributes->dex;
    // Remove transformation flag 
   REMOVE_BIT(PLR_FLAGS(ch), prev_flag);
  }
}
/*int power_level = ((GET_STR(ch) * 2) + ((GET_MANA(ch) / 4) * GET_LEVEL(ch)) + GET_DAMROLL(ch));
if (power_level < max_powerlevel) {
    sprintf(buf, "&15You do not have the power to attain that form of %s.&00\r\n", name);
    send_to_char(buf, ch);
    // Add debug information
	sprintf(buf, "&15Debug: Your power level: %u, Required power level: %u&00", power_level, max_powerlevel);
    send_to_char(buf, ch);
    return;
}*/
 SET_BIT(PLR_FLAGS(ch), flag);

	GET_MAX_HIT(ch) += max_hit;
	GET_MAX_MANA(ch) += max_mana;
	GET_HITROLL(ch) += hitroll;
	GET_DAMROLL(ch) += damroll;
	GET_DEX(ch) += dex;
  
if (!ch->char_specials.completing_form) {
sprintf(buf, "\r\n&09%s&15 stands and begins to feel a new &09rage &15fill their body, as they concentrates and build up their power begins to transform and become even more &11powerful!&00\r\n", GET_NAME(ch));
        send_to_room(buf, ch->in_room);
sprintf(buf, "\r\n&15You stand and begin to feel a new &09rage &15fill your body, as you concentrate and build up on your power you begin to transform and become even more &11powerful!&00\r\n");
        send_to_char(buf, ch);
sprintf(buf, "\r\n&15The &10earth &12trembles &15and &12shakes&15 as someone powers up into their %s!&00\r\n", name);
        send_to_all(buf);
}
// Debug Code
/*sprintf(buf, "Calculated power level: %u, Required power level: %d", power_level, max_powerlevel);
send_to_char(buf, ch);*/
// End Debug Code
}

// Icer Transformations
void transform_icer(struct char_data *ch, int level, int max_hit, int max_mana, int damroll, int hitroll, int max_powerlevel) {
	char *name;
	int flag;
switch (level) {
	case 1:
		name = "&12Transformation 1&00";
		flag = PLR_trans1;
	break;
	case 2:
		name = "&12Transformation 2&00";
		flag = PLR_trans2;
	break;
	case 3:
		name = "&12Transformation 3&00";
		flag = PLR_trans3;
		max_hit *= 2;
		max_mana *= 2;
	break;
	case 4:
		name = "&12Transformation 4&00";
		flag = PLR_trans4;
		max_hit *= 2;
		max_mana *= 2;
	break;
    case 5:
        name = "&12Golden Form&00";
        flag = PLR_trans5;
        max_hit *= 4;
        max_mana *= 4;
    break;
	default:
		send_to_char("&15Invalid transformation level.&00\r\n", ch);
      return;
  }
    // Check if the player already has the desired transformation
  if (PLR_FLAGGED(ch, flag)) {
    sprintf(buf, "&15You already have the power of %s.&00", name);
    send_to_char(buf, ch);
    return;
  }
// Check if the transformation requirements are met
int active_flag = has_any_transformation_flag(ch);
if (active_flag && !transformation_requirements_met(ch, flag)) {
	 sprintf(buf, "&15You cannot attain the form of %s due to unmet transformation requirements.&00", name);
    send_to_char(buf, ch);
    return;
  }
    // Remove previous transformation flag if any
  int prev_flag = has_any_transformation_flag(ch);
  if (prev_flag) {
// Remove all previous buffs
struct icer_transformation_attributes *attributes = get_icer_transformations_attributes(ch);
if (attributes == NULL) {
  log("SYSERR: Unknown Icer transformation flag %d for %s.", prev_flag, GET_NAME(ch));
  send_to_char("Unable to change your current transformation.\r\n", ch);
  return;
}
if (attributes != NULL) {
  GET_MAX_HIT(ch) /= attributes->max_hit;
  GET_MAX_MANA(ch) /= attributes->max_mana;
  GET_HITROLL(ch) -= attributes->hitroll;
  GET_DAMROLL(ch) -= attributes->damroll;
    // Remove transformation flag 
   REMOVE_BIT(PLR_FLAGS(ch), prev_flag);
  }
}
/*int power_level = ((GET_STR(ch) * 2) + ((GET_MANA(ch) / 4) * GET_LEVEL(ch)) + GET_DAMROLL(ch));
if (power_level < max_powerlevel) {
    sprintf(buf, "&15You do not have the power to attain that form of %s.&00\r\n", name);
    send_to_char(buf, ch);

    // Add debug information
	sprintf(buf, "&15Debug: Your power level: %u, Required power level: %u&00", power_level, max_powerlevel);
    send_to_char(buf, ch);

    return;
}*/
 SET_BIT(PLR_FLAGS(ch), flag);

//	GET_MAX_HIT(ch) = GET_BASE_MAX_HIT(ch) * max_hit;
//	GET_MAX_MANA(ch) = GET_BASE_MAX_MANA(ch) * max_mana;
	GET_MAX_HIT(ch) *= max_hit;
	GET_MAX_MANA(ch) *= max_mana;
	GET_HITROLL(ch) += hitroll;
	GET_DAMROLL(ch) += damroll;
  
if (!ch->char_specials.completing_form) {
sprintf(buf, "&09%s&15 begins to burst with powerup as they transform into %s!&00\r\n", GET_NAME(ch), name);
        send_to_room(buf, ch->in_room);
sprintf(buf, "&15You begin to burts with poower as you transform into %s!&00\r\n", name);
        send_to_char(buf, ch);
sprintf(buf, "&15The &10earth &12trembles &15and &12shakes&15 as someone powers up into their %s!&00\r\n", name);
        send_to_all(buf);
}
// Debug Code
/*sprintf(buf, "Calculated power level: %u, Required power level: %d", power_level, max_powerlevel);
send_to_char(buf, ch);*/
// End Debug Code
}

struct form_info {
  const char *name;
  long long minimum_power;
  int flag;
};

static void show_form_info(struct char_data *ch, const char *title,
                           const struct form_info *forms, size_t count,
                           const char *current_label, const char *current,
                           const char *note, int mastery)
{
  char output[MAX_STRING_LENGTH], number[COMMA_NUMBER_SIZE];
  size_t used = 0, i;
  int ok = TRUE;

  if (!current) {
    current = "None";
    for (i = 0; i < count; ++i)
      if (PLR_FLAGGED(ch, forms[i].flag))
        current = forms[i].name;
  }
  ok &= info_box_line(output, sizeof(output), &used, NULL);
  ok &= info_box_line(output, sizeof(output), &used, "&14%s&00", title);
  ok &= info_box_line(output, sizeof(output), &used, NULL);
  ok &= info_box_line(output, sizeof(output), &used, "&12Stage:       Power Level Required:&00");
  for (i = 0; i < count; ++i)
    ok &= info_box_line(output, sizeof(output), &used, "&10%-12s &14%s&00",
                        forms[i].name,
                        format_number_with_commas(forms[i].minimum_power, number));
  ok &= info_box_line(output, sizeof(output), &used, NULL);
  ok &= info_box_line(output, sizeof(output), &used, "&12%s: &15%s&00", current_label, current);
  if (note)
    ok &= info_box_line(output, sizeof(output), &used, "&15%s&00", note);
  if (mastery)
    ok &= info_box_line(output, sizeof(output), &used, "&15For buildup details, see HELP FORMMASTERY.&00");
  ok &= info_box_line(output, sizeof(output), &used, NULL);
  if (!ok) {
    log("SYSERR: Unable to format %s for %s.", title, GET_NAME(ch));
    send_to_char("Unable to display transformation information.\r\n", ch);
    return;
  }
  send_to_char(output, ch);
}

static void show_upgrade_details(struct char_data *ch, const char *const *lines,
                                 size_t count)
{
  char output[MAX_STRING_LENGTH];
  size_t used = 0, i;
  int ok = TRUE;

  ok &= info_box_line(output, sizeof(output), &used, NULL);
  ok &= info_box_line(output, sizeof(output), &used, "&14ANDROID UPGRADE INFORMATION&00");
  ok &= info_box_line(output, sizeof(output), &used, NULL);
  for (i = 0; i < count; ++i)
    ok &= info_box_line(output, sizeof(output), &used, "&15%s&00", lines[i]);
  ok &= info_box_line(output, sizeof(output), &used, NULL);
  if (!ok) {
    log("SYSERR: Unable to format upgrade information for %s.", GET_NAME(ch));
    send_to_char("Unable to display upgrade information.\r\n", ch);
    return;
  }
  send_to_char(output, ch);
}

ACMD(do_ssj)
{
    one_argument(argument, arg);
    if ((!IS_saiyan(ch)) && (!IS_HALF_BREED(ch)))
    {
      act("Your not part saiyan!", TRUE, ch, 0, 0, TO_CHAR);
      return;
    }
else if (!*argument)
{
  char output[MAX_STRING_LENGTH];
  size_t used = 0;
  int flag = get_transformed(ch), ok = TRUE;
  const char *form = flag ? class_transformation_name(flag, GET_CLASS(ch)) : "None";

  ok &= info_box_line(output, sizeof(output), &used, NULL);
  ok &= info_box_line(output, sizeof(output), &used, "&14SUPER SAIYA-JIN FORMS&00");
  ok &= info_box_line(output, sizeof(output), &used, NULL);
  ok &= info_box_line(output, sizeof(output), &used, "&12Stage:       Power Level Required:&00");
  ok &= info_box_line(output, sizeof(output), &used, "&10First        &14100,000&00");
  ok &= info_box_line(output, sizeof(output), &used, "&10Second       &14450,000&00");
  ok &= info_box_line(output, sizeof(output), &used, "&10Third        &142,200,000&00");
  ok &= info_box_line(output, sizeof(output), &used, "&10Fourth       &1450,000,000&00");
  ok &= info_box_line(output, sizeof(output), &used, "&10God          &1414,150,000&00");
  ok &= info_box_line(output, sizeof(output), &used, "&10Blue         &1446,500,000&00");
  ok &= info_box_line(output, sizeof(output), &used, NULL);
  ok &= info_box_line(output, sizeof(output), &used, "&12Current Form: &15%s&00", form);
  ok &= info_box_line(output, sizeof(output), &used, "&09Rage is required to transform.&00");
  ok &= info_box_line(output, sizeof(output), &used, "&15For more details, see HELP SSJ.&00");
  ok &= info_box_line(output, sizeof(output), &used, NULL);
  if (!ok) {
    log("SYSERR: Unable to format SSJ forms for %s.", GET_NAME(ch));
    send_to_char("Unable to display Super Saiya-jin forms.\r\n", ch);
    return;
  }
  send_to_char(output, ch);
  return;
}
if (ch->char_specials.pending_ssj_transform) {
  send_to_char("You are still gathering power for your transformation.\r\n", ch);
  return;
}
 // Oozaru checks - cannot transform while in oozaru form
  if (PRF_FLAGGED(ch, PRF_OOZARU)) {
    act("&15You can't transform into a Super Saiyan while in Oozaru form!&00", TRUE, ch, 0, 0, TO_CHAR);
    return;
  }
  if (PLR_FLAGGED(ch, PLR_trans4) && !str_cmp(arg, "revert")) {
    downgrade_ssj(ch, &ssj4_attributes, &ssj3_attributes);
    act("&15You power down from SSJ4 to SSJ3.&00\r\n", TRUE, ch, 0, 0, TO_CHAR);
    return;
  }
  if (PLR_FLAGGED(ch, PLR_trans4)) {
    send_to_char("Revert to SSJ3 before changing forms.\r\n", ch);
    return;
  }

/*------------------  Checks to see if already in that stage if ssj   -----------------*/

if (!str_cmp(arg,"second") && !PLR_FLAGGED(ch, PLR_trans1)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
if (!str_cmp(arg,"third") && !PLR_FLAGGED(ch, PLR_trans2)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
if (!str_cmp(arg,"fourth") && !PLR_FLAGGED(ch, PLR_trans3)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
if (!str_cmp(arg,"god") && !PLR_FLAGGED(ch, PLR_trans3)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
if (!str_cmp(arg,"blue") && !PLR_FLAGGED(ch, PLR_ssjg) &&
    !can_transform_directly_to_blue(ch)) {
  send_to_char("Direct Blue requires base form, 46,500,000 power, and 24 hours in Blue.\r\n", ch);
  return;
  }

// Reverting 2.0---------------------
struct ssj_revert_data {
  const struct transformation_attributes *from;
  const struct transformation_attributes *to;
};

const struct ssj_revert_data ssj_revert_table[] = {
  { &ssjBlue_attributes, &ssjgod_attributes },
  { &ssjgod_attributes, &ssj3_attributes },
  { &ssj3_attributes, &ssj2_attributes },
  { &ssj2_attributes, &ssj1_attributes },
  { &ssj1_attributes, NULL }
};
  if (!str_cmp(arg,"revert")) {
    for (int i = 0; i < sizeof(ssj_revert_table) / sizeof(ssj_revert_table[0]); i++) {
      if (PLR_FLAGGED(ch, ssj_revert_table[i].from->flag)) {
downgrade_ssj(ch, ssj_revert_table[i].from, ssj_revert_table[i].to);
if (ssj_revert_table[i].to)
  act("\r\n&15You power down to your previous form.&00\r\n", TRUE, ch, 0, 0, TO_CHAR);
else
  act("\r\n&15You return to your base form.&00\r\n", TRUE, ch, 0, 0, TO_CHAR);
return;
      }
    }
   act("You are not transformed!", TRUE, ch, 0, 0, TO_CHAR);
    return;
  }
long long power_level = calculate_power_level(ch, FALSE);
// level, max_hit, max_mana, hitroll, damroll, dex, str, rage, max_powerlevel
if (!str_cmp(arg, "first")) {
	if (power_level >= 100000) {
    begin_ssj_transform(ch, 1);
  } else {
	  send_to_char("\r\n&15You do not have the power to attain that form.&00\r\n", ch);
  }
}
    else if
(!str_cmp(arg, "second")) {
	if (power_level >= 450000) {
begin_ssj_transform(ch, 2);
         } else {
	  send_to_char("\r\n&15You do not have the power to attain that form.&00\r\n", ch);
  }
}
            else if
(!str_cmp(arg, "third")) {
	if (power_level >= 2200000) {
begin_ssj_transform(ch, 3);
             } else {
	  send_to_char("\r\n&15You do not have the power to attain that form.&00\r\n", ch);
  }
}
                else if
(!str_cmp(arg, "fourth")) {
  if (power_level >= SSJ4_REQUIRED_POWER) {
    begin_ssj_transform(ch, 4);
  } else {
    send_to_char("\r\n&15You do not have the power to attain that form.&00\r\n", ch);
  }
}
                else if
(!str_cmp(arg, "god")) {
	if (power_level >= 14150000) {
begin_ssj_transform(ch, 5);
                  } else {
	  send_to_char("\r\n&15You do not have the power to attain that form.&00\r\n", ch);
  }
}
			else if
(!str_cmp(arg, "blue")) { 
	if (power_level >= 46500000) {
transform(ch, 6, 4, 4, 25, 25, 0, 0, 80, 46500000);
                      } else {
	  send_to_char("\r\n&15You do not have the power to attain that form.&00\r\n", ch);
  }
}
};
// End SSJ Transfomration
// Begin MYSTIC Transformation
static ACMD(do_mystic_impl)
{

  int MAX_MANA = 0, MAX_HIT = 0, MAX_MOVE = 0;

    one_argument(argument, arg);

   if (!*argument)
    {
  static const struct form_info forms[] = {{"Powerup", 100000001, 0}};
  show_form_info(ch, "MYSTIC FORM", forms, sizeof(forms) / sizeof(forms[0]),
                 "Current Form", PRF_FLAGGED(ch, PRF_MYSTIC) ? "Mystic" : "None",
                 "To revert, use: mystic revert", TRUE);
  return;
}

/*------------------        Oozaru checks, no SSj in oozaru           -----------------*/

if (!str_cmp(arg,"powerup") && PRF_FLAGGED(ch, PRF_OOZARU)) {
  act("&15You can't go &14Mystic&15 while in oozaru form!!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

/*------------------Revert--------------*/

  if (!str_cmp(arg,"revert") && PRF_FLAGGED(ch, PRF_MYSTIC)) {
     REMOVE_BIT(PRF_FLAGS(ch), PRF_MYSTIC);

  MAX_HIT = number(10, 10);
  MAX_MANA = number(10, 10);
  MAX_MOVE = number(10, 10);

  GET_MAX_HIT(ch) = GET_MAX_HIT(ch) / MAX_HIT;
  GET_MAX_MANA(ch) = GET_MAX_MANA(ch) / MAX_MANA;
  GET_MAX_MOVE(ch) = GET_MAX_MOVE(ch) / MAX_MOVE;

  act("&15$n reverts from &14Mystic&15 form.&00", TRUE, ch, 0, 0, TO_ROOM);
  act("&15You revert from &14Mystic&15 form.&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"powerup") &&
    !IS_HALF_BREED(ch) && !IS_Human(ch) && !IS_Namek(ch)) {
  act("&15Only half-breeds, humans, and Nameks can attain &14Mystic&15 form!&00",
      TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

/*-------------------------------------------------------------------------------------*/
/*------------------------------------ Mystic -----------------------------------------*/
/*-------------------------------------------------------------------------------------*/

if (!str_cmp(arg,"powerup") && PRF_FLAGGED(ch, PRF_MYSTIC)) {
  act("&15Your already in &14Mystic&15 form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"powerup") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)<= 100000000) {
  act("&15You do not have the power to attain &14Mystic&15 form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if ((!str_cmp(arg,"powerup") && IS_saiyan(ch)) || (IS_HALF_BREED(ch) && PLR_FLAGGED(ch, PLR_trans1))) {
 act("&15What do you want to do, blow up the universe?!  You can't go &14Mystic&15 in &11SSJ&15 form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;

  }

if ((!str_cmp(arg,"powerup") && IS_saiyan(ch)) || (IS_HALF_BREED(ch) && PLR_FLAGGED(ch, PLR_trans1))) {
  act("&15What do you want to do, blow up the universe?!  You can't go &14Mystic&15 while transformed!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg,"powerup") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)>= 100000000) {
     if (begin_form_transform(ch, FORM_MYSTIC, 1)) return;
     SET_BIT(PRF_FLAGS(ch), PRF_MYSTIC);

  MAX_HIT = number(10, 10);
  MAX_MANA = number(10, 10);
  MAX_MOVE = number(10, 10);

  GET_MAX_HIT(ch) = GET_MAX_HIT(ch) * MAX_HIT;
  GET_MAX_MANA(ch) = GET_MAX_MANA(ch) * MAX_MANA;
  GET_MAX_MOVE(ch) = GET_MAX_MOVE(ch) * MAX_MOVE;

  act("&12$n&15 begins &13growling&15 as $s body starts &09glowing&00 &12blue&15. $n screams out as $e transforms.  $s eyes glaze over, as &12blue&15 energy bursts out from the ground, blinding you and everyone near you momentarily.  &12$n&15 has achieved &14Mystic&15 form!&00", TRUE, ch, 0, 0, TO_ROOM);

  act("&15You begin &13growling&15 as your body starts &09glowing&00 &12blue&15. You scream out as you transform.  Your eyes glaze over, as &12blue&15 energy burst out from the ground, blinding everyone near you momentarily. You have achieved &14Mystic&15 form!&00", TRUE, ch, 0, 0, TO_CHAR);

return;
  }


}
// END MYSTIC Transformation
// Begin Human Transformation
static ACMD(do_boost_impl)
{
    one_argument(argument, arg);
    if (!IS_Human(ch))
    {
      act("Boost is a Human-only transformation.", TRUE, ch, 0, 0, TO_CHAR);
      return;
    }
    else if (IS_Namek(ch) || IS_saiyan(ch) || IS_HALF_BREED(ch) || IS_BIODROID(ch) || IS_ANDROID(ch) || IS_MAJIN(ch) || IS_icer(ch))
    {
      act("You cannot achieve a boost as you have a transformation!", TRUE, ch, 0, 0, TO_CHAR);
      return;
    } 
   else if (!*argument)
    { 
  static const struct form_info forms[] = {
    {"Powerup", 800000, PLR_trans1}, {"Super", 4000000, PLR_trans2},
    {"Ultimate", 12000000, PLR_trans3}, {"Final", 50000000, PLR_trans4}
  };
  show_form_info(ch, "BOOST FORMS", forms, sizeof(forms) / sizeof(forms[0]),
                 "Current Form", NULL, NULL, TRUE);
  return;
}
/*------------------  Checks to see if already in that stage     -----------------*/

 if (!str_cmp(arg,"super") && !PLR_FLAGGED(ch, PLR_trans1)) {
  act("&15You can't go straight to that boost!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg, "ultimate") && !PLR_FLAGGED(ch, PLR_trans2)) {
  act("&15You can't go straight to that boost!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg, "final") && !PLR_FLAGGED(ch, PLR_trans3)) {
  act("&15You can't go straight to that boost!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

/*--------------------------------------------------------------------------------*/
// Reverting Table
const struct transformation_revert_stats boost_revert_table[] = {
	{ PLR_trans4, 4, 4, 2, 20, 0, 0, 0 },
	{ PLR_trans3, 4, 4, 2, 15, 0, 0, 0 },
	{ PLR_trans2, 3, 3, 2, 10, 0, 0, 0 },
	{ PLR_trans1, 2, 2, 2, 5, 0, 0, 0 },
};
  if (!str_cmp(arg,"revert")) {
    for (int i = 0; i < sizeof(boost_revert_table) / sizeof(boost_revert_table[0]); i++) {
      if (PLR_FLAGGED(ch, boost_revert_table[i].flag)) {
        const struct transformation_revert_stats *to =
            i + 1 < sizeof(boost_revert_table) / sizeof(boost_revert_table[0])
                ? &boost_revert_table[i + 1] : NULL;
        revert_form_stats(ch, &boost_revert_table[i], to, TRUE);
        send_form_revert_message(ch, to);
        return;
  }
} 
   act("You are not transformed!", TRUE, ch, 0, 0, TO_CHAR);
   return;
}
long long power_level = calculate_power_level(ch, FALSE);
// level, max_hit, max_mana, hitroll, damroll, max_powerlevel
if (!str_cmp(arg, "powerup")) {
	if (power_level >= 800000) {
  if (begin_form_transform(ch, FORM_BOOST, 1)) return;
  transform_boost(ch, 1, 2, 2, 5, 2, 800000);
  } else  {
			send_to_char("\r\n&15You do not have the power to obtain that form&00\r\n", ch);
	}
}
    else if
(!str_cmp(arg, "super")) {
	if (power_level >= 4000000) {
    if (begin_form_transform(ch, FORM_BOOST, 2)) return;
	transform_boost(ch, 2, 3, 3, 10, 2, 4000000);
        } else {
			send_to_char("\r\n&15You do not have the power to obtain that form&00\r\n", ch);
	}
}
            else if
(!str_cmp(arg, "ultimate")) {
	if (power_level >= 12000000) {
if (begin_form_transform(ch, FORM_BOOST, 3)) return;
transform_boost(ch, 3, 2, 2, 15, 2, 12000000);
} else {
	send_to_char("\r\n&15You do not have the power to obtain that form&00\r\n", ch);
	}
}
                else if
(!str_cmp(arg, "final")) {
	if (power_level >= 50000000) {
if (begin_form_transform(ch, FORM_BOOST, 4)) return;
transform_boost(ch, 4, 2, 2, 20, 2, 50000000);
                } else {
		send_to_char("\r\n&15You do not have the power to obtain that form&00\r\n", ch);
				}
			}
		}
// End Human Transformation
// Begin Super Namek Transfomration
static ACMD(do_snamek_impl)
{
	one_argument(argument, arg);
	if (!IS_Namek(ch))
	{
		act("You are not a Namekein!", TRUE, ch, 0, 0, TO_CHAR);
		return;
	}
	else if (!*argument && IS_Namek(ch))
	{
  static const struct form_info forms[] = {
    {"First", 1000000, PLR_trans1}, {"Second", 2000000, PLR_trans2},
    {"Third", 30000000, PLR_trans3}, {"Ultimate", 200000000, PLR_trans4}
  };
  show_form_info(ch, "NAMEK FORMS", forms, sizeof(forms) / sizeof(forms[0]),
                 "Current Form", NULL, NULL, TRUE);
  return;
}
//  Checks to see if already in that stage 
 if (!str_cmp(arg,"second") && !PLR_FLAGGED(ch, PLR_trans1)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
 if (!str_cmp(arg, "third") && !PLR_FLAGGED(ch, PLR_trans2)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
 if (!str_cmp(arg, "ultimate") && !PLR_FLAGGED(ch, PLR_trans3)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
	// Reverting Table
const struct transformation_revert_stats namek_revert_table[] = {
  { PLR_trans4, 4, 4, 2, 20, 2, 0, 0 },
  { PLR_trans3, 4, 4, 2, 15, 2, 0, 0 },
  { PLR_trans2, 3, 3, 2, 10, 2, 0, 0 },
  { PLR_trans1, 2, 2, 2, 5, 2, 0, 0 },
};
  if (!str_cmp(arg,"revert")) {
    for (int i = 0; i < sizeof(namek_revert_table) / sizeof(namek_revert_table[0]); i++) {
      if (PLR_FLAGGED(ch, namek_revert_table[i].flag)) {
        const struct transformation_revert_stats *to =
            i + 1 < sizeof(namek_revert_table) / sizeof(namek_revert_table[0])
                ? &namek_revert_table[i + 1] : NULL;
        revert_form_stats(ch, &namek_revert_table[i], to, TRUE);
        send_form_revert_message(ch, to);
        return;
  }
} 
   act("You are not transformed!", TRUE, ch, 0, 0, TO_CHAR);
   return;
}
long long power_level = calculate_power_level(ch, FALSE);
// level, max_hit, max_mana, hitroll, damroll, dex, max_powerlevel
if (!str_cmp(arg, "first")) {
    if (power_level >= 1000000) {
        if (begin_form_transform(ch, FORM_NAMEK, 1)) return;
        transform_namek(ch, 1, 2, 2, 5, 2, 2, 1000000);
    } else {
        send_to_char("\r\n&15You do not have the power to obtain that form.&00\r\n", ch);
    }
}
else if (!str_cmp(arg, "second")) {
    if (power_level >= 2000000) {
        if (begin_form_transform(ch, FORM_NAMEK, 2)) return;
        transform_namek(ch, 2, 3, 3, 10, 2, 2, 2000000);
    } else {
        send_to_char("\r\n&15You do not have the power to obtain that form.&00\r\n", ch);
    }
}
else if (!str_cmp(arg, "third")) {
    if (power_level >= 30000000) {
        if (begin_form_transform(ch, FORM_NAMEK, 3)) return;
        transform_namek(ch, 3, 2, 2, 15, 2, 2, 30000000);
    } else {
        send_to_char("\r\n&15You do not have the power to obtain that form.&00\r\n", ch);
    }
}
else if (!str_cmp(arg, "ultimate")) {
    if (power_level >= 200000000) {
        if (begin_form_transform(ch, FORM_NAMEK, 4)) return;
        transform_namek(ch, 4, 2, 2, 20, 2, 2, 200000000);
    } else {
        send_to_char("\r\n&15You do not have the power to obtain that form.&00\r\n", ch);
    }
  }
}
// End Super Namek Transfomration
// Begin Janemba Transformation
static ACMD(do_janemba_impl)
{
    one_argument(argument, arg);
    if ((!IS_demon(ch)))
    {
      act("Your not a Demon!", TRUE, ch, 0, 0, TO_CHAR);
      return;
    }
else if (!*argument)
{
  static const struct form_info forms[] = {
    {"First", 800000, PLR_trans1}, {"Second", 5000000, PLR_trans2},
    {"Third", 10000000, PLR_trans3}, {"Fourth", 25000000, PLR_trans4}
  };
  show_form_info(ch, "JANEMBA FORMS", forms, sizeof(forms) / sizeof(forms[0]),
                 "Current Form", NULL, NULL, TRUE);
  return;
}  
//  Checks to see if already in that stage 
 if (!str_cmp(arg,"second") && !PLR_FLAGGED(ch, PLR_trans1)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
 if (!str_cmp(arg, "third") && !PLR_FLAGGED(ch, PLR_trans2)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
 if (!str_cmp(arg, "fourth") && !PLR_FLAGGED(ch, PLR_trans3)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
	// Reverting Table
// flag, max_hit, max_mana, hitroll, damroll, dex
const struct transformation_revert_stats janemba_revert_table[] = {
  { PLR_trans4, 80000, 80000, 2, 20, 2, 0, 0 },
  { PLR_trans3, 35000, 35000, 2, 15, 2, 0, 0 },
  { PLR_trans2, 15000, 15000, 2, 10, 2, 0, 0 },
  { PLR_trans1, 5000, 5000, 2, 5, 2, 0, 0 },
};
  if (!str_cmp(arg,"revert")) {
    for (int i = 0; i < sizeof(janemba_revert_table) / sizeof(janemba_revert_table[0]); i++) {
      if (PLR_FLAGGED(ch, janemba_revert_table[i].flag)) {
        const struct transformation_revert_stats *to =
            i + 1 < sizeof(janemba_revert_table) / sizeof(janemba_revert_table[0])
                ? &janemba_revert_table[i + 1] : NULL;
        revert_form_stats(ch, &janemba_revert_table[i], to, FALSE);
        send_form_revert_message(ch, to);
        return;
  }
} 
   act("You are not transformed!", TRUE, ch, 0, 0, TO_CHAR);
   return;
}
long long power_level = calculate_power_level(ch, FALSE);
// level, max_hit, max_mana, hitroll, damroll, dex, max_powerlevel
if (!str_cmp(arg, "first")) {
    if (power_level >= 800000) {
        if (begin_form_transform(ch, FORM_DEMON, 1)) return;
        transform_janemba(ch, 1, 5000, 5000, 5, 2, 2, 800000);
    } else {
        send_to_char("\r\n&15You do not have the power to obtain that form.&00\r\n", ch);
    }
}
else if (!str_cmp(arg, "second")) {
    if (power_level >= 5000000) {
        if (begin_form_transform(ch, FORM_DEMON, 2)) return;
        transform_janemba(ch, 2, 15000, 15000, 10, 2, 2, 5000000);
    } else {
        send_to_char("\r\n&15You do not have the power to obtain that form.&00\r\n", ch);
    }
}
else if (!str_cmp(arg, "third")) {
    if (power_level >= 10000000) {
        if (begin_form_transform(ch, FORM_DEMON, 3)) return;
        transform_janemba(ch, 3, 35000, 35000, 15, 2, 2, 10000000);
		} else {
        send_to_char("\r\n&15You do not have the power to obtain that form.&00\r\n", ch);
    }
}
else if (!str_cmp(arg, "fourth")) {
    if (power_level >= 25000000) {
        if (begin_form_transform(ch, FORM_DEMON, 4)) return;
        transform_janemba(ch, 4, 80000, 80000, 20, 2, 2, 25000000);
    } else {
        send_to_char("\r\n&15You do not have the power to obtain that form.&00\r\n", ch);
    }
  }
}
// End Super janemba Transfomration
// Begin ICER Transformation
static ACMD(do_transform_impl)
{
    one_argument(argument, arg);
    if (!IS_icer(ch))
    {
      act("Your not an icer!", TRUE, ch, 0, 0, TO_CHAR);
      return;
    } 
   else if (!*argument && IS_icer(ch))
   {
  static const struct form_info forms[] = {
    {"First", 800000, PLR_trans1}, {"Second", 1600000, PLR_trans2},
    {"Third", 3500000, PLR_trans3}, {"Fourth", 50000000, PLR_trans4},
    {"Gold", 1000000000, PLR_trans5}
  };
  show_form_info(ch, "ICER FORMS", forms, sizeof(forms) / sizeof(forms[0]),
                 "Current Form", NULL, NULL, TRUE);
  return;
}    
  /*------------------  Checks to see if already in that stage     -----------------*/

if (!str_cmp(arg,"second") && !PLR_FLAGGED(ch, PLR_trans1)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"third") && !PLR_FLAGGED(ch, PLR_trans2)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"fourth") && !PLR_FLAGGED(ch, PLR_trans3)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
if (!str_cmp(arg,"gold") && !PLR_FLAGGED(ch, PLR_trans4)) {
    act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
}
/*--------------------------------------------------------------------------------*/
// Reverting Table
const struct transformation_revert_stats icer_revert_table[] = {
    { PLR_trans5, 8, 8, 2, 20, 0, 0, 0 },
    { PLR_trans4, 4, 4, 2, 20, 0, 0, 0 },
	{ PLR_trans3, 4, 4, 2, 15, 0, 0, 0 },
	{ PLR_trans2, 3, 3, 2, 10, 0, 0, 0 },
	{ PLR_trans1, 2, 2, 2, 5, 0, 0, 0 },
};
  if (!str_cmp(arg,"revert")) {
    for (int i = 0; i < sizeof(icer_revert_table) / sizeof(icer_revert_table[0]); i++) {
      if (PLR_FLAGGED(ch, icer_revert_table[i].flag)) {
        const struct transformation_revert_stats *to =
            i + 1 < sizeof(icer_revert_table) / sizeof(icer_revert_table[0])
                ? &icer_revert_table[i + 1] : NULL;
        revert_form_stats(ch, &icer_revert_table[i], to, TRUE);
        send_form_revert_message(ch, to);
        return;
  }
} 
   act("You are not transformed!", TRUE, ch, 0, 0, TO_CHAR);
   return;
}
long long power_level = calculate_power_level(ch, FALSE);
// level, max_hit, max_mana, hitroll, damroll, max_powerlevel
if (!str_cmp(arg, "first")) {
	if (power_level >= 800000) {
  if (begin_form_transform(ch, FORM_ICER, 1)) return;
  transform_icer(ch, 1, 2, 2, 5, 2, 800000);
         act("&11$n&14 kneels over as they grow in a mass of energy and &12horns&14 protrude from the top of $s skull!&00", TRUE, ch, 0, 0, TO_ROOM);

  act("&14You kneel over as you grow to a large mass!&00", TRUE, ch, 0, 0, TO_CHAR);
  } else  {
			send_to_char("\r\n&15You do not have the power to obtain that form&00\r\n", ch);
	}
}
    else if
(!str_cmp(arg, "second")) {
	if (power_level >= 1600000) {
    if (begin_form_transform(ch, FORM_ICER, 2)) return;
	transform_icer(ch, 2, 3, 3, 10, 2, 1600000);
        } else {
			send_to_char("\r\n&15You do not have the power to obtain that form&00\r\n", ch);
	}
}
            else if
(!str_cmp(arg, "third")) {
	if (power_level >= 3500000) {
if (begin_form_transform(ch, FORM_ICER, 3)) return;
transform_icer(ch, 3, 2, 2, 15, 2, 3500000);
} else {
	send_to_char("\r\n&15You do not have the power to obtain that form&00\r\n", ch);
	}
}
                else if
(!str_cmp(arg, "fourth")) {
	if (power_level >= 50000000) {
if (begin_form_transform(ch, FORM_ICER, 4)) return;
transform_icer(ch, 4, 2, 2, 20, 2, 50000000);
                } else {
	send_to_char("\r\n&15You do not have the power to obtain that form&00\r\n", ch);
	}
}
    else if
(!str_cmp(arg, "gold")) {
	if (power_level >= 1000000000) {
if (begin_form_transform(ch, FORM_ICER, 5)) return;
transform_icer(ch, 5, 2, 2, 20, 2, 1000000000);
                } else {
    send_to_char("\r\n&15You do not have the power to obtain that form&00\r\n", ch);
        }
	}
}
// End ICER Transfomration
// Begin Android Transformation
ACMD(do_upgrade)	
{    
  int MAX_MANA = 0;
  int MAX_HIT = 0;

    one_argument(argument, arg);
   
   if (!IS_ANDROID(ch) && (GET_LEVEL(ch) >= 1)) {
    act("&15Only androids may aquire upgrades and upgrade information.&00", TRUE, ch, 0, 0, TO_CHAR);
    return;
     }
        
   if (!*argument && IS_ANDROID(ch)) {  
    static const struct form_info forms[] = {
      {"1.0", 800001, PLR_trans1}, {"2.0", 16000001, PLR_trans2},
      {"3.0", 32000001, PLR_trans3}, {"4.0", 64000001, PLR_trans4},
      {"5.0", 128000001, PLR_trans5}, {"6.0", 128050001, PLR_trans6}
    };
    show_form_info(ch, "ANDROID UPGRADES", forms, sizeof(forms) / sizeof(forms[0]),
                   "Highest Upgrade", NULL, "Use 'upgrade latest' for version information.", FALSE);
    return;
     }

   if (!str_cmp(arg, "revert")) {
     static const struct transformation_revert_stats upgrade_revert_table[] = {
       { PLR_trans6, 247000, 247000, 0, 0, 0, 0, 0 },
       { PLR_trans5, 47000, 47000, 0, 0, 0, 0, 0 },
       { PLR_trans4, 32000, 32000, 0, 0, 0, 0, 0 },
       { PLR_trans3, 21000, 21000, 0, 0, 0, 0, 0 },
       { PLR_trans2, 11500, 11500, 0, 0, 0, 0, 0 },
       { PLR_trans1, 5000, 5000, 0, 0, 0, 0, 0 }
     };
     int i;

     for (i = 0; i < sizeof(upgrade_revert_table) / sizeof(upgrade_revert_table[0]); i++) {
       if (PLR_FLAGGED(ch, upgrade_revert_table[i].flag)) {
         const struct transformation_revert_stats *to =
             i + 1 < sizeof(upgrade_revert_table) / sizeof(upgrade_revert_table[0])
                 ? &upgrade_revert_table[i + 1] : NULL;
         revert_form_stats(ch, &upgrade_revert_table[i], to, FALSE);
         if (to) {
           act("&15You revert to your previous upgrade level.&00", FALSE, ch, 0, 0, TO_CHAR);
           act("&09$n reverts to $s previous upgrade level.&00", TRUE, ch, 0, 0, TO_ROOM);
         } else {
           act("&15You return to your base configuration.&00", FALSE, ch, 0, 0, TO_CHAR);
           act("&09$n returns to $s base configuration.&00", TRUE, ch, 0, 0, TO_ROOM);
         }
         return;
       }
     }
     send_to_char("You have no upgrades to revert.\r\n", ch);
     return;
   }

 if (!str_cmp(arg,"1.0") && PLR_FLAGGED(ch, PLR_trans1)) {
  act("&15You have already upgraded to version 1.0!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"1.0") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)<= 800000) {
  act("&15You are not ready to upgrade yet!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  } 

 if (!str_cmp(arg,"1.0") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)>= 800000) {
     SET_BIT(PLR_FLAGS(ch), PLR_trans1);
     
  MAX_HIT = number(5000, 5000);
  MAX_MANA = number(5000, 5000);
  
  GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
  GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;
  
  act("&11$n&15 sits down and begins to reprogram theirself!&00", TRUE, ch, 0, 0, TO_ROOM);

  act("&15You sit down and reprogram yourself&15!&00", TRUE, ch, 0, 0, TO_CHAR);
return;
  }


if (!str_cmp(arg,"2.0") && PLR_FLAGGED(ch, PLR_trans2)) {
  act("&15You have already upgraded to version 2.0!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"2.0") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch) <= 16000000) {
  act("&15You are not ready to upgrade yet!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg,"2.0") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch) >= 16000000) {
     SET_BIT(PLR_FLAGS(ch), PLR_trans2);

 MAX_HIT = number(6500, 6500);
 MAX_MANA = number(6500, 6500);

 GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
 GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

  act("&11$n&15 sits down and begins to reprogram theirself!&00", TRUE, ch, 0, 0, TO_ROOM);

  act("&15You sit down and reprogram yourself&15!&00", TRUE, ch, 0, 0, TO_CHAR);
return;
  }

if (!str_cmp(arg,"3.0") && PLR_FLAGGED(ch, PLR_trans3)) {
  act("&15You have already upgraded to version 3.0!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"3.0") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch) <= 32000000) {
  act("&15You are not ready to upgrade yet!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg,"3.0") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch) >= 32000000) {
     SET_BIT(PLR_FLAGS(ch), PLR_trans3);

 MAX_HIT = number(9500, 9500);
 MAX_MANA = number(9500, 9500);

 GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
 GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

  act("&11$n&15 sits down and begins to reprogram theirself!&00", TRUE, ch, 0, 0, TO_ROOM);

  act("&15You sit down and reprogram yourself&15!&00", TRUE, ch, 0, 0, TO_CHAR);
return;
  }

if (!str_cmp(arg,"4.0") && PLR_FLAGGED(ch, PLR_trans4)) {
  act("&15You have already upgraded to version 4.0!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"4.0") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch) <= 64000000) {
  act("&15You are not ready to upgrade yet!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg,"4.0") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch) >= 64000000) {
     SET_BIT(PLR_FLAGS(ch), PLR_trans4);

 MAX_HIT = number(11000, 11000);
 MAX_MANA = number(11000, 11000);

 GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
 GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

  act("&11$n&15 sits down and begins to reprogram theirself!&00", TRUE, ch, 0, 0, TO_ROOM);

  act("&15You sit down and reprogram yourself&15!&00", TRUE, ch, 0, 0, TO_CHAR);
return;
  }

if (!str_cmp(arg,"5.0") && PLR_FLAGGED(ch, PLR_trans5)) {
  act("&15You have already upgraded to version 5.0!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"5.0") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch) <= 128000000) {
  act("&15You are not ready to upgrade yet!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg,"5.0") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch) >= 128000000) {
     SET_BIT(PLR_FLAGS(ch), PLR_trans5);

 MAX_HIT = number(15000, 15000);
 MAX_MANA = number(15000, 15000);

 GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
 GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

  act("&11$n&15 sits down and begins to reprogram theirself!&00", TRUE, ch, 0, 0, TO_ROOM);

  act("&15You sit down and reprogram yourself&15!&00", TRUE, ch, 0, 0, TO_CHAR);
return;
  }

if (!str_cmp(arg,"6.0") && PLR_FLAGGED(ch, PLR_trans6)) {
  act("&15You have already upgraded to version 6.0!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"6.0") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch) <= 128050000) {
  act("&15You are not ready to upgrade yet!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg,"6.0") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch) >= 128050000) {
     SET_BIT(PLR_FLAGS(ch), PLR_trans6);

 MAX_HIT = number(200000, 200000);
 MAX_MANA = number(200000, 200000);

 GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
 GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

  act("&11$n&15 sits down and begins to reprogram theirself!&00", TRUE, ch, 0, 0, TO_ROOM);

  act("&15You sit down and reprogram yourself&15!&00", TRUE, ch, 0, 0, TO_CHAR);
return;
  }
   if (!str_cmp(arg,"latest") && IS_ANDROID(ch)) {
    static const char *const lines[] = {"Latest available upgrade: 6.0"};
    show_upgrade_details(ch, lines, sizeof(lines) / sizeof(lines[0]));
    return;
   }
   
   if (!str_cmp(arg,"info") && IS_ANDROID(ch)) {
    static const char *const lines[] = {
      "Current Circuitry Version: 0.1a", "Mental Processing Speed: Basic",
      "Extra Damage Reduction Units: 0%", "Extra Ki Units: 0%",
      "Internal Sensors: Basic"
    };
    show_upgrade_details(ch, lines, sizeof(lines) / sizeof(lines[0]));
    return;
   }

   if (!str_cmp(arg,"minor") && IS_ANDROID(ch)) {
    static const char *const lines[] = {"Upgrades 1.0, 2.0, 3.0, 4.0, 5.0 and 6.0 are available."};
    show_upgrade_details(ch, lines, sizeof(lines) / sizeof(lines[0]));
    return;
   }
}
// End Android Transformation
// Begin Bio Android Transformation
static ACMD(do_perfection_impl)
 {

   int MAX_MANA = 0, MAX_HIT = 0;

     one_argument(argument, arg);

     if (!IS_BIODROID(ch))
     {
       act("You're not a bio-android!", TRUE, ch, 0, 0, TO_CHAR);
       return;
     }

 else if (!*argument)
     {
   static const struct form_info forms[] = {
     {"Hatch", 800001, PLR_trans1}, {"Imperfect", 10000002, PLR_trans2},
     {"Perfect", 40000004, PLR_trans3}, {"Super", 200000008, PLR_trans4}
   };
   show_form_info(ch, "PERFECTION FORMS", forms, sizeof(forms) / sizeof(forms[0]),
                  "Current Form", NULL, NULL, TRUE);
   return;
 }
 /*------------------  Checks to see if already in Morphing stage.   -----------------*/

 if (!str_cmp(arg,"imperfect") && !PLR_FLAGGED(ch, PLR_trans1)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg,"perfect") && !PLR_FLAGGED(ch, PLR_trans2)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg,"super") && !PLR_FLAGGED(ch, PLR_trans3)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
 /*-------------------------------------------------------------------------------------*/
 /*----------------------------------  Reverting  --------------------------------------*/

 const struct transformation_revert_stats perfection_revert_table[] = {
   { PLR_trans4, 80000, 80000, 0, 0, 0, 0, 0 },
   { PLR_trans3, 35000, 35000, 0, 0, 0, 0, 0 },
   { PLR_trans2, 15000, 15000, 0, 0, 0, 0, 0 },
   { PLR_trans1, 5000, 5000, 0, 0, 0, 0, 0 }
 };
 if (!str_cmp(arg, "revert")) {
   for (int i = 0; i < sizeof(perfection_revert_table) / sizeof(perfection_revert_table[0]); i++) {
     if (PLR_FLAGGED(ch, perfection_revert_table[i].flag)) {
       const struct transformation_revert_stats *to =
           i + 1 < sizeof(perfection_revert_table) / sizeof(perfection_revert_table[0])
               ? &perfection_revert_table[i + 1] : NULL;
       revert_form_stats(ch, &perfection_revert_table[i], to, FALSE);
       send_form_revert_message(ch, to);
       return;
     }
   }
 }

 else if (!str_cmp(arg,"reshell") && PLR_FLAGGED(ch, PLR_trans1)) {
     REMOVE_BIT(PLR_FLAGS(ch), PLR_trans1);

   MAX_HIT = number(5000, 5000);
   MAX_MANA = number(5000, 5000);

   GET_MAX_HIT(ch) = GET_MAX_HIT(ch) - MAX_HIT;
   GET_MAX_MANA(ch) = GET_MAX_MANA(ch) - MAX_MANA;
   act("&11$n&10 encloses $mself in a shell, &09reshelling&10 $mself!", TRUE, ch, 0, 0, TO_ROOM);
   act("&10You enclose yourself in a shell, &09reshelling&10 yourself!", TRUE, ch, 0, 0, TO_CHAR);
   return;
   }

 /*-------------------------------------------------------------------------------------*/
 /*--------------------------------- hatch!!!!!!! ------------------------------------- */
 /*-------------------------------------------------------------------------------------*/

 if (!str_cmp(arg,"hatch") && PLR_FLAGGED(ch, PLR_trans1)) {
   act("&10Your already past that metamorphosis!&00", TRUE, ch, 0, 0, TO_CHAR);
   return;
   }

 if (!str_cmp(arg,"hatch") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)<= 800000) {
   act("&10You do not yet have the strength to emerge!&00", TRUE, ch, 0, 0, TO_CHAR);
   return;
   }

  if (!str_cmp(arg,"hatch") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)>= 800000) {
      if (begin_form_transform(ch, FORM_BIODROID, 1)) return;
      SET_BIT(PLR_FLAGS(ch), PLR_trans1);

   MAX_HIT = number(5000, 5000);
   MAX_MANA = number(5000, 5000);

   GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
   GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

   act("&03$n's&02 hardened shell from $s &06larval&02 stage slowly splits open, revealing a thick, &03oozing&03 brown&02 fluid.  Out from the shell stands a newly born $n, ready to liquify your body for $s strength!&00", TRUE, ch, 0, 0, TO_ROOM);

   act("&03Your shell cracks down the back, and as you stand out of your hardned shell, the &02ooze&03 drips off your newly-made skin.  You hunger for the power and liquified innards of those of strength!&00", TRUE, ch, 0, 0, TO_CHAR);
 return;
   }

 /*-------------------------------------------------------------------------------------*/
 /*---------------------------------- imperfect  -------------------------------------- */
 /*-------------------------------------------------------------------------------------*/

 if (!str_cmp(arg,"imperfect") && PLR_FLAGGED(ch, PLR_trans2)) {
   act("&15Your already in that stage!", TRUE, ch, 0, 0, TO_CHAR);
   return;
   }

 if (!str_cmp(arg,"imperfect") && (GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch))/2 <= 5000000) {
   act("&15You have not yet gained enough power to change!&00", TRUE, ch, 0, 0, TO_CHAR);
   return;
   }

  if (!str_cmp(arg,"imperfect") && (GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch))/2>= 5000000) {
      if (begin_form_transform(ch, FORM_BIODROID, 2)) return;
      SET_BIT(PLR_FLAGS(ch), PLR_trans2);

   MAX_HIT = number(10000, 10000);
   MAX_MANA = number(10000, 10000);

   GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
   GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

   act("&10$n's body begins to change, as $s face becomes slightly more humanoid like, but still retaining many &09insectoid&10 aspects.&00", TRUE, ch, 0, 0, TO_ROOM);

   act("&10Your body grows and changes, becoming more humanoid, although you still retain many bug-like features.&00", TRUE, ch, 0, 0, TO_CHAR);
 return;
   }

 /*-------------------------------------------------------------------------------------*/
 /*--------------------------------- Perfection  -------------------------------------- */
 /*-------------------------------------------------------------------------------------*/

 if (!str_cmp(arg,"perfect") && PLR_FLAGGED(ch, PLR_trans3)) {
   act("&15Your already perfect!", TRUE, ch, 0, 0, TO_CHAR);
   return;
   }

 if (!str_cmp(arg,"perfect") && (GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch))/4<= 10000000) {
   act("&15You do not have the power to attain perfection!&00", TRUE, ch, 0, 0, TO_CHAR);
   return;
   }

  if (!str_cmp(arg,"perfect") && (GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch))/4>= 10000000) {
      if (begin_form_transform(ch, FORM_BIODROID, 3)) return;
      SET_BIT(PLR_FLAGS(ch), PLR_trans3);

   MAX_HIT = number(20000, 20000);
   MAX_MANA = number(20000, 20000);

   GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
   GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

   act("&10$n's body emits a terrible &15POWER&10 as the sky itself tears itself apart in terror of t$s &09horrid&11 strength&10!  $n has become perfect, $s face and voice very human-like, but body containing aspects of several warriors.&00", TRUE, ch, 0, 0, TO_ROOM);

   act("&10Your body emits a terrible &15POWER&10 as the sky itself tears itself apart in terror of your &09horrid&11 strength&10!  You have become perfect, your face and voice very human-like, but body containing aspects of several warriors.&00", TRUE, ch, 0, 0, TO_CHAR);
 return;
   }


 /*-------------------------------------------------------------------------------------*/
 /*--------------------------------- SuperPerfec -------------------------------------- */
 /*-------------------------------------------------------------------------------------*/

 if (!str_cmp(arg,"super") && PLR_FLAGGED(ch, PLR_trans4)) {
   act("&15You're already in super perfect!&00", TRUE, ch, 0, 0, TO_CHAR);
   return;
   }

 if (!str_cmp(arg,"super") && (GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch))/8<= 25000000) {
   act("&15You do not have the power to attain super-perfection!&00", TRUE, ch, 0, 0, TO_CHAR);
   return;
   }

  if (!str_cmp(arg,"super") && (GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch))/8>= 25000000) {
      if (begin_form_transform(ch, FORM_BIODROID, 4)) return;
      SET_BIT(PLR_FLAGS(ch), PLR_trans4);

  MAX_HIT = number(45000, 45000);
  MAX_MANA = number(45000, 45000);

  GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
  GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

   act("&11$n &10smirks as $s terrible power makes the planet shudder, seeming ready to burst from the sheer &09strength&10 $n is pulsating with!  The ground cracks under $s feet, and $s body becomes impossibly strong.&00", TRUE, ch, 0, 0, TO_ROOM);

   act("&11You &10smirk as your terrible power makes the planet shudder, seeming ready to burst from the sheer &09strength&10 you are pulsating with!  The ground cracks under your feet, and your body becomes impossibly strong.  Who can defeat you, the &11perfect&10 entity?&00", TRUE, ch, 0, 0, TO_CHAR);
 return;
  }

}
// End Bio Android Transfomration
// Begin Majin Transformation
static ACMD(do_majinmorph_impl)
{

  int MAX_MANA = 0, MAX_HIT = 0;

    one_argument(argument, arg);

    if ((!IS_MAJIN(ch)))
    {
      act("Your not a Majin!", TRUE, ch, 0, 0, TO_CHAR);
      return;
    }
   else if (!*argument)
    {
  static const struct form_info forms[] = {
    {"Good", 800001, PLR_trans1}, {"Evil", 5000001, PLR_trans2},
    {"Super", 10000001, PLR_trans3}, {"Panks", 25000001, PLR_trans4}
  };
  show_form_info(ch, "MAJIN FORMS", forms, sizeof(forms) / sizeof(forms[0]),
                 "Current Form", NULL, NULL, TRUE);
  return;
}
/*------------------  Checks to see if already in that stage if ssj   -----------------*/


if (!str_cmp(arg,"evil") && !PLR_FLAGGED(ch, PLR_trans1)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"super") && !PLR_FLAGGED(ch, PLR_trans2)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"panks") && !PLR_FLAGGED(ch, PLR_trans3)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
/*-------------------------------------------------------------------------------------*/
/*----------------------------------  Reverting  --------------------------------------*/

const struct transformation_revert_stats majin_revert_table[] = {
  { PLR_trans4, 80000, 80000, 0, 0, 0, 0, 0 },
  { PLR_trans3, 35000, 35000, 0, 0, 0, 0, 0 },
  { PLR_trans2, 15000, 15000, 0, 0, 0, 0, 0 },
  { PLR_trans1, 5000, 5000, 0, 0, 0, 0, 0 }
};
if (!str_cmp(arg, "revert")) {
  for (int i = 0; i < sizeof(majin_revert_table) / sizeof(majin_revert_table[0]); i++) {
    if (PLR_FLAGGED(ch, majin_revert_table[i].flag)) {
      const struct transformation_revert_stats *to =
          i + 1 < sizeof(majin_revert_table) / sizeof(majin_revert_table[0])
              ? &majin_revert_table[i + 1] : NULL;
      revert_form_stats(ch, &majin_revert_table[i], to, FALSE);
      send_form_revert_message(ch, to);
      return;
    }
  }
}
/*-------------------------------------------------------------------------------------*/
/*--------------------------------------Good-------------------------------------------*/
/*-------------------------------------------------------------------------------------*/

if (!str_cmp(arg,"good") && PLR_FLAGGED(ch, PLR_trans1)) {
  act("&15Your already in the Good state!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"good") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)<= 800000) {
  act("&15You do not have the power to attain the Good form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg,"good") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)>= 800000) {
     if (begin_form_transform(ch, FORM_MAJIN, 1)) return;
     SET_BIT(PLR_FLAGS(ch), PLR_trans1);

  MAX_HIT = number(5000, 5000);
  MAX_MANA = number(5000, 5000);

  GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
  GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

  act("&09$n&13 transforms into $s Good state!", TRUE, ch, 0, 0, TO_ROOM);

  act("&13You transform into your Good state!", TRUE, ch, 0, 0, TO_CHAR);
return;
  }
/*-------------------------------------------------------------------------------------*/
/*--------------------------------------Evil-------------------------------------------*/
/*-------------------------------------------------------------------------------------*/

if (!str_cmp(arg,"evil") && PLR_FLAGGED(ch, PLR_trans2)) {
  act("&15Your already in the Evil state!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"evil") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)<= 5000000) {
  act("&15You do not have the power to attain the Evil form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg,"evil") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)>= 5000000) {
     if (begin_form_transform(ch, FORM_MAJIN, 2)) return;
     SET_BIT(PLR_FLAGS(ch), PLR_trans2);

  MAX_HIT = number(10000, 10000);
  MAX_MANA = number(10000, 10000);

  GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
  GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

   act("&09$n&13 transforms into $s Evil state!", TRUE, ch, 0, 0, TO_ROOM);

   act("&13You transform into your Evil state!", TRUE, ch, 0, 0, TO_CHAR);
return;
  }
/*-------------------------------------------------------------------------------------*/
/*--------------------------------------Super------------------------------------------*/
/*-------------------------------------------------------------------------------------*/

if (!str_cmp(arg,"super") && PLR_FLAGGED(ch, PLR_trans3)) {
  act("&15Your already in the Super form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"super") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)<= 10000000) {
  act("&15You do not have the power to attain the Super form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg,"super") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)>= 10000000) {
     if (begin_form_transform(ch, FORM_MAJIN, 3)) return;
     SET_BIT(PLR_FLAGS(ch), PLR_trans3);

  MAX_HIT = number(20000, 20000);
  MAX_MANA = number(20000, 20000);

  GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
  GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

    act("&09$n&13 transforms into $s Super state!", TRUE, ch, 0, 0, TO_ROOM);

   act("&13You transform into your Super state!", TRUE, ch, 0, 0, TO_CHAR);
return;
  }
/*-------------------------------------------------------------------------------------*/
/*--------------------------------------Panks------------------------------------------*/
/*-------------------------------------------------------------------------------------*/

if (!str_cmp(arg,"panks") && PLR_FLAGGED(ch, PLR_trans4)) {
  act("&15Your already in the Panks form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

if (!str_cmp(arg,"panks") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)<= 25000000) {
  act("&15You do not have the power to attain the Panks form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg,"panks") && GET_STR(ch)*2+GET_MANA(ch)/4*GET_LEVEL(ch)+GET_DAMROLL(ch)>= 25000000) {
     if (begin_form_transform(ch, FORM_MAJIN, 4)) return;
     SET_BIT(PLR_FLAGS(ch), PLR_trans4);

  MAX_HIT = number(45000, 45000);
  MAX_MANA = number(45000, 45000);

  GET_MAX_HIT(ch) = GET_MAX_HIT(ch) + MAX_HIT;
  GET_MAX_MANA(ch) = GET_MAX_MANA(ch) + MAX_MANA;

    act("&09$n&13 transforms into $s Panks state!", TRUE, ch, 0, 0, TO_ROOM);

   act("&13You transform into your Panks state!", TRUE, ch, 0, 0, TO_CHAR);
return;
  }


}
// End Majin Transfomration

static void run_form_command(struct char_data *ch, char *argument, int cmd, int subcmd,
                             int family, void (*command)(struct char_data *, char *, int, int))
{
  int stage = ch->char_specials.pending_form_stage;
  int completing = ch->char_specials.completing_form &&
                   ch->char_specials.pending_form_family == family;
  int flag = form_stage_flag(stage);
  int was_active = family == FORM_MYSTIC ? PRF_FLAGGED(ch, PRF_MYSTIC) :
                   flag && PLR_FLAGGED(ch, flag);

  if (ch->char_specials.pending_ssj_transform && !ch->char_specials.completing_form &&
      argument && *argument) {
    send_to_char("You are still gathering power for your transformation.\r\n", ch);
    return;
  }
  sync_ssj_time(ch);
  command(ch, argument, cmd, subcmd);
  if (completing && !was_active &&
      (family == FORM_MYSTIC ? PRF_FLAGGED(ch, PRF_MYSTIC) :
       flag && PLR_FLAGGED(ch, flag))) {
    if (family != FORM_MYSTIC) {
      ch->player_specials->form_active_family = family;
      ch->player_specials->form_active_class = GET_CLASS(ch);
      ch->player_specials->form_mastery_dirty = 1;
    }
    send_form_message(ch, family, stage, 3);
  }
  sync_ssj_time(ch);
}

ACMD(do_mystic)
{ run_form_command(ch, argument, cmd, subcmd, FORM_MYSTIC, do_mystic_impl); }
ACMD(do_boost)
{ run_form_command(ch, argument, cmd, subcmd, FORM_BOOST, do_boost_impl); }
ACMD(do_snamek)
{ run_form_command(ch, argument, cmd, subcmd, FORM_NAMEK, do_snamek_impl); }
ACMD(do_janemba)
{ run_form_command(ch, argument, cmd, subcmd, FORM_DEMON, do_janemba_impl); }
ACMD(do_transform)
{ run_form_command(ch, argument, cmd, subcmd, FORM_ICER, do_transform_impl); }
ACMD(do_perfection)
{ run_form_command(ch, argument, cmd, subcmd, FORM_BIODROID, do_perfection_impl); }
ACMD(do_majinmorph)
{ run_form_command(ch, argument, cmd, subcmd, FORM_MAJIN, do_majinmorph_impl); }

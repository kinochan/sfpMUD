/* ************************************************************************
*   File: act.offensive.c                               Part of CircleMUD *
*  Usage: player-level commands of an offensive nature                    *
*                                                                         *
*  All rights reserved.  See license.doc for complete information.        *
*                                                                         *
*  Copyright (C) 1993, 94 by the Trustees of the Johns Hopkins University *
*  CircleMUD is based on DikuMUD, Copyright (C) 1990, 1991.               *
************************************************************************ */

#include "conf.h"
#include "sysdep.h"


#include "structs.h"
#include "utils.h"
#include "comm.h"
#include "interpreter.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "transformation.h"
#include "constants.h"
#include <limits.h>

/* extern variables */
extern struct room_data *world;
extern struct descriptor_data *descriptor_list;
extern int pk_allowed;
extern int top_of_world;

/* extern functions */
void raw_kill(struct char_data * ch, struct char_data * killer);
void check_killer(struct char_data * ch, struct char_data * vict);

void strength_training_action(struct char_data *ch, int strenuous)
{
  int *action_count;

  if (!ch || IS_NPC(ch) || !ch->player_specials ||
      ch->real_abils.str >= 100)
    return;

  if (strenuous) {
    action_count = &ch->player_specials->saved.strength_training_actions;
    if (*action_count < 0 || *action_count >= 100)
      *action_count = 0;
    (*action_count)++;
    if (*action_count < 100)
      return;
    *action_count = 0;
    if (number(1, 100) > 20)
      return;
  } else if (number(1, 10000) != 1) {
    return;
  }

  ch->real_abils.str++;
  affect_total(ch);
  send_to_char("Your strength increases!\r\n", ch);
}

/* local functions */
ACMD(do_assist);
ACMD(do_hit);
ACMD(do_kill);
ACMD(do_backstab);
ACMD(do_order);
ACMD(do_flee);
ACMD(do_sweep);
ACMD(do_rescue);
ACMD(do_kick);
ACMD(do_punch);
ACMD(do_tailwhip);
ACMD(do_knee);
ACMD(do_elbow);
ACMD(do_roundhouse);
ACMD(do_kamehame);
ACMD(do_bigbang);
ACMD(do_finalflash);
ACMD(do_choukame);
ACMD(do_disk);
ACMD(do_masenko);
ACMD(do_renzo);
ACMD(do_makanko);
ACMD(do_kishot);
ACMD(do_kikoho);
ACMD(do_dball);
ACMD(do_kousen);
ACMD(do_zanelb);
ACMD(do_hellf);

ACMD(do_kiblast);

static int technique_hit(const struct char_data *ch, int stat, int divisor)
{
  double amount;

  if (!IS_NPC(ch))
    return 1;
  amount = (double)GET_LEVEL(ch) * stat / divisor;
  if (amount >= INT_MAX)
    return INT_MAX;
  return amount <= 0 ? 0 : (int)amount;
}

static int parse_ki_direction(char *arg)
{
  int i;

  if (!arg || !*arg)
    return -1;
  for (i = 0; i < NUM_OF_DIRS; i++) {
    if (!str_cmp(arg, dirs[i]) || !str_cmp(arg, abbr_dirs[i]))
      return i;
  }
  return -1;
}

static struct char_data *resolve_ki_target(struct char_data *ch, char *argument,
                                           int max_range, int *direction,
                                           room_rnum *target_room)
{
  char dir_arg[MAX_INPUT_LENGTH], target_arg[MAX_INPUT_LENGTH];
  struct char_data *vict = NULL;
  room_rnum room;
  int dir, distance;

  *direction = -1;
  *target_room = ch->in_room;
  two_arguments(argument, dir_arg, target_arg);
  dir = parse_ki_direction(dir_arg);

  if (dir < 0)
    return get_char_room_vis(ch, dir_arg);

  *direction = dir;
  room = ch->in_room;
  for (distance = 1; distance <= max_range; distance++) {
    struct room_direction_data *exit_data;

    if (room < 0 || room > top_of_world)
      break;
    exit_data = world[room].dir_option[dir];
    if (!exit_data || exit_data->to_room == NOWHERE ||
        EXIT_FLAGGED(exit_data, EX_CLOSED))
      break;
    room = exit_data->to_room;
    *target_room = room;

    if (*target_arg) {
      vict = get_char_room(target_arg, room);
      if (vict && !CAN_SEE(ch, vict))
        vict = NULL;
    } else {
      for (vict = world[room].people; vict; vict = vict->next_in_room) {
        if (vict != ch && CAN_SEE(ch, vict) && GET_POS(vict) != POS_DEAD)
          break;
      }
    }
    if (vict)
      return vict;
  }

  *target_room = ch->in_room;
  *direction = -1;
  return NULL;
}

static const char *charged_ki_attack_name(int skill)
{
  switch (skill) {
  case SKILL_KAMEHAME: return "Kamehameha";
  case SKILL_CHOUKAME: return "Chou Kamehameha";
  case SKILL_BIGBANG: return "Big Bang Attack";
  case SKILL_FINALFLASH: return "Final Flash";
  case SKILL_MAKANKO: return "Makankosappo";
  case SKILL_KIBLAST: return "Ki Blast";
  default: return "Ki attack";
  }
}

static void alert_nearby_autosense(struct char_data *ch, int skill, int range)
{
  /* Where the attacker is, as seen by someone found in each direction. */
  static const char *source_dirs[NUM_OF_DIRS] = {
    "south", "west", "north", "east", "down", "up",
    "southwest", "southeast", "northwest", "northeast"
  };
  room_rnum line[NUM_OF_DIRS];
  int dir, distance;
  const char *attack_name = charged_ki_attack_name(skill);

  for (dir = 0; dir < NUM_OF_DIRS; dir++)
    line[dir] = ch->in_room;

  for (distance = 1; distance <= range; distance++) {
    for (dir = 0; dir < NUM_OF_DIRS; dir++) {
      struct room_direction_data *exit_data;
      struct char_data *observer;
      room_rnum room;

      if (line[dir] == NOWHERE)
        continue;
      exit_data = world[line[dir]].dir_option[dir];
      if (!exit_data || exit_data->to_room == NOWHERE ||
          EXIT_FLAGGED(exit_data, EX_CLOSED) ||
          exit_data->to_room == line[dir] ||
          exit_data->to_room == ch->in_room) {
        line[dir] = NOWHERE;
        continue;
      }
      room = line[dir] = exit_data->to_room;

      for (observer = world[room].people; observer; observer = observer->next_in_room) {
        if (!IS_NPC(observer) &&
            GET_SKILL(observer, SKILL_AUTOSENSE) &&
            !PRF_FLAGGED(observer, PRF_NOAUTOSENSE)) {
          sprintf(buf, "&15You sense %s gathering Ki for a &11%s&15, %d room%s to the &09%s&00.\r\n",
                  GET_NAME(ch), attack_name, distance, distance == 1 ? "" : "s",
                  source_dirs[dir]);
          send_to_char(buf, observer);
        }
      }
    }
  }
}

static void begin_charged_ki_attack(struct char_data *ch,
                                    struct char_data *vict, int skill,
                                    int cost, int pulses, int direction,
                                    room_rnum target_room, int range)
{
  if (ch->char_specials.pending_ki_skill) {
    send_to_char("You are already charging a Ki attack.\r\n", ch);
    return;
  }

  /* One extra tick for every room beyond the first. */
  if (direction >= 0) {
    room_rnum room = ch->in_room;
    int distance;

    for (distance = 1; distance <= range && room != target_room; distance++) {
      room = world[room].dir_option[direction]->to_room;
      if (distance > 1)
        pulses++;
    }
  }

  ch->char_specials.pending_ki_target = vict;
  ch->char_specials.pending_ki_skill = skill;
  ch->char_specials.pending_ki_source_room = ch->in_room;
  ch->char_specials.pending_ki_target_room = target_room;
  ch->char_specials.pending_ki_direction = direction;
  ch->char_specials.pending_ki_range = range;
  ch->char_specials.combat_wait = pulses;
  GET_MANA(ch) -= cost;
  if (!FIGHTING(ch))
    set_fighting(ch, vict);
  WAIT_STATE(ch, PULSE_VIOLENCE * pulses);
  if (skill == SKILL_KAMEHAME)
    send_to_char("You begin gathering Ki for a Kamehameha.\r\n \r\n\r\n Ka-me-ha-me-ha!", ch);
  else if (skill == SKILL_CHOUKAME)
    send_to_char("You begin gathering Ki for a Chou Kamehameha.\r\n", ch);
  else if (skill == SKILL_BIGBANG)
    send_to_char("You begin gathering Ki for a Big Bang Attack.\r\n", ch);
  else if (skill == SKILL_FINALFLASH)
    send_to_char("You begin gathering Ki for a Final Flash.\r\n", ch);
  else if (skill == SKILL_MAKANKO)
    send_to_char("You begin gathering Ki for a Makankosappo.\r\n", ch);
  else
    send_to_char("You begin gathering Ki for a Ki Blast.\r\n", ch);
  act("$n begins gathering Ki for an attack.", TRUE, ch, 0, 0, TO_ROOM);
  alert_nearby_autosense(ch, skill, range);
}

void cancel_charged_ki_attack(struct char_data *ch)
{
  if (!ch || !ch->char_specials.pending_ki_skill)
    return;

  ch->char_specials.pending_ki_target = NULL;
  ch->char_specials.pending_ki_skill = 0;
  ch->char_specials.pending_ki_source_room = NOWHERE;
  ch->char_specials.pending_ki_target_room = NOWHERE;
  ch->char_specials.pending_ki_direction = -1;
  ch->char_specials.pending_ki_range = 0;
  ch->char_specials.combat_wait = 0;
}

static void release_charged_ki_attack(struct char_data *ch)
{
  struct char_data *vict = ch->char_specials.pending_ki_target;
  int skill = ch->char_specials.pending_ki_skill;
  room_rnum source_room = ch->char_specials.pending_ki_source_room;
  room_rnum target_room = ch->char_specials.pending_ki_target_room;
  int direction = ch->char_specials.pending_ki_direction;
  int range = ch->char_specials.pending_ki_range;
  int divisor, percent, prob;

  cancel_charged_ki_attack(ch);
  if (!vict || ch->in_room != source_room ||
      vict->in_room != target_room || GET_POS(vict) == POS_DEAD) {
    send_to_char("Your target is no longer here; your Ki attack dissipates.\r\n",
                 ch);
    return;
  }

  if (direction >= 0) {
    room_rnum room = source_room;
    int distance;
    char message[128];

    snprintf(message, sizeof(message),
             "&15A &11%s&15 streaks through the room.&00\r\n",
             charged_ki_attack_name(skill));
    for (distance = 1; distance <= range && room != target_room; distance++) {
      struct room_direction_data *exit_data = world[room].dir_option[direction];
      if (!exit_data || exit_data->to_room == NOWHERE ||
          EXIT_FLAGGED(exit_data, EX_CLOSED))
        break;
      room = exit_data->to_room;
      send_to_room(message, room);
    }
  }

  divisor = skill == SKILL_KAMEHAME ? 10 :
            skill == SKILL_BIGBANG ? 32 :
            skill == SKILL_FINALFLASH ? 28 :
            skill == SKILL_MAKANKO ? 25 :
            skill == SKILL_CHOUKAME ? 1 : 5;
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);
  prob = GET_SKILL(ch, skill);
  damage(ch, vict, percent > prob ? 0 : technique_hit(ch, GET_UBS(ch), divisor),
         skill);
}

int advance_charged_ki_attack(struct char_data *ch)
{
  if (!ch->char_specials.pending_ki_skill)
    return FALSE;

  if (ch->char_specials.combat_wait > 0)
    ch->char_specials.combat_wait--;
  if (ch->char_specials.combat_wait == 0)
    release_charged_ki_attack(ch);

  return TRUE;
}

ACMD(do_assist)
{
  struct char_data *helpee, *opponent;

  if (FIGHTING(ch)) {
    send_to_char("You're already fighting!  How can you assist someone else?\r\n", ch);
    return;
  }
  one_argument(argument, arg);

  if (!*arg)
    send_to_char("Whom do you wish to assist?\r\n", ch);
  else if (!(helpee = get_char_room_vis(ch, arg)))
    send_to_char(NOPERSON, ch);
  else if (helpee == ch)
    send_to_char("You can't help yourself any more than this!\r\n", ch);
  else {
    /*
     * Hit the same enemy the person you're helping is.
     */
    if (FIGHTING(helpee))
      opponent = FIGHTING(helpee);
    else
      for (opponent = world[ch->in_room].people;
	   opponent && (FIGHTING(opponent) != helpee);
	   opponent = opponent->next_in_room)
		;

    if (!opponent)
      act("But nobody is fighting $M!", FALSE, ch, 0, helpee, TO_CHAR);
    else if (!CAN_SEE(ch, opponent))
      act("You can't see who is fighting $M!", FALSE, ch, 0, helpee, TO_CHAR);
    else if (!pk_allowed && !IS_NPC(opponent))	/* prevent accidental pkill */
      act("Use 'murder' if you really want to attack $N.", FALSE,
	  ch, 0, opponent, TO_CHAR);
    else {
      send_to_char("You join the fight!\r\n", ch);
      act("$N assists you!", 0, helpee, 0, ch, TO_CHAR);
      act("$n assists $N.", FALSE, ch, 0, helpee, TO_NOTVICT);
      hit(ch, opponent, TYPE_UNDEFINED);
    }
  }
}


ACMD(do_hit)
{
  struct char_data *vict;

  one_argument(argument, arg);

  if (!*arg)
    send_to_char("Hit who?\r\n", ch);
  else if (!(vict = get_char_room_vis(ch, arg)))
    send_to_char("They don't seem to be here.\r\n", ch);
  else if (vict == ch) {
    send_to_char("You hit yourself...OUCH!.\r\n", ch);
    act("$n hits $mself, and says OUCH!", FALSE, ch, 0, vict, TO_ROOM);
  } else if (AFF_FLAGGED(ch, AFF_MAJIN) && (ch->master == vict))
    act("$N is just such a good friend, you simply can't hit $M.", FALSE, ch, 0, vict, TO_CHAR);
  else {
    if (!pk_allowed) {
      if (!IS_NPC(vict) && !IS_NPC(ch)) {
	if (subcmd != SCMD_MURDER) {
	  send_to_char("Use 'murder' to hit another player.\r\n", ch);
	  return;
	} else {
	  check_killer(ch, vict);
	}
      }
      if (AFF_FLAGGED(ch, AFF_MAJIN) && !IS_NPC(ch->master) && !IS_NPC(vict))
	return;			/* you can't order a MAJINed pet to attack a
				 * player */
    }
    if ((GET_POS(ch) == POS_STANDING) && (vict != FIGHTING(ch))) {
      hit(ch, vict, TYPE_UNDEFINED);
      WAIT_STATE(ch, PULSE_VIOLENCE + 2);
    } else
      send_to_char("You do the best you can!\r\n", ch);
  }
}



ACMD(do_kill)
{
  struct char_data *vict;
  static const char *self_messages[] = {
    "You matter. You don't have to face this alone.\r\n",
    "If you're struggling, consider talking to someone you trust.\r\n",
    "It's okay to ask for help when you need it.\r\n",
    "Let's pause. There are people you can reach out to.\r\n",
    "Your mother or someone you trust may be able to help.\r\n",
    "Why? Do you need help?\r\n",
    "Someone cares about you. Please reach out.\r\n",
    "It's okay if asking for help feels hard.\r\n"
  };
  const size_t message_count = sizeof(self_messages) / sizeof(self_messages[0]);

  if (!IS_NPC(ch)) {
    one_argument(argument, arg);
    if (*arg && get_char_room_vis(ch, arg) == ch) {
      unsigned int *next = &ch->player_specials->self_kill_message;
      send_to_char(self_messages[*next % message_count], ch);
      *next = (*next + 1) % message_count;
      return;
    }
  }
  if ((GET_LEVEL(ch) < LVL_IMPL) || IS_NPC(ch)) {
    do_hit(ch, argument, cmd, subcmd);
    return;
  }
  one_argument(argument, arg);

  if (!*arg) {
    send_to_char("Kill who?\r\n", ch);
  } else {
    if (!(vict = get_char_room_vis(ch, arg)))
      send_to_char("They aren't here.\r\n", ch);
    else if (ch == vict)
      send_to_char("Your mother would be so sad.. :(\r\n", ch);
    else {
      act("You chop $M to pieces!  Ah!  The blood!", FALSE, ch, 0, vict, TO_CHAR);
      act("$N chops you to pieces!", FALSE, vict, 0, ch, TO_CHAR);
      act("$n brutally slays $N!", FALSE, ch, 0, vict, TO_NOTVICT);
      raw_kill(vict, ch);
    }
  }
}



ACMD(do_backstab)
{
  struct char_data *vict;
  int percent, prob;

  one_argument(argument, buf);

  if (!(vict = get_char_room_vis(ch, buf))) {
    send_to_char("Backstab who?\r\n", ch);
    return;
  }
  if (vict == ch) {
    send_to_char("How can you SWIFTNESS up on yourself?\r\n", ch);
    return;
  }
  if (!GET_EQ(ch, WEAR_WIELD)) {
    send_to_char("You need to wield a weapon to make it a success.\r\n", ch);
    return;
  }
  if (GET_OBJ_VAL(GET_EQ(ch, WEAR_WIELD), 3) != TYPE_PIERCE - TYPE_HIT) {
    send_to_char("Only piercing weapons can be used for backstabbing.\r\n", ch);
    return;
  }
  if (FIGHTING(vict)) {
    send_to_char("You can't backstab a fighting person -- they're too alert!\r\n", ch);
    return;
  }

  if (MOB_FLAGGED(vict, MOB_AWARE)) {
    act("You notice $N lunging at you!", FALSE, vict, 0, ch, TO_CHAR);
    act("$e notices you lunging at $m!", FALSE, vict, 0, ch, TO_VICT);
    act("$n notices $N lunging at $m!", FALSE, vict, 0, ch, TO_NOTVICT);
    hit(vict, ch, TYPE_UNDEFINED);
    return;
  }

  percent = number(1, 101);	/* 101% is a complete failure */
  prob = GET_SKILL(ch, SKILL_BACKSTAB);

  if (AWAKE(vict) && (percent > prob))
    damage(ch, vict, 0, SKILL_BACKSTAB);
  else
    hit(ch, vict, SKILL_BACKSTAB);
}



ACMD(do_order)
{
  char name[MAX_INPUT_LENGTH], message[MAX_INPUT_LENGTH];
  bool found = FALSE;
  int org_room;
  struct char_data *vict;
  struct follow_type *k;

  half_chop(argument, name, message);

  if (!*name || !*message)
    send_to_char("Order who to do what?\r\n", ch);
  else if (!(vict = get_char_room_vis(ch, name)) && !is_abbrev(name, "followers"))
    send_to_char("That person isn't here.\r\n", ch);
  else if (ch == vict)
    send_to_char("You obviously suffer from skitzofrenia.\r\n", ch);

  else {
    if (AFF_FLAGGED(ch, AFF_MAJIN)) {
      send_to_char("Your superior would not aprove of you giving orders.\r\n", ch);
      return;
    }
    if (vict) {
      sprintf(buf, "$N orders you to '%s'", message);
      act(buf, FALSE, vict, 0, ch, TO_CHAR);
      act("$n gives $N an order.", FALSE, ch, 0, vict, TO_ROOM);

      if ((vict->master != ch) || !AFF_FLAGGED(vict, AFF_MAJIN))
	act("$n has an indifferent look.", FALSE, vict, 0, 0, TO_ROOM);
      else {
	send_to_char(OK, ch);
	command_interpreter(vict, message);
      }
    } else {			/* This is order "followers" */
      sprintf(buf, "$n issues the order '%s'.", message);
      act(buf, FALSE, ch, 0, vict, TO_ROOM);

      org_room = ch->in_room;

      for (k = ch->followers; k; k = k->next) {
	if (org_room == k->follower->in_room)
	  if (AFF_FLAGGED(k->follower, AFF_MAJIN)) {
	    found = TRUE;
	    command_interpreter(k->follower, message);
	  }
      }
      if (found)
	send_to_char(OK, ch);
      else
	send_to_char("Nobody here is a loyal subject of yours!\r\n", ch);
    }
  }
}



ACMD(do_flee)
{
  int i, attempt, loss;
  struct char_data *was_fighting;
  if (!PLR_FLAGGED(ch, PLR_LLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You have no legs!\r\n", ch);
     return;
}
  if (!PLR_FLAGGED(ch, PLR_RLEG) && PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("What are ya gunna do hop on one leg!?\r\n", ch);
     return;
}
  if (PLR_FLAGGED(ch, PLR_RLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("What are ya gunna do hop on one leg!?\r\n", ch);
     return;
     }
  if (GET_POS(ch) < POS_FIGHTING) {
    send_to_char("You are in pretty bad shape, unable to flee!\r\n", ch);
    return;
  }

  if (IS_AFFECTED(ch, AFF_MFROZEN)) {
    send_to_char("You would flee, but you can't move.\r\n", ch);
    return;
  }

  for (i = 0; i < 6; i++) {
    attempt = number(0, NUM_OF_DIRS - 1);	/* Select a random direction */
    if (CAN_GO(ch, attempt) &&
	!ROOM_FLAGGED(EXIT(ch, attempt)->to_room, ROOM_DEATH)) {
      act("$n panics, and attempts to flee!", TRUE, ch, 0, 0, TO_ROOM);
      was_fighting = FIGHTING(ch);
      if (do_simple_move(ch, attempt, TRUE)) {
	send_to_char("You flee head over heels.\r\n", ch);
	if (was_fighting && !IS_NPC(ch)) {
	  loss = GET_MAX_HIT(was_fighting) - GET_HIT(was_fighting);
	  loss *= GET_LEVEL(was_fighting);
	  gain_exp(ch, -loss);
	}
      } else {
	act("$n tries to flee, but can't!", TRUE, ch, 0, 0, TO_ROOM);
      }
      return;
    }
  }
  send_to_char("PANIC!  You couldn't escape!\r\n", ch);
}


ACMD(do_sweep)
{
  struct char_data *vict;
  int percent, prob;

  one_argument(argument, arg);
  if (!PLR_FLAGGED(ch, PLR_LLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You have no legs!\r\n", ch);
     return;
}
  if (!PLR_FLAGGED(ch, PLR_RLEG) && PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You only have one leg!\r\n", ch);
     return;
}
  if (PLR_FLAGGED(ch, PLR_RLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You only have one leg!\r\n", ch);
     return;
     }
  if (!GET_SKILL(ch, SKILL_SWEEP)) {
    send_to_char("You have no idea how.\r\n", ch);
    return;
  }
  if (ROOM_FLAGGED(IN_ROOM(ch), ROOM_PEACEFUL)) {
    send_to_char("This room just has such a peaceful, easy feeling...\r\n", ch);
    return;
  }
  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Sweep who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = number(1, 101);	/* 101% is a complete failure */
  prob = GET_SKILL(ch, SKILL_SWEEP);

  if (MOB_FLAGGED(vict, MOB_NOSWEEP))
    percent = 101;

  if (percent > prob) {
    damage(ch, vict, 0, SKILL_SWEEP);
    GET_POS(ch) = POS_SITTING;
  } else {
    if (damage(ch, vict, 1, SKILL_SWEEP) > 0) {	/* -1 = dead, 0 = miss */
      GET_POS(vict) = POS_SITTING;
      WAIT_STATE(vict, PULSE_VIOLENCE);
    }
  }
  WAIT_STATE(ch, PULSE_VIOLENCE * 2);
}


ACMD(do_rescue)
{
  struct char_data *vict, *tmp_ch;
  int percent, prob;

  one_argument(argument, arg);
  if (!PLR_FLAGGED(ch, PLR_LLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You have no legs!\r\n", ch);
     return;
}
  if (!PLR_FLAGGED(ch, PLR_RLEG) && PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You only have one leg!\r\n", ch);
     return;
}
  if (PLR_FLAGGED(ch, PLR_RLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You only have one leg!\r\n", ch);
     return;
     }
  if (!(vict = get_char_room_vis(ch, arg))) {
    send_to_char("Whom do you want to rescue?\r\n", ch);
    return;
  }
  if (vict == ch) {
    send_to_char("What about fleeing instead?\r\n", ch);
    return;
  }
  if (FIGHTING(ch) == vict) {
    send_to_char("How can you rescue someone you are trying to kill?\r\n", ch);
    return;
  }
  for (tmp_ch = world[ch->in_room].people; tmp_ch &&
       (FIGHTING(tmp_ch) != vict); tmp_ch = tmp_ch->next_in_room);

  if (!tmp_ch) {
    act("But nobody is fighting $M!", FALSE, ch, 0, vict, TO_CHAR);
    return;
  }
  if (!GET_SKILL(ch, SKILL_RESCUE))
    send_to_char("But you have no idea how!\r\n", ch);
  else {
    percent = number(1, 101);	/* 101% is a complete failure */
    prob = GET_SKILL(ch, SKILL_RESCUE);

    if (percent > prob) {
      send_to_char("You fail the rescue!\r\n", ch);
      return;
    }
    send_to_char("Banzai!  To the rescue...\r\n", ch);
    act("You are rescued by $N, you are confused!", FALSE, vict, 0, ch, TO_CHAR);
    act("$n heroically rescues $N!", FALSE, ch, 0, vict, TO_NOTVICT);

    if (FIGHTING(vict) == tmp_ch)
      stop_fighting(vict);
    if (FIGHTING(tmp_ch))
      stop_fighting(tmp_ch);
    if (FIGHTING(ch))
      stop_fighting(ch);

    set_fighting(ch, tmp_ch);
    set_fighting(tmp_ch, ch);

    WAIT_STATE(vict, 2 * PULSE_VIOLENCE);
  }

}



static void basic_attack(struct char_data *ch, char *argument, int attacktype)
{
  struct char_data *vict;
  int limbs = attacktype == TYPE_KICK ? PLR_LLEG | PLR_RLEG : PLR_LARM | PLR_RARM;

  if (!IS_NPC(ch) && !PLR_FLAGGED(ch, limbs)) {
    send_to_char(attacktype == TYPE_KICK ? "You have no legs!\r\n" :
                 "You have no arms!\r\n", ch);
    return;
  }
  one_argument(argument, arg);
  if (*arg)
    vict = get_char_room_vis(ch, arg);
  else
    vict = FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch)) ? FIGHTING(ch) : NULL;
  if (!vict) {
    send_to_char(attacktype == TYPE_KICK ? "Kick who?\r\n" : "Punch who?\r\n", ch);
    return;
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  if (AFF_FLAGGED(ch, AFF_MAJIN) && ch->master == vict) {
    act("$N is just such a good friend, you simply can't hit $M.", FALSE,
        ch, 0, vict, TO_CHAR);
    return;
  }
  if (!pk_allowed && !IS_NPC(vict)) {
    if (!IS_NPC(ch)) {
      send_to_char("Use 'murder' to hit another player.\r\n", ch);
      return;
    }
    if (AFF_FLAGGED(ch, AFF_MAJIN) && ch->master && !IS_NPC(ch->master))
      return;
  }
  hit(ch, vict, attacktype);
  WAIT_STATE(ch, PULSE_VIOLENCE);
}

ACMD(do_kick)
{
  basic_attack(ch, argument, TYPE_KICK);
}

ACMD(do_punch)
{
  basic_attack(ch, argument, TYPE_PUNCH);
}


ACMD(do_tailwhip)
{
  struct char_data *vict;
  int percent, prob;

  if (!PLR_FLAGGED(ch, PLR_TAIL)) {
     send_to_char("You don't have a tail!\r\n", ch);
     return;
     }
  if (!GET_SKILL(ch, SKILL_TAILWHIP)) {
    send_to_char("You don't know how!\r\n", ch);
    return;
  }
  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Tailwhip who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);	/* 101% is a complete
								 * failure */
  prob = GET_SKILL(ch, SKILL_TAILWHIP);

  if (percent > prob) {
    damage(ch, vict, 0, SKILL_TAILWHIP);
  } else
    damage(ch, vict, technique_hit(ch, GET_LBS(ch), 30), SKILL_TAILWHIP);
  WAIT_STATE(ch, PULSE_VIOLENCE * 2);
}

ACMD(do_knee)
{
  struct char_data *vict;
  int percent, prob;
  if (!PLR_FLAGGED(ch, PLR_LLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You have no legs!\r\n", ch);
     return;
}
  if (!PLR_FLAGGED(ch, PLR_RLEG) && PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You only have one leg!\r\n", ch);
     return;
}
  if (PLR_FLAGGED(ch, PLR_RLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You only have one leg!\r\n", ch);
     return;
     }
  if (!GET_SKILL(ch, SKILL_KNEE)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }
  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Knee who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);	/* 101% is a complete
								 * failure */
  prob = GET_SKILL(ch, SKILL_KNEE);

  if (percent > prob) {
    damage(ch, vict, 0, SKILL_KNEE);
  } else
    damage(ch, vict, technique_hit(ch, GET_LBS(ch), 40), SKILL_KNEE);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);
}

ACMD(do_elbow)
{
  struct char_data *vict;
  int percent, prob;
  if (!PLR_FLAGGED(ch, PLR_LLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You have no legs!\r\n", ch);
     return;
}
  if (!PLR_FLAGGED(ch, PLR_RLEG) && PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You only have one leg!\r\n", ch);
     return;
}
  if (PLR_FLAGGED(ch, PLR_RLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You only have one leg!\r\n", ch);
     return;
     }
  if (!GET_SKILL(ch, SKILL_ELBOW)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }
  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Elbow who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);	/* 101% is a complete
								 * failure */
  prob = GET_SKILL(ch, SKILL_ELBOW);

  if (percent > prob) {
    damage(ch, vict, 0, SKILL_ELBOW);
  } else
    damage(ch, vict, technique_hit(ch, GET_UBS(ch), 40), SKILL_ELBOW);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);
}

ACMD(do_roundhouse)
{
  struct char_data *vict;
  int percent, prob;
  if (!PLR_FLAGGED(ch, PLR_LLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You have no legs!\r\n", ch);
     return;
}
  if (!PLR_FLAGGED(ch, PLR_RLEG) && PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You only have one leg!\r\n", ch);
     return;
}
  if (PLR_FLAGGED(ch, PLR_RLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You only have one leg!\r\n", ch);
     return;
     }
  if (!GET_SKILL(ch, SKILL_ROUNDHOUSE)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }
  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Roundhouse who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);	/* 101% is a complete
								 * failure */
  prob = GET_SKILL(ch, SKILL_ROUNDHOUSE);

  if (percent > prob) {
    damage(ch, vict, 0, SKILL_ROUNDHOUSE);
  } else
    damage(ch, vict, technique_hit(ch, GET_LBS(ch), 10), SKILL_ROUNDHOUSE);
  WAIT_STATE(ch, PULSE_VIOLENCE * 4);
}

ACMD(do_kamehame)
{
  struct char_data *vict;
  room_rnum target_room;
  int direction;
  if (!PLR_FLAGGED(ch, PLR_LARM) || !PLR_FLAGGED(ch, PLR_RARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!GET_SKILL(ch, SKILL_KAMEHAME)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  if (GET_MANA(ch) < 100) {
     send_to_char("You don't have the Ki to do a Kamehameha!\r\n", ch);
     return;
  }

  vict = resolve_ki_target(ch, argument, 5, &direction, &target_room);
  if (!vict && FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch)))
    vict = FIGHTING(ch);
  if (!vict) {
    send_to_char("Kamehameha who?\r\n", ch);
    return;
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  begin_charged_ki_attack(ch, vict, SKILL_KAMEHAME, 100, 2,
                          direction, target_room, 5);
}

/*  if (percent > prob && GET_MANA(ch) >= 100) {
    damage(ch, vict, 0, SKILL_KAMEHAME);
  } else
    damage(ch, vict, GET_LEVEL(ch) * GET_UBS(ch) / 10, SKILL_KAMEHAME);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);
 act("&15Your &01ka&06me&04ha&06me&01ha&15 hits &12$N&15 full force!&00", FALSE, ch, 0, vict, TO_CHAR);
 act("&15You stagger as a &01ka&06me&04ha&06me&01ha&15 from &01$n&15 hits you!&00", FALSE, ch, 0, vict, TO_VICT);
 act("&01$n&15 blasts a &01ka&06me&04ha&06me&01ha&15 at &12$N&15 who staggers under the blow!&00", FALSE, ch, 0, vict, TO_ROOM);

GET_MANA(ch) = GET_MANA(ch) - 100;
}
*/

ACMD(do_bigbang)
{
  struct char_data *vict;
  room_rnum target_room;
  int direction;
  if (!PLR_FLAGGED(ch, PLR_LARM) || !PLR_FLAGGED(ch, PLR_RARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!GET_SKILL(ch, SKILL_BIGBANG)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  if (GET_MANA(ch) < 75) {
     send_to_char("You don't have the Ki to do a Big Bang Attack!\r\n", ch);
     return;
  }

  vict = resolve_ki_target(ch, argument, 6, &direction, &target_room);
  if (!vict && FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch)))
    vict = FIGHTING(ch);
  if (!vict) {
    send_to_char("Big Bang who?\r\n", ch);
    return;
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  begin_charged_ki_attack(ch, vict, SKILL_BIGBANG, 75, 2,
                          direction, target_room, 6);
}
/*
  if (percent > prob && GET_MANA(ch) >= 75) {
    damage(ch, vict, 0, SKILL_BIGBANG);
  } else
    damage(ch, vict, GET_LEVEL(ch) * GET_UBS(ch) / 32, SKILL_BIGBANG);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);
 act("&15Your &16Big Bang Attack! &15hits &12$N&15 full force!&00", FALSE, ch, 0, vict, TO_CHAR);
 act("&15You stagger as &01$n's&00 &16Big Bang Attack! hits you full force!&00", FALSE, ch, 0, vict, TO_VICT);
 act("&01$n&15 blasts a &16Big Bang Attack!&15 at &12$N&15 who staggers under the blow!&00", FALSE, ch, 0, vict, TO_ROOM);

GET_MANA(ch) = GET_MANA(ch) - 75;
}
*/

ACMD(do_finalflash)
{
  struct char_data *vict;
  room_rnum target_room;
  int direction;
if (!PLR_FLAGGED(ch, PLR_LARM) || !PLR_FLAGGED(ch, PLR_RARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!GET_SKILL(ch, SKILL_FINALFLASH)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  if (GET_MANA(ch) < 125) {
     send_to_char("You don't have the Ki to do a Final Flash!\r\n", ch);
     return;
  }

  vict = resolve_ki_target(ch, argument, 10, &direction, &target_room);
  if (!vict && FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch)))
    vict = FIGHTING(ch);
  if (!vict) {
    send_to_char("Final Flash who?\r\n", ch);
    return;
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  begin_charged_ki_attack(ch, vict, SKILL_FINALFLASH, 125, 3,
                          direction, target_room, 10);
}

/*  if (percent > prob && GET_MANA(ch) >= 125) {
    damage(ch, vict, 0, SKILL_FINALFLASH);
  } else
    damage(ch, vict, GET_LEVEL(ch) * GET_UBS(ch) / 28, SKILL_FINALFLASH);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);

GET_MANA(ch) = GET_MANA(ch) - 125;
}
*/


ACMD(do_choukame)
{
  struct char_data *vict;
  room_rnum target_room;
  int direction;
  if (!PLR_FLAGGED(ch, PLR_LARM) || !PLR_FLAGGED(ch, PLR_RARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!GET_SKILL(ch, SKILL_CHOUKAME)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  if (GET_MANA(ch) < 150) {
     send_to_char("You don't have the Ki to do a Chou Kamehameha!\r\n", ch);
	 return;
  }

  vict = resolve_ki_target(ch, argument, 8, &direction, &target_room);
  if (!vict && FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch)))
    vict = FIGHTING(ch);
  if (!vict) {
    send_to_char("Chou Kamehameha who?\r\n", ch);
    return;
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  begin_charged_ki_attack(ch, vict, SKILL_CHOUKAME, 150, 3,
                          direction, target_room, 8);
}


ACMD(do_disk)
{
  struct char_data *vict;
  int percent, prob;
  if (!PLR_FLAGGED(ch, PLR_LARM) && !PLR_FLAGGED(ch, PLR_LARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!GET_SKILL(ch, SKILL_DISK)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  if (GET_MANA(ch) < 75) {
     send_to_char("You don't have the Ki to do a Destructo Disk!\r\n", ch);
     return;
  }

  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Destructo Disk who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);  /* 101% is a complete
                                                                 * failure */
  prob = GET_SKILL(ch, SKILL_DISK);
  damage(ch, vict, percent > prob ? 0 : technique_hit(ch, GET_UBS(ch), 32),
         SKILL_DISK);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);
  GET_MANA(ch) -= 75;
}

/*
  if (percent > prob && GET_MANA(ch) >= 75) {
    damage(ch, vict, 0, SKILL_DISK);
  } else
    damage(ch, vict, GET_LEVEL(ch) * GET_UBS(ch) / 32, SKILL_DISK);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);
 act("&15You hit &12$N&15 with your &03destructo disk&15 dead on!&00", FALSE, ch, 0, vict, TO_CHAR);
 act("&15You are hit full force by &01$n&15's &03destructo disk&15!&00", FALSE, ch, 0, vict, TO_VICT);
 act("&12$N is hit by &01$n&15's &03destructo disk&15!&00", FALSE, ch, 0, vict, TO_ROOM);
GET_MANA(ch) = GET_MANA(ch) - 75;
}
*/

ACMD(do_masenko)
{
  struct char_data *vict;
  int percent, prob;
  if (!PLR_FLAGGED(ch, PLR_LARM) && !PLR_FLAGGED(ch, PLR_LARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!GET_SKILL(ch, SKILL_MASENKO)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  if (GET_MANA(ch) < 100) {
     send_to_char("You don't have the Ki to do a Masenko!\r\n", ch);
     return;
  }

  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Masenko who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);  /* 101% is a complete
                                                                 * failure */
  prob = GET_SKILL(ch, SKILL_MASENKO);

  if (percent > prob && GET_MANA(ch) >= 100) {
    damage(ch, vict, 0, SKILL_MASENKO);
  } else
    damage(ch, vict, technique_hit(ch, GET_UBS(ch), 30), SKILL_MASENKO);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);

GET_MANA(ch) = GET_MANA(ch) - 100;
}

ACMD(do_renzo)
{
  struct char_data *vict;
  int percent, prob;
  if (!PLR_FLAGGED(ch, PLR_LARM) && !PLR_FLAGGED(ch, PLR_LARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!GET_SKILL(ch, SKILL_RENZO)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  if (GET_MANA(ch) < 50) {
     send_to_char("You don't have the Ki to do a Renzokou Energy Dan!\r\n", ch);
     return;
  }

  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Renzokou Energy Dan who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);  /* 101% is a complete
                                                                 * failure */
  prob = GET_SKILL(ch, SKILL_RENZO);

  if (percent > prob && GET_MANA(ch) >= 50) {
    damage(ch, vict, 0, SKILL_RENZO);
  } else
    damage(ch, vict, technique_hit(ch, GET_UBS(ch), 35), SKILL_RENZO);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);

GET_MANA(ch) = GET_MANA(ch) - 50;
}
ACMD(do_makanko)
{
  struct char_data *vict;
  room_rnum target_room;
  int direction;
  if (!PLR_FLAGGED(ch, PLR_LARM) && !PLR_FLAGGED(ch, PLR_LARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!GET_SKILL(ch, SKILL_MAKANKO)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  if (GET_MANA(ch) < 150) {
     send_to_char("You don't have the Ki to do a Makankosappo!\r\n", ch);
     return;
  }

  vict = resolve_ki_target(ch, argument, 5, &direction, &target_room);
  if (!vict && FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch)))
    vict = FIGHTING(ch);
  if (!vict) {
    send_to_char("Makankosappo who?\r\n", ch);
    return;
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  begin_charged_ki_attack(ch, vict, SKILL_MAKANKO, 150, 1,
                          direction, target_room, 5);
}
ACMD(do_kishot)
{
  struct char_data *vict;
  int percent, prob;
  if (!PLR_FLAGGED(ch, PLR_LARM) && !PLR_FLAGGED(ch, PLR_LARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!GET_SKILL(ch, SKILL_KISHOT)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  if (GET_MANA(ch) < 25) {
     send_to_char("You don't have the Ki to do a Kishot!\r\n", ch);
     return;
  }
  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Kishot who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);  /* 101% is a complete failure */
  prob = GET_SKILL(ch, SKILL_KISHOT);
  damage(ch, vict, percent > prob ? 0 : technique_hit(ch, GET_UBS(ch), 38),
         SKILL_KISHOT);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);
  GET_MANA(ch) -= 25;
}
ACMD(do_kikoho)
{
  struct char_data *vict;
  int percent, prob;
  if (!PLR_FLAGGED(ch, PLR_LARM) && !PLR_FLAGGED(ch, PLR_LARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!PLR_FLAGGED(ch, PLR_RARM) && PLR_FLAGGED(ch, PLR_LARM)) {
     send_to_char("You only have one arm!\r\n", ch);
     return;
}
  if (PLR_FLAGGED(ch, PLR_RARM) && !PLR_FLAGGED(ch, PLR_LARM)) {
     send_to_char("You only have one arm!\r\n", ch);
     return;
     }
  if (!GET_SKILL(ch, SKILL_KIKOHO)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Kikoho who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);  /* 101% is a complete failure */
  prob = GET_SKILL(ch, SKILL_KIKOHO);

  if (percent > prob) {
    damage(ch, vict, 0, SKILL_KIKOHO);
  } else
    damage(ch, vict, technique_hit(ch, GET_UBS(ch), 15), SKILL_KIKOHO);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);

GET_HIT(ch) = GET_HIT(ch) - 10000;

}


ACMD(do_dball)
{
  struct char_data *vict;
  int percent, prob;
  if (!PLR_FLAGGED(ch, PLR_LARM) && !PLR_FLAGGED(ch, PLR_LARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}

  if (!GET_SKILL(ch, SKILL_DBALL)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  if (GET_MANA(ch) < 200) {
     send_to_char("You don't have the Ki to do a Death Ball!\r\n", ch);
     return;
  }

  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Death Ball who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);  /* 101% is a complete
                                                                 * failure */
  prob = GET_SKILL(ch, SKILL_DBALL);

  if (percent > prob) {
    damage(ch, vict, 0, SKILL_DBALL);
  } else
    damage(ch, vict, technique_hit(ch, GET_UBS(ch), 20), SKILL_DBALL);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);

GET_MANA(ch) = GET_MANA(ch) - 200;
}

ACMD(do_kousen)
{
  struct char_data *vict;
  int percent, prob;

  if (!GET_SKILL(ch, SKILL_KOUSEN)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  if (GET_MANA(ch) < 75) {
     send_to_char("You don't have the Ki to do a Kousengan!\r\n", ch);
     return;
  }

  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Kousengan who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);  /* 101% is a complete
                                                                 * failure */
  prob = GET_SKILL(ch, SKILL_KOUSEN);

  if (percent > prob) {
    damage(ch, vict, 0, SKILL_KOUSEN);
  } else
    damage(ch, vict, technique_hit(ch, GET_UBS(ch), 32), SKILL_KOUSEN);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);

GET_MANA(ch) = GET_MANA(ch) - 75;
}

ACMD(do_zanelb)
{
  struct char_data *vict;
  int percent, prob;
  if (!PLR_FLAGGED(ch, PLR_LARM) && !PLR_FLAGGED(ch, PLR_LARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!PLR_FLAGGED(ch, PLR_LLEG) && !PLR_FLAGGED(ch, PLR_LLEG)) {
     send_to_char("You have no legs!\r\n", ch);
     return;
}

  if (!GET_SKILL(ch, SKILL_ZANELB)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Zanzoken Elbow who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);  /* 101% is a complete failure */
  prob = GET_SKILL(ch, SKILL_ZANELB);

  if (percent > prob) {
    damage(ch, vict, 0, SKILL_ZANELB);
  } else
    damage(ch, vict, technique_hit(ch, GET_UBS(ch), 35), SKILL_ZANELB);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);

}


ACMD(do_hellf)
{
  struct char_data *vict;
  int percent, prob;
  if (!PLR_FLAGGED(ch, PLR_LARM) && !PLR_FLAGGED(ch, PLR_LARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!GET_SKILL(ch, SKILL_HELLF)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  one_argument(argument, arg);

  if (!(vict = get_char_room_vis(ch, arg))) {
    if (FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch))) {
      vict = FIGHTING(ch);
    } else {
      send_to_char("Hell's Flash who?\r\n", ch);
      return;
    }
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  percent = ((10 - (GET_AC(vict) / 10)) * 2) + number(1, 101);  /* 101% is a complete
                                                                 * failure */
  prob = GET_SKILL(ch, SKILL_HELLF);

  if (percent > prob) {
    damage(ch, vict, 0, SKILL_HELLF);
  } else
    damage(ch, vict, technique_hit(ch, GET_UBS(ch), 35), SKILL_HELLF);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);

}

ACMD(do_kiblast)
{
  struct char_data *vict;
  room_rnum target_room;
  int direction;
  if (!PLR_FLAGGED(ch, PLR_LARM) || !PLR_FLAGGED(ch, PLR_RARM)) {
     send_to_char("You have no arms!\r\n", ch);
     return;
}
  if (!GET_SKILL(ch, SKILL_KIBLAST)) {
    send_to_char("You don't know how to do that!\r\n", ch);
    return;
  }

  if (GET_MANA(ch) < 300) {
     send_to_char("You don't have the Ki to do a Ki Blast!\r\n", ch);
     return;
  }

  vict = resolve_ki_target(ch, argument, 3, &direction, &target_room);
  if (!vict && FIGHTING(ch) && IN_ROOM(ch) == IN_ROOM(FIGHTING(ch)))
    vict = FIGHTING(ch);
  if (!vict) {
    send_to_char("Ki Blast who?\r\n", ch);
    return;
  }
  if (vict == ch) {
    send_to_char("Aren't we funny today...\r\n", ch);
    return;
  }
  begin_charged_ki_attack(ch, vict, SKILL_KIBLAST, 300, 1,
                          direction, target_room, 3);
}

/*
  if (percent > prob && GET_MANA(ch) >= 300) {
    damage(ch, vict, 0, SKILL_KIBLAST);
  } else
    damage(ch, vict, GET_LEVEL(ch) * GET_UBS(ch) / 5, SKILL_KIBLAST);
  WAIT_STATE(ch, PULSE_VIOLENCE * 1);
 act("&15Your &11Ki Blast&00 hits &12$N&15 full force!&00", FALSE, ch, 0, vict, TO_CHAR);
 act("&15You stagger as a &11Ki Blast$00 from &01$n&15 hits you!&00", FALSE, ch, 0, vict, TO_VICT);
 act("&01$n&15 blasts a &11Ki Blast&00 at &12$N&15 who staggers under the blow!&00", FALSE, ch, 0, vict, TO_ROOM);

GET_MANA(ch) = GET_MANA(ch) - 300;
}
*/

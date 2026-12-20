ACMD(do_ssj)
{
int MAX_MANA = 0, MAX_HIT = 0, HITROLL = 0, DAMROLL = 0, DEX = 0, STR = 0, RAGE = 0;
int timer = time(NULL) + (long long int)((GET_STR(ch) * 2) + ((GET_MAX_MANA(ch) / 4) * GET_LEVEL(ch)) + GET_DAMROLL(ch)) / TIMER_DIVISOR;

    one_argument(argument, arg);
    if ((!IS_saiyan(ch)) && (!IS_HALF_BREED(ch)))
    {
      act("Your not part saiyan!", TRUE, ch, 0, 0, TO_CHAR);
      return;
    }
else if (!*argument)
{
  act("\r\n   &11Super Saiya-jin Forms&00", TRUE, ch, 0, 0, TO_CHAR);
  act(" &15Stage:   Power Level Required:", TRUE, ch, 0,0, TO_CHAR);
  act(" &10First  &09- &14100,000&00", TRUE, ch, 0, 0, TO_CHAR);
  act(" &10Second &09- &14450,000&00", TRUE, ch, 0, 0, TO_CHAR);
  act(" &10Third  &09- &142,200,000&00", TRUE, ch, 0, 0, TO_CHAR);
  act(" &10GOD    &09- &1414,150,000&00", TRUE, ch, 0, 0, TO_CHAR);
  act(" &10Blue   &09- &1446,500,000&00", TRUE, ch, 0, 0, TO_CHAR);
  act(" &09YOU MUST HAVE RAGE IN ORDER TO TRANSFORM&00", TRUE, ch, 0, 0, TO_CHAR);
// Show SSJ Form when typing SSJ
  int current_transformation_flag = has_any_transformation_flag(ch);
if (current_transformation_flag == PLR_trans1) {
  act("&11Super Saiya-jin&00", TRUE, ch, 0, 0, TO_CHAR);
} else if (current_transformation_flag == PLR_trans2) {
  act("&11Super Saiya-jin 2&00", TRUE, ch, 0, 0, TO_CHAR);
} else if (current_transformation_flag == PLR_trans3) {
  act("&11Super Saiya-jin 3&00", TRUE, ch, 0, 0, TO_CHAR);
} else if (current_transformation_flag == PLR_ssjg) {
  act("&11Super Saiya-jin&00 &09GOD&00", TRUE, ch, 0, 0, TO_CHAR);
} else if (current_transformation_flag == PLR_ssjBlue) {
  act("&11Super Saiya-jin&00 &10BLUE&00", TRUE, ch, 0, 0, TO_CHAR);
} else {
  act("&11You have not achieved any Super Saiya-jin form.&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
}
 // Oozaru checks - cannot transform while in oozaru form
  if (PRF_FLAGGED(ch, PRF_OOZARU)) {
    act("&15You can't transform into a Super Saiyan while in Oozaru form!&00", TRUE, ch, 0, 0, TO_CHAR);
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
if (!str_cmp(arg,"god") && !PLR_FLAGGED(ch, PLR_trans3)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
if (!str_cmp(arg,"blue") && !PLR_FLAGGED(ch, PLR_ssjg)) {
  act("&15You can't go straight to that form!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

// Reverting 2.0---------------------
struct ssj_revert_data {
  int flag;
  int max_hit;
  int max_mana;
  int hitroll;
  int damroll;
  int dex;
  int str;
  int rage;
};

const struct ssj_revert_data ssj_revert_table[] = {
  { PLR_ssjBlue, 4, 4, 25, 25, 0, 0, 0 },
  { PLR_ssjg, 2, 2, 20, 20, 0, 0, 0 },
  { PLR_trans3, 2, 2, 15, 15, 0, 0, 0 },
  { PLR_trans2, 3, 3, 10, 10, 0, 0, 0 },
  { PLR_trans1, 2, 2, 5, 5, 0, 0, 0 }
};
  if (!str_cmp(arg,"revert")) {
    // Revert from transformation
    for (int i = 0; i < sizeof(ssj_revert_table) / sizeof(ssj_revert_table[0]); i++) {
      if (PLR_FLAGGED(ch, ssj_revert_table[i].flag)) {
        REMOVE_BIT(PLR_FLAGS(ch), ssj_revert_table[i].flag);
        MAX_HIT = number(ssj_revert_table[i].max_hit, ssj_revert_table[i].max_hit);
        MAX_MANA = number(ssj_revert_table[i].max_mana, ssj_revert_table[i].max_mana);
        HITROLL = number(ssj_revert_table[i].hitroll, ssj_revert_table[i].hitroll);
        DAMROLL = number(ssj_revert_table[i].damroll, ssj_revert_table[i].damroll);
		DEX = number(ssj_revert_table[i].dex, ssj_revert_table[i].dex);
        STR = number(ssj_revert_table[i].str, ssj_revert_table[i].str);
		RAGE = number(ssj_revert_table[i].rage, ssj_revert_table[i].rage);
		GET_MAX_HIT(ch) = GET_MAX_HIT(ch) / MAX_HIT;
        GET_MAX_MANA(ch) = GET_MAX_MANA(ch) / MAX_MANA;
        GET_HITROLL(ch) = GET_HITROLL(ch) - HITROLL;
        GET_DAMROLL(ch) = GET_DAMROLL(ch) - DAMROLL;
		GET_DEX(ch) = GET_DEX(ch) - DEX;
		GET_STR(ch) = GET_STR(ch) - STR;
		GET_RAGE(ch) = GET_RAGE(ch) - RAGE;
//sprintf(buf, "$15%s takes a deep breath and exhales slowly as they power down and some of their rage subsides as they drop back a transform\r\n");
//act(buf, TRUE, ch, 0, 0, TO_ROOM);
act("&15You take a deep breath and exhales slowly as you power down and some of your rage subsides as you revert to an eariler form&00\r\n", TRUE, ch, 0, 0, TO_CHAR);
return;
      }
    }
   act("You are not transformed!", TRUE, ch, 0, 0, TO_CHAR);
    return;
  }
/*------------------   Super Saiyan Transfomrations -----------------------------------*/
void transform(struct char_data *ch, int level, int max_hit, int max_mana, int damroll, int hitroll, int dex, int str, int rage, int max_powerlevel) {
  char *name;
  int flag;
  // Check if the character is a half-breed and trying to go past SSJ 3
  if (IS_HALF_BREED(ch) && level > 3) {
    send_to_char("&15You can't go past &11Super Saiya-jin 3&00\r\n", ch);
    return;
  }
  if (IS_HALF_BREED(ch) && PRF_FLAGGED(ch, PRF_MYSTIC) && PLR_FLAGGED(ch, PLR_trans2)) {
   send_to_char("&15You can't go past &11Super Saiya-jin 2 &15while in &10Mystic &15form! You'll blow up the damn world!", ch);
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
struct transformation_attributes *get_transformation_attributes(struct char_data *ch);
struct transformation_attributes *attributes = get_transformation_attributes(ch);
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
      name = "&11Super Saiya-jin &09GOD&00";
      flag = PLR_ssjg;
      break;
    case 5:
      name = "&11Super Saiya-jin&12 Blue&00";
      flag = PLR_ssjBlue;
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
int power_level = ((GET_STR(ch) * 2) + ((GET_MANA(ch) / 4) * GET_LEVEL(ch)) + GET_DAMROLL(ch));
if (power_level < max_powerlevel) {
    sprintf(buf, "&15You do not have the power to attain that form of %s.&00\r\n", name);
    send_to_char(buf, ch);

    // Add debug information
	/*sprintf(buf, "&15Debug: Your power level: %u, Required power level: %u&00", power_level, max_powerlevel);
    send_to_char(buf, ch);*/

    return;
}
  if (GET_RAGE(ch) < rage) {
sprintf(buf, "&15You don't have the &09RAGE&15 to go %s!&00", name);
        send_to_char(buf, ch);
    return;
  }

  SET_BIT(PLR_FLAGS(ch), flag);

  GET_MAX_HIT(ch) *= max_hit;
  GET_MAX_MANA(ch) *= max_mana;
  GET_HITROLL(ch) += hitroll;
  GET_DAMROLL(ch) += damroll;
  GET_DEX(ch) += dex;

sprintf(buf, "&09%s&15 begins to transform into %s!&00\r\n", GET_NAME(ch), name);
        send_to_room(buf, ch->in_room);

sprintf(buf, "&15You begin to transform into %s!&00\r\n", name);
        send_to_char(buf, ch);

sprintf(buf, "&15The &10earth &12trembles &15and &12shakes&15 as someone transforms into %s!&00\r\n", name);
        send_to_all(buf);
// Debug Code
/*sprintf(buf, "Calculated power level: %u, Required power level: %d", power_level, max_powerlevel);
send_to_char(buf, ch);*/
// End Debug Code
}
// level, max_hit, max_mana, damroll, hitroll, dex, str, rage, max_powerlevel
if (!str_cmp(arg, "first")) {
  transform(ch, 1, 2, 2, 5, 5, 0, 0, 40, 100000);
  }
    else if
(!str_cmp(arg, "second")) {
transform(ch, 2, 3, 3, 10, 10, 0, 0, 50, 450000);
        }
            else if
(!str_cmp(arg, "third")) {
transform(ch, 3, 2, 2, 15, 15, 0, 0, 60, 2200000);
ch->ssj3_timer = timer;
// Add the debug message for SSJ3 transformation here
    char buf[MAX_STRING_LENGTH];
    sprintf(buf, "DEBUG: SSJ3 timer started. Timer value: %lld seconds.\r\n", (long long int)(ch->ssj3_timer - time(NULL)));
    send_to_char(buf, ch);
            }
                else if
(!str_cmp(arg, "god")) {
transform(ch, 4, 2, 2, 20, 20, 0, 0, 70, 14150000);
                }
			else if
(!str_cmp(arg, "blue")) {
transform(ch, 5, 4, 4, 25, 25, 0, 0, 80, 46500000);
                    }
};
// End SSJ Transfomration
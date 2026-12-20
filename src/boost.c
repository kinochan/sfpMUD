ACMD(do_boost)
{
 int MAX_MANA = 0, MAX_HIT = 0, HITROLL = 0, DAMROLL = 0;
    
    one_argument(argument, arg);
    if (IS_Namek(ch) || IS_saiyan(ch) || IS_HALF_BREED(ch) || IS_BIODROID(ch) || IS_ANDROID(ch) || IS_MAJIN(ch) || IS_icer(ch))
    {
      act("You cannot achieve a boost as you have a transformation!", TRUE, ch, 0, 0, TO_CHAR);
      return;
    } 
   else if (!*argument)
    { 
act("\r\n&11    Boost Forms&00&00", TRUE, ch, 0, 0, TO_CHAR);
act(" &15Stage:     Power Level Required:&00", TRUE, ch, 0, 0, TO_CHAR);
act(" &10First   &09-  &14800,000&00", TRUE, ch, 0, 0, TO_CHAR);
act(" &10Second  &09-  &144,000,000&00", TRUE, ch, 0, 0, TO_CHAR);
act(" &10Third   &09-  &1412,000,000&00", TRUE, ch, 0, 0, TO_CHAR);
act(" &10Fourth  &09-  &1450,000,000&00\r\n", TRUE, ch, 0, 0, TO_CHAR);
// Show current transformtion
 int current_transformation_flag = has_any_transformation_flag(ch);
if (current_transformation_flag == PLR_trans4) {
  act("&14Unlocked Boost Level 4&00", TRUE, ch, 0, 0, TO_CHAR);
} else if (current_transformation_flag == PLR_trans3) {
  act("&14Unlocked Boost Level 3&00", TRUE, ch, 0, 0, TO_CHAR);
} else if (current_transformation_flag == PLR_trans2) {
  act("&14Unlocked Boost Level 2&00", TRUE, ch, 0, 0, TO_CHAR);
} else if (current_transformation_flag == PLR_trans1) {
  act("&14Unlocked Boost Level 1&00", TRUE, ch, 0, 0, TO_CHAR);
} else {
  act("&15You have not achieved any unlocked potential&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }     
	}
/*------------------  Checks to see if already in that stage     -----------------*/

 if (!str_cmp(arg,"second") && !PLR_FLAGGED(ch, PLR_trans1)) {
  act("&15You can't go straight to that boost!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg, "third") && !PLR_FLAGGED(ch, PLR_trans1)) {
  act("&15You can't go straight to that boost!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

 if (!str_cmp(arg, "fourth") && !PLR_FLAGGED(ch, PLR_trans1)) {
  act("&15You can't go straight to that boost!&00", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }

/*--------------------------------------------------------------------------------*/
// Reverting Table
struct boost_revert_data {
	int flag;
	int max_hit;
	int max_mana;
	int hitroll;
	int damroll;
};
const struct boost_revert_data boost_revert_table[] = {
	{ PLR_trans4, 16, 16, 10, 10 },
	{ PLR_trans3, 8, 8, 6, 6 },
	{ PLR_trans2, 4, 4, 3, 3 }, 
	{ PLR_trans1, 2, 2, 1, 1 },
};
if (!str_cmp(arg, "revert")) {
	// Revert from transformation
	for (int i = 0; i < sizeof(boost_revert_table / sizeof(boost_revert_table[0]); i++ {
		if (PLR_FLAGGED(ch, boost_revert_table[i].flag)) {
			REMOVE_BIT(PLR>FLAGS(ch), boost_revert_table[i].flag);
			MAX_HIT = number(boost_revert_table[i].max_hit, boost_revert_table[i].max_hit);
			MAX_MANA = number(boost_revert_table[i].max_hit, boost_revert_table[i].max_mana);
			HITROLL = number(boost_revert_table[i].hitroll, boost_revert_table[i].hitroll);
			DAMROLL = number(boost_revert_table[i].damroll, boost_revert_table[i].damroll);
			GET_MAX_HIT(ch) = GET_MAX_HIT(ch) / MAX_HIT;
			GET_MAX_MANA(ch) = GET_MAX_MANA(ch) / MAX_MANA;
			GET_HITROLL(ch) = GET_HITROLL(ch) - HITROLL;
			GET_DAMROLL(ch) = GET_DAMROLL(ch) - DAMROLL;
act("&15You feel yourself weakening as you return to the normal form.&00\r\n", TRUE, ch, 0, 0, TO_CHAR);
  return;
  }
} 
   act("You are not transformed!", TRUE, ch, 0, 0, TO_CHAR);
   return;
}
// Boost Transformations
void transform(struct char_data *ch, int level, int max_hit, int max_)mana, int damroll, int hitroll, int max_powerlevel) {
	char *name;
	int flag;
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
    // Remove transformation flag 
   REMOVE_BIT(PLR_FLAGS(ch), prev_flag);
  }
}
swtich (level) {
	case 1:
		name = "&14Unloced Boost First Level&00";
		flag = PLR_trans1;
	break;
	case 2:
		name = "&14Unloced Boost Second Level&00";
		flag = PLR_trans2;
	break;
	case 3:
		name = "&14Unloced Boost Third Level&00";
		flag = PLR_trans3;
	break;
	case 4:
		name = "&14Unloced Boost Final Level&00";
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
int power_level = ((GET_STR(ch) * 2) + ((GET_MANA(ch) / 4) * GET_LEVEL(ch)) + GET_DAMROLL(ch));
if (power_level < max_powerlevel) {
    sprintf(buf, "&15You do not have the power to attain that form of %s.&00\r\n", name);
    send_to_char(buf, ch);

    // Add debug information
	/*sprintf(buf, "&15Debug: Your power level: %u, Required power level: %u&00", power_level, max_powerlevel);
    send_to_char(buf, ch);*/

    return;
}
 SET_BIT(PLR_FLAGS(ch), flag);

  GET_MAX_HIT(ch) *= max_hit;
  GET_MAX_MANA(ch) *= max_mana;
  GET_HITROLL(ch) += hitroll;
  GET_DAMROLL(ch) += damroll;
  
sprintf(buf, "&09%s&15 begins to burst with powerup as they boost into %s!&00\r\n", GET_NAME(ch), name);
        send_to_room(buf, ch->in_room);
sprintf(buf, "&15You begin to burts with poower as you boost into %s!&00\r\n", name);
        send_to_char(buf, ch);
sprintf(buf, "&15The &10earth &12trembles &15and &12shakes&15 as someone transforms into %s!&00\r\n", name);
        send_to_all(buf);
// Debug Code
sprintf(buf, "Calculated power level: %u, Required power level: %d", power_level, max_powerlevel);
send_to_char(buf, ch);
// End Debug Code
}
// level, max_hit, max_mana, damroll, hitroll, max_powerlevel
if (!str_cmp(arg, "first")) {
  transform(ch, 1, 2, 2, 1, 1, 800000);
  }
    else if
(!str_cmp(arg, "second")) {
transform(ch, 2, 2, 2, 2, 2, 450000);
        }
            else if
(!str_cmp(arg, "third")) {
transform(ch, 3, 2, 2, 3, 3, 4000000);
}
                else if
(!str_cmp(arg, "fourth")) {
transform(ch, 4, 2, 2, 4, 4, 12000000);
                }
};
// End Human Transformation
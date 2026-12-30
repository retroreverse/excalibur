/***************************************************************************
 *                                                                         *
 *   XCLTRAVL.C                                                            *
 *                                                                         *
 *   Excalibur!, the second file of the module: the journey (the moves on  *
 *   the map, the trip by potion and the encounters on the road with the   *
 *   highwayman, the beggar, the old man, the cutpurse and the warlock),   *
 *   the arrival in a city and the battles for it, duels and jousts, the   *
 *   hiring and selling of knights, the scouts, the dragon, the reading    *
 *   and storing of mail, the creation of a new player, the court's        *
 *   penalty records, and the small helpers the whole game shares (the     *
 *   centred line printer and the error screen).                           *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include <dos.h>
#include "majorbbs.h"
#include "excalibr.h"
#include "xclibrsa.h"
#include "xclibur.h"

STATIC void create_new_player(void); /* defined later in this file (3:6314) */
STATIC void advise_posting_a_guard(void); /* defined later (3:9E2C) */
STATIC void start_city_battle(void);  /* defined later in this file (3:28E4) */
STATIC void wander_off_the_map(void); /* defined earlier (3:6B64) */
STATIC void old_man_encounter(void);  /* defined earlier (3:0E34) */
/* later (3:6924) */
STATIC void battle_lost_all_knights(unsigned int enemies_left);
STATIC void take_the_throne(void);  /* defined later (3:9E66) */
STATIC int play_weapons_duel(void); /* defined later (3:5A26) */
STATIC int draw_joust_result(void); /* defined later (3:70C9) */

/*
The highwayman encounter on the road.  A band of highwaymen (the count is
thugs of the player record) falls upon the player.  A player who wears the
amulet (bit 0x10 of status_bits) is begged for forgiveness and takes the
band into service as knights (they are added to the player's knights); the
band's sender is mailed a message telling what became of them.  Otherwise
the two sides fight round by round until one has no knights left: each
round both sides lose a random number of knights, up to the size of the
smaller side.  The routine prints the status of the battle, the outcome,
and, when the highwaymen win, takes the player's gold and potions; the
other party is then mailed the news.  The word unk_0x266 of the data area
counts the player's own dead.
Original address: 3:0000.
*/
void highwayman_encounter(void) {
  int amulet;    /* 1 when the amulet won them over       */
  char text[80]; /* the line shown or the mail text       */
  int theirs;    /* the highwaymen slain this round       */
  int ours;      /* the player's knights slain            */
  int slain;     /* the highwaymen slain in all           */

  slain = 0;
  amulet = 0;
  vda->unk_0x266 = 0;            /* none of ours slain yet     */
  vda->plr.status_bits |= 0x200; /* save the record      */
  if (vda->plr.thugs == 1) {
    sprintf(text, "Thou hast been attacked by a highwayman!");
  }
  sprintf(text, "Thou hast been attacked by a band of %d highwaymen!",
          vda->plr.thugs); /* (sic) overrides the line   */
  print_centred_line(text);
  if (vda->plr.status_bits & 0x10) {
    /* the amulet: the band is forgiven and joins the player */
    if (vda->plr.thugs == 1) {
      prf("\nOverwhelmed by the amulet you wear, he begs your "
          "forgiveness.\n");
      prf("and informs you that he was sent by %s\n",
          vda->plr.other_party); /* the name of the sender     */
      prf("You take him into your service as a knight of your "
          "retinue\n");
    } else {
      prf("\nOverwhelmed by the amulet you wear, they beg your "
          "forgiveness.\n");
      prf("and inform you that they were sent by %s\n", vda->plr.other_party);
      prf("You take them into your service as knights of your "
          "retinue\n");
    }
    outprf(usrnum);
    clrprf();
    vda->plr.knights += vda->plr.thugs; /* they join the knights */
    vda->plr.thugs = 0;
    amulet = 1;
    vda->plr.status_bits &= 0xFFEF;                   /* the amulet is used   */
    strcpy(vda->msg.key0, vda->plr.other_party);      /* to the sender */
    strcpy(vda->msg.sent_date, vda->plr.last_played); /* the date      */
    sprintf(text, "I was attacked by your highwaymen at %s\n", vda->plr.key1);
    strcpy(vda->msg.body, text);
    strcat(vda->msg.body, "but they were overcome by the power of\n");
    strcat(vda->msg.body, "my magic.  They hath told me thy name,\n");
    strcat(vda->msg.body, "and thou canst be assured of my wrath!\n");
    strcpy(vda->msg.key1, vda->plr.key4);  /* from the player */
    strcpy(vda->msg.title, vda->plr.key3); /* their title   */
    store_mail_message();                  /* store the mail */
    prf("A local comes running alongside thy steed, saying \"My %s, "
        "thy\n",
        vda->plr.key3);
    prf("staunch supporters hath sent a message to the scoundrel in "
        "thy name.\n");
    prf("It reads as follows:\"\n");
    outprf(usrnum);
    clrprf();
    prf("To: %s      Date: %s\n", vda->msg.key0, vda->msg.sent_date);
    prf("%s\n", vda->msg.body);
    prf("                From: %s %s\n\n", vda->msg.title, vda->msg.key1);
    outprf(usrnum);
    clrprf();
  } else {
    if (vda->plr.knights != 0) {
      do {
        if (vda->plr.thugs < vda->plr.knights) {
          theirs = (int)(((long)rand() * (vda->plr.thugs + 1)) / 32768L);
          ours = (int)(((long)rand() * (vda->plr.thugs + 1)) / 32768L);
        } else {
          theirs = (int)(((long)rand() * (vda->plr.knights + 1)) / 32768L);
          ours = (int)(((long)rand() * (vda->plr.knights + 1)) / 32768L);
        }
        vda->plr.knights -= ours;
        vda->unk_0x266 += ours;
        slain += theirs;
        vda->plr.thugs -= theirs;
      } while (vda->plr.thugs != 0 && vda->plr.knights != 0);
    }
    prf("\nA mighty battle ensues.  The highwaymen are fierce and "
        "experienced\n");
    prf("combatants.  There is no quarter given, nor any taken.  The "
        "battle is\n");
    prf("unto death!  As the last of the blood dries upon the blades "
        "and shields,\n");
    prf("you venture forth to assess the damage that hast been "
        "wrought.\n\n");
    print_centred_line("STATUS of the BATTLE");
    print_centred_line("~~~~~~~~~~~~~~~~~~~~");
    print_centred_line("YOU             THEM");
    sprintf(text, "%4d    dead    %4d", vda->unk_0x266, slain);
    print_centred_line(text);
    sprintf(text, "%4u   remain   %4d", vda->plr.knights, vda->plr.thugs);
    print_centred_line(text);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLWHITE);
    }
    outprf(usrnum);
    clrprf();
    if (vda->plr.knights == 0) {
      /* all the player's knights are dead */
      prf("\n\n\nThou hast no knights left to defend thee!\n");
      if (vda->plr.thugs == 0) {
        prf("but the highwaymen have all been slain as well.\n");
      }
      outprf(usrnum);
      clrprf();
      if (vda->plr.thugs != 0) {
        load_other_player(vda->plr.other_party, 4);
        prf("\nThe highwaymen spare your life, but relieve you of "
            "your gold and potions.\n");
        if (strlen(vda->plr.taunt) != 0) {
          prf("Before riding away, one of them says to you\n");
          prf("\"%s\"\n\n", vda->plr.taunt);
          outprf(usrnum);
          clrprf();
        }
        vda->plr2.potions += vda->plr.potions;
        vda->plr2.status_bits |= 0x200;
        save_player_record(&vda->plr2);
      }
    } else {
      print_centred_line("Thou hast slain the rogues!");
      if (vda->unk_0x266 != 0) {
        prf("But alas, at a cost of %d good knights!", vda->unk_0x266);
      }
      print_centred_line(
          "A pity we know not who sent them.  What a "
          "shame thou didst not own an amulet!");
    }
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLWHITE);
    }
  }
  if (amulet == 0) {
    /* tell the sender what became of the band */
    strcpy(vda->msg.key0, vda->plr.other_party);
    strcpy(vda->msg.sent_date, vda->plr.last_played);
    sprintf(text, "%s %s was attacked by your highwaymen at %s,\n",
            vda->plr.key3, vda->plr.key4, vda->plr.key1);
    strcpy(vda->msg.body, text);
    if (vda->plr.thugs != 0) {
      sprintf(text,
              "who slew %d knights.  They stole %ld coins, and "
              "delivered %u\n",
              vda->unk_0x266, vda->plr.gold, vda->plr.potions);
      strcat(vda->msg.body, text);
      strcat(vda->msg.body,
             "potions to thee.  Congratulations are in order "
             "on thy victory.\n");
    } else {
      sprintf(text,
              "who slew %d knights, but alas, they too were all "
              "slain!\n",
              vda->unk_0x266);
      strcat(vda->msg.body, text);
      strcat(vda->msg.body,
             "Thy mission hast failed.  Better "
             "Luck Next Time!\n");
    }
    strcpy(vda->msg.key1, "A loyal admirer");
    strcpy(vda->msg.title, "");
    store_mail_message(); /* store the mail */
  }
  if (vda->plr.thugs != 0) {
    vda->plr.potions = 0;
    vda->plr.gold = 0;
  }
  vda->plr.other_party[0] = 0;
  vda->plr.thugs = 0;
  vda->plr.taunt[0] = 0;
  usrptr->substt = 200;
}

/*
The beggar by the road.  The first time (state 140 is not yet set) the
beggar is announced (message BEGGAR) and the player is asked whether to
give the beggar a piece of gold; the answer arrives in the second call, with
the answer letter in the word 5:0252.  Answered Y: with no gold (the player's
gold) the beggar limps away; otherwise one gold piece is paid and, one
time in twelve, the beggar shows the player a place on the map not seen
before: a random digit row (map_seen, ten longs of 26 letter bits) and a
letter are tried up to 15 times, the bit is set and the place ("B3" for
letter B, row 3) is told.  If every try fails the beggar only thanks them.
The payment is taken from the gold and the player's standing rises by 1.
Answered anything else: the beggar is kicked and cursed and the standing
falls by 5.  Both ways end with the road menu at state 110.
Original address: 3:09A9.
*/
void beggar_encounter(void) {
  char place[3]; /* the map place told: letter, digit     */
  int chance;    /* one chance in twelve of a map place,  */
                 /*   then the digit row                  */
  int pick;      /* the digit row tried, then the letter  */
  long all;      /* the 26 letter bits of a full row      */
  int tries;     /* the attempts made to find a new place */

  vda->plr.status_bits |= 0x200;  /* save the record      */
  vda->plr.status_bits |= 0x8000; /* the beggar has been met    */
  if (usrptr->substt != 140) {
    /* first time: the beggar asks for a piece of gold */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
    }
    prfmsg(BEGGAR, vda->plr.key3);
    outprf(usrnum);
    clrprf();
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLGREEN);
    }
    prf("\nDo you give him a piece of gold (Y or N)?  ");
    outprf(usrnum);
    clrprf();
    usrptr->substt = 140;
  } else {
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
    }
    if (cmd_char == 'Y') {
      /* the answer was Y: with no gold the beggar gets nothing */
      if (vda->plr.gold == 0) {
        print_centred_line(" ");
        print_centred_line(
            "You reach into your purse and "
            "pockets, but find them all empty.");
        print_centred_line(
            "\"Bless you anyway, for your kind "
            "intentions\", he says, and limps "
            "away.");
      } else {
        print_centred_line(" ");
        print_centred_line(
            "Reaching into your purse, you pull "
            "out a shiny gold coin.  The beggar");
        print_centred_line(
            "grasps it eagerly, bites it, and "
            "kisses the hem of your cloak "
            "saying,");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLBLUE);
        }
        /* a random digit row (0-9) and one chance in twelve */
        pick = (int)(((long)rand() * 10) / 32768L);
        chance = (int)(((long)rand() * 12) / 32768L);
        all = 0x03FFFFFFL;
        tries = 15;
        if (chance == 0) {
          /* the lucky one: the row must not be full yet */
          if (vda->plr.map_seen[pick] < all) {
            tries = 0;
            chance = pick;
            all = 1L;
            /* look for a letter bit not yet set */
            do {
              pick = (int)(((long)rand() * 26) / 32768L);
              tries++;
            } while ((vda->plr.map_seen[chance] & (all << pick)) && tries < 15);
            if (tries < 15) {
              /* found: set the bit, tell the place */
              vda->plr.map_seen[chance] |= (all << pick);
              place[0] = pick + 'A';
              place[1] = chance + '0';
              place[2] = 0;
              prf("          \"Bless you, your map now "
                  "shows what is at location %s.\"\n\n",
                  place);
            }
          }
        }
        /* no place told: the beggar only offers thanks */
        if (tries == 15) {
          prf("          \"Perhaps someday I can repay thy "
              "kindness, m'%s.\"\n\n",
              vda->plr.key3);
        }
        outprf(usrnum);
        clrprf();
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLCYAN);
        }
        if (tries == 15) {
          print_centred_line(
              "You laugh good-naturedly at the "
              "unlikely thought and continue "
              "upon your way.");
        } else {
          print_centred_line(
              "You look at the beggar in "
              "amazement, then walk off shaking "
              "your head.");
        }
        vda->plr.gold -= 1; /* one gold paid */
        vda->plr.standing++;
      }
    } else {
      /* any other answer: the beggar is kicked and cursed */
      prf("\n");
      print_centred_line(
          "You give him the back of your hand as "
          "planned, adding a swift kick");
      print_centred_line(
          "to his bad leg for his insolence, leaving "
          "him writhing in the street.");
      print_centred_line("  ");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLRED);
      }
      print_centred_line(
          "\"Curse you!\", he shouts.  \"May thy "
          "journeys be ever perilous!\"");
      print_centred_line("  ");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLCYAN);
      }
      print_centred_line(
          "You chuckle at the epithet and fling a "
          "rock to silence him.");
      vda->plr.standing -= 5;
    }
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FWHITE);
    }
    outprf(usrnum);
    clrprf();
    usrptr->substt = 110;
    show_hit_enter_prompt();
  }
}

/*
The old man by the road (an encounter met once per character): a
familiar-looking old man warns the player that enemies have set dangers
upon the player, names the city to travel to and the class to choose there, and
promises a charm to a player who is quick of mind.  Bit 0x4000 of
status_bits records that the meeting has happened; it is set at the
end and the routine does nothing when it is already set.
Original address: 3:0E34.
*/
STATIC void old_man_encounter(void) {
  char text[80]; /* the line naming the city              */

  if (!(vda->plr.status_bits & 0x4000)) {
    prf("\n\n");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FWHITE); /* ANSI colour: white         */
    }
    outprf(usrnum);
    clrprf();
    print_centred_line(
        "You come upon a familiar-looking old man "
        "squatting beside the road.  He");
    print_centred_line(
        "beckons, and you stride over to him.  He "
        "speaks softly, so you bend to hear.");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FGREEN); /* ANSI colour: green         */
    }
    print_centred_line(
        "\"Thou art beset by dangers which thy enemies "
        "have placed upon thee,");
    print_centred_line(
        "and before this day is done, misfortune may be "
        "thy doom.  It may be");
    sprintf(text,
            "too late already, but if thou shouldst travel to %s "
            "and type",
            warlock_place); /* the city code, 5:01A4      */
    print_centred_line(text);
    print_centred_line(
        "W   (for (W)arlock), and if thy heart be "
        "strong and thy mind quick, thou");
    print_centred_line(
        "mayest win a charm which might be of some "
        "comfort to thee in time of need.\"");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FWHITE);
    }
    print_centred_line(
        "You thank the old man and offer your purse.  "
        "He refuses it and hobbles away.");
    prf("\n\n");
    outprf(usrnum);
    clrprf();
    vda->plr.status_bits |= 0x4000; /* the old man has been met   */
    vda->plr.status_bits |= 0x200;  /* save the record      */
  }
}

/*
Shows the black market menu: the market's description (ATMARKET) between
the colour codes, then the menu of the market (hire a cutpurse or
mercenary, hire or sell knights, buy potions, return) or, for a player with
bit 2 of status_bits set, only the short "Choices" line.
The next input state is 320.
Original address: 3:0F9F.
*/
void show_black_market_menu(void) {
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLYELLOW); /* ANSI colour: yellow        */
  }
  prfmsg(ATMARKET);
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLCYAN); /* ANSI colour: cyan          */
  }
  if (vda->plr.status_bits & 2) {
    prf("\nChoices: h, k, p, r (? for full menu)  ");
  } else {
    prfmsg(BLACKMNU);
  }
  outprf(usrnum);
  clrprf();
  usrptr->substt = 320; /* wait for the menu choice   */
}

/*
Reports an error in the game: copies the text of the error, sets the
error flag (5:025E), shows the "Excalibur! Error" notice to the sysop's
console and a regretful message to the player, and ends the player's
session in the game (state 0).
Original address: 3:1046.
*/
void report_game_error(char* what) {
  char text[66]; /* the copy of the error text            */

  strcpy(text, what);
  game_error = 1; /* the game is out of order   */
  shocst("Excalibur! Error ", text);
  prf("\n\nForsooth, a laidley Worm hast run amok in Excalibur!, laying\n");
  prf("waste to the data files.  Thy sysop hast been advised of the "
      "evil\n");
  prf("and is no doubt already advancing to slay the loathsome beast.\n");
  prf("(Pssst.  The game has an error and can't be played.  Try again "
      "later.)\n\n");
  outprf(usrnum);
  clrprf();
  usrptr->substt = 0;
}

/*
The scolding for a player who has not enough money (nine callers): the
first part (BUMSRUSH, "Thou art a Rogue and a Scoundrel") and the second
part (LETTERS4, the player is escorted to the exit), with the colour
codes before and between.
Original address: 3:10D8.
*/
void scold_penniless_player(void) {
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLYELLOW);
  }
  prfmsg(BUMSRUSH);
  prfmsg(FLWHITE);
  prfmsg(LETTERS4);
  outprf(usrnum);
  clrprf();
}

/*
The player attacks the city they have come to: the owner is looked up in
the player file by the city's name (key 4).  A King (bit 0 of
status_bits) who finds no owner is told there are no knights to fight
(HAILKING).  In Camelot ("M5") the player is told to enter the city and
challenge the ruler to war.  In a city with no owner the peasants fight
back (PLOWSHAR): a roll of 2 to 10 against the player's knights (+0x55)
decides; if the knights are fewer the player is driven off (PSNTSWIN, and
moves_used counts the defeat), otherwise the peasants yield (BEATEM) and
the city is taken (the later routines of the capture).  In a city with an
owner who is present the player is told so (OWNRHERE), and the owner's
knights (plr2.knights) join the guards (RTNUJOIN) and are added to the
county's count (cnty.knights).  The routine ends by calling the name
formatter when the city's record does not carry the player's name.
Original address: 3:1133.
*/
void attack_city(void) {
  int found; /* the owner of the city, 0 for none     */
  int roll;  /* the random roll of 2 to 10            */

  vda->plr.unk_0xFF = 0;               /* clear the work word twice  */
  vda->plr.unk_0xFF = 0;               /* (sic)                      */
  load_city_record(vda->cnty.key1);    /* read the city of the county */
  vda->unk_0x264 = vda->unk_0x266 = 0; /* clear the two work words   */
  found = load_other_player(vda->town.key0, 4); /* the city owner     */
  if ((vda->plr.status_bits & 1) && found == 0) {
    prfmsg(HAILKING);
    outprf(usrnum);
    clrprf();
    btuinj(usrnum, 240); /* go on at state 240         */
    return;
  }
  if (strcmp(vda->plr.key1, "M5") == 0) {
    prf("If thou wishest to win Camelot, thou must enter the city "
        "and\n");
    prf("challenge %s %s to (W)ar.\n", king_rec.key3,
        king_rec.key4); /* the ruler's title and name */
    outprf(usrnum);
    clrprf();
    btuinj(usrnum, 240);
    return;
  }
  vda->plr.status_bits |= 0x200; /* save the record      */
  if (found == 0) {
    prfmsg(PLOWSHAR);
    outprf(usrnum);
    clrprf();
    roll = (int)(((long)rand() * 9) / 32768L) + 2; /* a roll of 2 to 10    */
    if (vda->plr.knights < roll) {
      prfmsg(PSNTSWIN, &vda->cnty);
      vda->plr.moves_used++;
      outprf(usrnum);
      clrprf();
      btuinj(usrnum, 240);
      return;
    }
    prfmsg(BEATEM);
    outprf(usrnum);
    clrprf();
    strcpy(vda->town.key0, vda->plr.key4);
    advise_posting_a_guard();
    ask_kill_or_spare();
    save_city_record(&vda->town.key1);
    save_county_record(vda->plr.key1);
    return;
  }
  if (strcmp(vda->plr2.key1, vda->plr.key1) == 0) {
    prfmsg(OWNRHERE, vda->plr2.key3, vda->plr2.key4);
    outprf(usrnum);
    clrprf();
    if (vda->plr2.knights != 0) {
      prfmsg(RTNUJOIN, vda->plr2.key3, vda->plr2.knights);
      outprf(usrnum);
      clrprf();
      vda->cnty.knights += vda->plr2.knights;
      save_county_record(vda->plr.key1);
      vda->plr2.knights = 0;
      vda->plr2.status_bits |= 0x200;
      save_player_record(&vda->plr2);
    }
  }
  if (strcmp(vda->town.key0, vda->plr.key4) != 0) {
    start_city_battle();
  }
}

/*
Closes a court case: reads the case from the court book (BOOKFILE) by the
key and key number given, and when it is found marks it closed (status
8), stamps it with today's date text taken from the player's record
(last_played) and stores the text given (the verdict, 80 characters).  When
the case cannot be read the player is told the sysop will be notified.
Original address: 3:14F2.
*/
void close_court_case(char* name,    /* the key value to look the case up by  */
                      char* verdict, /* the text to store with the case       */
                      int keynum)    /* the key number of the lookup          */
{
  int found;      /* result of the Btrieve read            */
  struct court c; /* the case, a record of BOOKFILE        */

  setbtv(book_file);
  found = obtbtv(&c, name, keynum, 5);
  if (found == 0) {
    rstbtv();
    prf("An error occurred trying to close this case.  Thy sysop wilt "
        "be notified.\n");
    outprf(usrnum);
    clrprf();
    return;
  }
  strcpy(c.key2, vda->plr.last_played); /* the date of the case       */
  strcpy(c.verdict, verdict);           /* the verdict text           */
  c.key3 = 8;                           /* status: closed             */
  updbtv(&c);
  rstbtv();
}

/*
Prints a line of text centred in 80 columns (143 callers): the text is
preceded by blanks to the middle, padded with blanks to column 79 and
ended with a newline.  A text too long to centre is printed as it is.
Sends the output to the player at once.
Original address: 3:15AB.
*/
void print_centred_line(char* text) {
  char* line; /* the work line of 80 characters + NUL  */
  int pad;    /* blanks in front of the text           */

  if (strlen(text) + 2 >= 80) { /* no room to centre it       */
    prf("%s\n", text);
  } else {
    pad = (80 - strlen(text)) / 2;
    line = alcmem(81);
    memset(line, ' ', pad); /* the blanks in front        */
    line[pad] = '\0';
    strcat(line, text);
    memset(line + strlen(line), ' ', 80 - strlen(line) - 1); /* pad the rest */
    line[79] = '\n';
    line[80] = '\0';
    prf(line);
    free(line);
  }
  outprf(usrnum);
  clrprf();
}

/*
Arriving at a city: the guard question, in three input states.  The
user's state walks 286 (arrival) -> 287 (the answer is read) -> 288 (the
captain's question about the tribute) -> 200 (back to the
game).
State 286: the player has just come to a city.  The county name, the
player's knights (+0x55) and the knights already on guard duty there
(the county record's knights, vda->cnty.knights) are shown and the player
is asked how many guards they want in the city.  The King (bit 1 of
status_bits) is not asked in a city; in Camelot (map place "M5") the King is
asked the same question in other words.
State 287: the typed number (the text buffer typed_word) is
checked against the knights the player has and the guards there, the
knights are moved between the retinue and the city's guard, and, for a
player who is not the King, the captain asks whether to pay tribute or
defend the city (state 288); with no guard the player is warned the
peasants will inherit the city.
State 288: the answer to the captain: '2' in typed_char means the
city is defended and bit 4 of the city's flag_bits (vda->town.flag_bits) is
set, otherwise the tribute will be paid.
Last, the screen colour is put back and the two helpers run (3:92E4
with the city number, 3:94EA with the map place).
Original address: 3:16AF.
*/
void post_city_guards(void) {
  char text[80]; /* the line shown centred                */
  int guards;    /* the number of guards asked for        */

  if (usrptr->substt == 286) {
    usrptr->substt = 287; /* wait for the answer        */
    if (!(vda->plr.status_bits & 1)) {
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(ACLRSCR); /* ANSI: clear the screen     */
        prfmsg(FLBLUE);  /* ANSI colour: light blue    */
      } else {
        prf("\n\n\n\n\n\n\n\n\n\n"); /* scroll the old screen */
      }
      sprintf(text, "Thou art at the city of %s", vda->cnty.key2);
      print_centred_line(text);
      sprintf(text, "along with %u knights in thy company.", vda->plr.knights);
      print_centred_line(text);
      sprintf(text, "There are %u knights on guard duty here.",
              vda->cnty.knights); /* the guards on duty        */
      print_centred_line(text);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW); /* ANSI colour: yellow        */
      }
      print_centred_line(
          "How many guards wouldst thou have "
          "protecting thy city?");
      outprf(usrnum);
      clrprf();
      return;
    }
    if (!strcmp(vda->plr.key1, "M5")) {
      /* the King in Camelot */
      find_county_by_code(vda->plr.key1);
      prf("Your Highness, thou hast %u knights defending the "
          "palace, and\n",
          vda->cnty.knights);
      prf("%u in thy retinue.  How many wouldst thou have "
          "defending Camelot? ",
          vda->plr.knights);
      outprf(usrnum);
      clrprf();
      return;
    }
  }
  if (usrptr->substt == 287) {
    guards = (int)atol(typed_word); /* the typed number        */
    if (vda->plr.knights + vda->cnty.knights < guards) {
      prf("\nThou hast not enough military to meet thy needs, "
          "my %s.\n\n",
          vda->plr.key3);
      btuinj(usrnum, 240);
      usrptr->substt = 286; /* ask again                  */
      return;
    }
    if (guards < 0) {
      prf("My %s, thy dry wit warmeth the soul like a desert "
          "sandstorm.\n",
          vda->plr.key3);
      btuinj(usrnum, 240);
      usrptr->substt = 286;
      return;
    }
    vda->plr.knights = vda->cnty.knights + vda->plr.knights - guards;
    vda->plr.status_bits |= 0x200; /* save the record            */
    vda->cnty.knights = guards;    /* the guards on duty         */
    prf("Thou hast %u guards attending thy city\n", guards);
    prf("and thy vassals shall provide their wages.  Thou hast %u\n",
        vda->plr.knights);
    prf("%s to attend thee upon thy journey.\n",
        vda->plr.knights == 1 ? "knight" : "knights");
    outprf(usrnum);
    clrprf();
    vda->town.flag_bits &= 3; /* the city's flag_bits       */
    if (!(vda->plr.status_bits & 1)) {
      if (guards != 0) {
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLBLUE);
        }
        prf("\n\"My %s,\" asks thy captain.  What are thy "
            "instructions?  Shall we\n",
            vda->plr.key3);
        prf("       1. Pay tribute if the %s should visit\n", king_rec.key3);
        prf("or     2. Refuse to pay, and defend the city with "
            "our lives?\n\n");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("(Enter 1 or 2) ");
        outprf(usrnum);
        clrprf();
        usrptr->substt = 288;
        return;
      }
      prf("\n");
      print_centred_line(
          "Very well, but if you do not post a "
          "guard before");
      print_centred_line(
          "you leave, the peasants will inherit "
          "thy city!");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
        outprf(usrnum);
        clrprf();
      }
      usrptr->substt = 200;
      save_county_record(vda->plr.key1); /* the county helper     */
      return;
    } else {
      usrptr->substt = 200;
    }
  }
  if (usrptr->substt == 288) {
    prf("\n\"Very well, my %s.  ", vda->plr.key3);
    switch (typed_char) {
      case '2':
        prf("We will defend thy coffers to the death!\"\n\n");
        vda->town.flag_bits |= 4; /* the city is defended       */
        break;
      default:
        prf("We will pay the tribute when demanded.\"\n");
        prf("He turns his back on you and stomps away.\n\n");
        break;
    }
    usrptr->substt = 200;
    outprf(usrnum);
    clrprf();
  }
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FWHITE);
    outprf(usrnum);
    clrprf();
  }
  save_city_record(&vda->town.key1);
  save_county_record(vda->plr.key1);
}

/*
Arriving at a place on the map (not a city arrival, which is 3:16AF):
the walk's landfall and what the country does to the traveller.  The
argument is 0 for a plain move (the day's moves count goes up, the move
counts) and 1 when the player was carried (a potion trip or a scout,
nothing is counted and nothing happens on the road).
Called in the input state 265 the routine instead reads the answer to
"How many wilt thou employ?": the typed number (typed_word) must lie
between 0 and the knights on guard in that county (vda->cnty.knights),
otherwise the jester scolds and the question is asked again.  The knights
are moved from the county's guard to the player's retinue (plr.knights) and
the county is saved; the state becomes 200.
Otherwise the county record of the player's place is loaded (the finder at
2:EEE7), the kind of country (cnty.kind: 0 city, 1 desert, 2 swamp, 3
forest, 4 plain, 5 mountains) gives the letter and the word for it, the
desert raises the heat counter (bits 2-3 of status_bits, up to 3) and any
other country clears it, and the place is marked as seen on the map (bit
letter-'A' of the long map_seen[digit]).  "Thou art at ..." is shown.  A
county protected by the dragon (-100 in cnty.knights) only gets the
boneyard message.  In a county with guards, away from a city and on a
plain move, the player is asked how many of them they will employ (state 265).
Then the road: a desert or a city does nothing, a swamp costs a move
(over 20 for a subject and over 30 for the King are cut back), a forest
may hold Robin Hood's men (they take gold, or return it, for a player
with up to ten knights; a protected forest shows the patrol), the plain
may count the move for nothing, and the mountains may give potions.
Unless the player was carried and has no knights left, a battle
follows: some knights are lost (a share of the retinue, more in the heat)
and in the open country the second player records of the place are
searched for a rival standing there, who is announced.  In a city the
visit screen runs (except in Camelot).  The "hit enter" prompt ends it.
Original address: 3:1C83.
*/
void arrive_at_map_place(char carried) /*   0 plain move, 1 carried           */
{
  char terrain[10]; /* the word for the country            */
  char kind;        /* its letter: c d s f p m             */
  char found;       /* did the rival search find someone?  */
  long mask = 1L;   /* the bit for the map letter          */
  char text[80];    /* a line shown centred                */
  int n;            /* guards asked for, potions, losses   */
  char luck;        /* the dice favour the traveller       */

  vda->plr.unk_0xFF = 0; /* unk_0xFF: 1 = no fight next */
  if (usrptr->substt != 265) {
    if (!carried) {
      vda->plr.moves_used++;         /* moves_used: today's moves   */
      vda->plr.status_bits |= 0x200; /* recompute the rating        */
      vda->plr.unk_0x103 = 0;        /* unk_0x103: 1 = was carried  */
      vda->plr.unk_0xFF = 0;
    } else {
      vda->plr.unk_0x103 = 1;
      vda->plr.unk_0xFF = 1;
    }
    if (vda->plr.moves_used == 1 && vda->plr.thugs != 0 &&
        vda->plr.standing > 3) {
      old_man_encounter();
    }
    find_county_by_code(vda->plr.key1);
    switch (vda->cnty.kind) {
      case 0:
        kind = 'c';
        strcpy(terrain, "city");
        break;
      case 1:
        kind = 'd';
        strcpy(terrain, "desert");
        break;
      case 2:
        kind = 's';
        strcpy(terrain, "swamp");
        break;
      case 3:
        kind = 'f';
        strcpy(terrain, "forest");
        break;
      case 4:
        kind = 'p';
        strcpy(terrain, "plain");
        break;
      case 5:
        kind = 'm';
        strcpy(terrain, "mountains");
        break;
    }
    if (kind != 'd') {
      vda->plr.status_bits &= 0xFFF3; /* the heat is gone            */
    } else if (((vda->plr.status_bits & 0xC) >> 2) < 3) {
      vda->plr.status_bits += 4; /* one more day of heat        */
    }
    /* the place is now seen on the map */
    vda->plr.map_seen[vda->plr.key1[1] - '0'] |= mask
                                                 << (vda->plr.key1[0] - 'A');
    sprintf(text, "Thou art at %s which is ", vda->plr.key1);
    if (kind == 'c') {
      strcat(text, "the city of ");
    }
    strcat(text, vda->cnty.key2);
    print_centred_line(text);
    if (vda->cnty.knights == -100) {
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLRED); /* ANSI colour: red           */
      }
      prfmsg(BONEYARD, terrain);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE); /* ANSI colour: white         */
      }
      outprf(usrnum);
      clrprf();
      show_hit_enter_prompt();
      return;
    }
    if (kind != 'c' && vda->cnty.knights > 0 && !carried) {
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLGREEN); /* ANSI colour: green         */
      }
      prfmsg(ABANDOND, vda->cnty.knights);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FYELLOW); /* ANSI colour: yellow        */
      }
      print_centred_line("How many wilt thou employ?");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE); /* ANSI colour: white         */
      }
      outprf(usrnum);
      clrprf();
      usrptr->substt = 265; /* wait for the number         */
      return;
    }
  } else {
    n = atol(typed_word);
    if (n < 0 || vda->cnty.knights < n) {
      scold_jester();
      prfmsg(ABANDOND, vda->cnty.knights);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FYELLOW); /* ANSI colour: yellow        */
      }
      print_centred_line("How many wilt thou employ?");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE); /* ANSI colour: white         */
      }
      outprf(usrnum);
      clrprf();
      return;
    }
    if (n != 0) {
      vda->plr.knights += n;         /* the knights join the player */
      vda->plr.status_bits |= 0x200; /* recompute the rating        */
      vda->cnty.knights -= n;        /* the guard is smaller        */
      save_county_record(vda->plr.key1);
    }
    usrptr->substt = 200;
  }
  carried = vda->plr.unk_0x103;
  switch (vda->cnty.kind) {
    case 0:
      kind = 'c';
      strcpy(terrain, "city");
      break;
    case 1:
      kind = 'd';
      strcpy(terrain, "desert");
      break;
    case 2:
      kind = 's';
      strcpy(terrain, "swamp");
      break;
    case 3:
      kind = 'f';
      strcpy(terrain, "forest");
      break;
    case 4:
      kind = 'p';
      strcpy(terrain, "plain");
      break;
    case 5:
      kind = 'm';
      strcpy(terrain, "mountains");
      break;
  }
  switch (kind) {
    case 'c':
      vda->plr.unk_0xFF = 1;
      break;
    case 'd':
      prfmsg(DESERT);
      break;
    case 's':
      prfmsg(SWAMP);
      if (!carried) {
        vda->plr.moves_used++;
      }
      if (!(vda->plr.status_bits & 1) && vda->plr.moves_used > 20) {
        vda->plr.moves_used = 20; /* a subject has 20 moves      */
      }
      if ((vda->plr.status_bits & 1) && vda->plr.moves_used > 30) {
        vda->plr.moves_used = 30; /* the King has 30 moves       */
      }
      break;
    case 'f':
      vda->plr.unk_0xFF = 1;
      prfmsg(FOREST);
      if (vda->cnty.knights >= 0) {
        if ((int)(((long)rand() * 10) / 32768L) < 2) {
          luck = 1;
        } else {
          luck = 0;
        }
        if (vda->plr.knights > 10) {
          luck = 0; /* a big retinue is not robbed */
        }
        if (luck && !carried) {
          prfmsg(ROBNHOOD);
          if (vda->plr.standing > 50) { /* standing over 50  */
            if (vda->plr.gold > 500) {
              prfmsg(KEEPPURS);
            } else {
              prfmsg(GP300);
              vda->plr.gold += 300; /* 300 to gold */
            }
            vda->plr.standing -= 30;
          } else if (vda->plr.gold != 0) {
            prf("that your gold is gone, as are the "
                "merry men.\n");
            vda->plr.gold = 0;
          } else {
            prf("that they have filled it with 100 gold pieces!");
            vda->plr.gold = 100;
          }
        }
      } else if (vda->cnty.knights == -100) {
        prf("The DRAGON has frightened all the bandits away!\n");
      } else {
        prf("%s %s hast placed a patrol upon these roads, and\n", king_rec.key3,
            king_rec.key4);
        prf("they are safe from bandits for the duration of "
            "this reign.\n");
      }
      break;
    case 'p':
      vda->plr.unk_0xFF = 1;
      prfmsg(PLAINS);
      if ((int)(((long)rand() * 10) / 32768L) < 3 && !carried) {
        prf("Today is no exception!  You march quickly and "
            "the move is not counted.\n");
        if (vda->plr.moves_used != 0) {
          vda->plr.moves_used--;
        }
      }
      break;
    case 'm':
      if (vda->cnty.knights >= 0) {
        prfmsg(MOUNTAIN);
        n = (int)(((long)rand() * 30) / 32768L) + 1;
        if (n < 11 && !carried) {
          prf("Lucky you!  %d of them are unbroken!\n", n);
          vda->plr.potions += n; /* more potions        */
          prf("Your potion inventory is now %u\n", vda->plr.potions);
        }
      } else {
        vda->plr.unk_0xFF = 1;
        if (vda->cnty.knights == -100) {
          prf("The DRAGON has frightened all the bandits away!\n");
        } else {
          sprintf(text,
                  "%s %s has placed a patrol upon "
                  "these roads, and",
                  king_rec.key3, king_rec.key4);
          print_centred_line(text);
          print_centred_line(
              "they are safe from bandits for "
              "the duration of this reign.");
        }
      }
      break;
  }
  outprf(usrnum);
  clrprf();
  if (vda->plr.knights == 0) {
    vda->plr.unk_0xFF = 1; /* no knights: no fight        */
  }
  if (vda->plr.unk_0xFF == 0) {
    n = (int)(((long)rand() * 5) / 32768L) + 6;
    n = vda->plr.knights * (((vda->plr.status_bits & 0xC) >> 2) + 1) / n;
    if (vda->plr.knights < n) {
      n = vda->plr.knights;
    }
    if (n == 0) {
      prf("Happily, no knights were lost this move.\n");
    } else {
      vda->plr.knights -= n;
      prf("Alas! %d of thy knights were slain this move.\n", n);
      prf("Thou hast but %u of thy retinue left.\n", vda->plr.knights);
    }
    outprf(usrnum);
    clrprf();
  }
  if (kind != 'c') {
    vda->plr2.key4[0] = 0;
    setbtv(player_file);
    found = obtbtv(&vda->plr2, vda->plr.key1, 1, 5);
    while (found) {
      if (strcmp(vda->plr2.key0, vda->plr.key0) != 0) {
        if (kind != 'p') {
          print_centred_line(
              "You have encountered one of "
              "your rivals!");
          sprintf(text, "It is %s %s and %u knight%c", vda->plr2.key3,
                  vda->plr2.key4, vda->plr2.knights,
                  vda->plr2.knights > 1 ? 's!' : '!');
          print_centred_line(text);
          prf("\n");
          usrptr->substt = 270;
        } else {
          print_centred_line(
              "Off across the plain you see "
              "a fluttering banner");
          sprintf(text, "bearing the coat of arms of %s %s.", vda->plr2.key3,
                  vda->plr2.key4);
          print_centred_line(text);
          prf("\n");
        }
        found = 0;
      }
      if (found) {
        found = anpbtv(&vda->plr2, 6);
      }
    }
    rstbtv();
    if (strcmp(vda->plr2.key4, vda->plr.key4) == 0) {
      vda->plr2.key4[0] = 0;
    }
  } else {
    if (strcmp(vda->plr.key1, "M5") != 0) {
      visit_city();
    }
  }
  show_hit_enter_prompt();
}

/*
The player has come to a city that belongs to somebody else (the city's
name differs from the player's character name; the caller is at 3:0E34).
The player's word unk_0xFF is cleared, the user's state is set to 280 and
the fields of the message record in the volatile data area (vda->msg) are
used as a scratch pad that names the opponent for the battle: the city's
name (town.key0), the player's date text (last_played), the title "The
Sire" and "of <county name>" (the county record's name, cnty.key2).
The helper at 3:6284 then asks how many knights are risked in the battle.
Original address: 3:28E4.
*/
STATIC void start_city_battle(void) {
  vda->plr.unk_0xFF = 0;                 /* unk_0xFF cleared          */
  usrptr->substt = 280;                  /* the battle question       */
  strcpy(vda->msg.key0, vda->town.key0); /* the city's name           */
  strcpy(vda->msg.sent_date, vda->plr.last_played); /* the date text       */
  strcpy(vda->msg.title, "The Sire"); /* the opponent's title      */
  sprintf(vda->msg.key1, "of %s", vda->cnty.key2); /* their name */
  ask_knights_to_risk();
}

/*
The cutpurse: a thief snatches the player's gold.  The screen is cleared
(or scrolled) and the loss is announced, and the flag bit 0x200 of
status_bits asks for the rating to be recomputed.  A player who wears the
amulet (bit 0x20 of status_bits) has the thief fall at the player's feet: the
thief confesses who sent the thief (the text in other_party), joins the retinue
as a knight (knights grows by one, the amulet bit is cleared) and a message is
mailed to the sender, a player found by name with key 4
(load_other_player).  Otherwise the thief runs off; what the thief shouts back
(the text in taunt) is shown, and half of the stolen gold (the long gold)
goes to the thief's master's purse (the other player's record, plr2.gold) with
a mail message that tells the master of it.  At the end the sender's text,
thugs and the shout are cleared and the state goes back to 200.
Original address: 3:29B8.
*/
void cutpurse_encounter(void) {
  char text[80]; /* the message line being built          */

  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(ACLRSCR); /* ANSI: clear the screen               */
  } else {
    prf("\n\n\n\n\n\n"); /* scroll the old screen                */
  }
  vda->plr.status_bits |= 0x200; /* recompute the rating                 */
  print_centred_line(
      "\n\nThou hast had thy gold snatched by a clever "
      "cutpurse!");
  if (vda->plr.status_bits & 0x20) {
    /* the amulet: the thief is overcome */
    prf("\nHe has been overwhelmed by the amulet you wear, and begs "
        "your forgiveness.\n");
    prf("He informs you that he was sent by %s\n", vda->plr.other_party);
    prf("You take him into your service as a knight of your "
        "retinue\n");
    outprf(usrnum);
    clrprf();
    vda->plr.knights++;             /* one more knight                  */
    vda->plr.status_bits &= 0xFFDF; /* the amulet bit is spent          */
    /* find the sender         */
    load_other_player(vda->plr.other_party, 4);
    strcpy(vda->msg.key0, vda->plr.other_party);      /* addressee          */
    strcpy(vda->msg.sent_date, vda->plr.last_played); /* the date       */
    sprintf(text, "I was accosted by your cutpurse at %s\n", vda->plr.key1);
    strcpy(vda->msg.body, text); /* the text of the message     */
    strcat(vda->msg.body, "but he was overcome by the power of\n");
    strcat(vda->msg.body, "my magic.  He hast told me thy name,\n");
    strcat(vda->msg.body, "and thou canst be assured of my wrath!\n");
    strcpy(vda->msg.key1, vda->plr.key4);  /* signed by the player   */
    strcpy(vda->msg.title, vda->plr.key3); /* and their title   */
    store_mail_message(); /* write the message                */
    prf("A local lad comes running alongside thy steed, saying "
        "\"My %s, thy\n",
        vda->plr.key3);
    prf("staunch supporters hath sent a message to the scoundrel in "
        "thy name.\n");
    prf("It reads as follows:\"\n");
    outprf(usrnum);
    clrprf();
    prf("To: %s      Date: %s\n", vda->msg.key0, vda->msg.sent_date);
    prf("%s\n", vda->msg.body);
    prf("                From: %s %s\n\n", vda->msg.title, vda->msg.key1);
    outprf(usrnum);
    clrprf();
  } else {
    print_centred_line(
        "He rushes quickly away to divide the spoils "
        "with his master.");
    if (strlen(vda->plr.taunt) != 0) {
      print_centred_line(
          "As he rushes away down the heavily "
          "trafficked streets, he shouts back");
      sprintf(text, "\"%s\"", vda->plr.taunt); /* their shout */
      print_centred_line(text);
    }
    if (vda->plr.gold != 0) {
      /* find the master    */
      load_other_player(vda->plr.other_party, 4);
      vda->plr2.gold += vda->plr.gold; /* half the gold   */
      vda->plr2.status_bits |= 0x200;  /* recompute their rating      */
      save_player_record(&vda->plr2);
    }
    strcpy(vda->msg.key0, vda->plr.other_party);      /* addressee          */
    strcpy(vda->msg.sent_date, vda->plr.last_played); /* the date       */
    sprintf(text, "%s at %s hast met mishap with thy cutpurse!\n",
            vda->plr.key4, vda->plr.key1);
    strcpy(vda->msg.body, text); /* the text of the message     */
    strcat(vda->msg.body, "");
    sprintf(text,
            "%ld gold pieces were taken, of which half have "
            "been added\n",
            vda->plr.gold);
    strcat(vda->msg.body, text);
    strcat(vda->msg.body, "to thine own purse!  Congratulations!\n");
    strcpy(vda->msg.key1, "A loyal supporter"); /* the signature    */
    strcpy(vda->msg.title, "");
    store_mail_message(); /* write the message                */
    vda->plr.gold = 0;    /* the gold is gone                 */
  }
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLWHITE); /* ANSI colour: bright white       */
  }
  vda->plr.other_party[0] = 0; /* forget the sender, other_party  */
  vda->plr.thugs = 0;
  vda->plr.taunt[0] = 0; /* forget the shout, taunt         */
  usrptr->substt = 200;  /* back to the game                */
}

/*
A duel on the plains: the challenge for gold and potions, the choice of
weapons and the fight itself.  The player has pitched their tent on the
plains with their companion (a "farmer's daughter" when bit 0x800 of
status_bits is set, else a "strapping farm lad"; the pronouns for the
opponent follow the same bit) and throws their gauntlet at another player,
whose record is the second record of the volatile data area (vda->plr2).
The routine is run once for every input state of the duel and does the
part that belongs to the state in usrptr->substt.

State 200 is the challenge.  The player needs 200 gold at least (a potion
counts for 25 gold) or the challenge is scorned.  When the opponent can
match both the gold (+0x63) and the potions (+0x57) of the player, the
player's stakes are taken as they stand.  Otherwise the opponent offers
all they have (state 620 asks if the terms are accepted), or makes up the
shortage of one kind with the other (a potion for 25 gold), or, when they
have nothing at all, declines.  The stakes are kept as texts: the gold in
vda->plr2.typed_text, the potions in vda->plr.typed_text.  State 620 asks
the player to accept the terms and goes on to state 630, where the
weapons are chosen: the letter 'J' in vda->duel_kind means a joust, an
empty text means the duel on foot.  States 630 and 640 may end the match
at once.  State 610 and the joust run one round (draw_joust_result at
3:70C9, play_weapons_duel at 3:5A26).  The words vda->unk_0x264 and
vda->unk_0x266 count the rounds won and the rounds fought.  The first
side to win two rounds wins the stakes from the other's record; the loser
is mailed an account of the duel.  The states 1642 to 1648 are
only marks of progress.
Original address: 3:2FA7.
*/
void plains_duel_for_stakes(void) {
  char him[4]; /* "him" or "her" (the opponent)         */
  char he[4];  /* "he" or "she"                         */
  char his[4]; /* "his" or "her"                        */
  /* The four variables below stay in the frame in the original: the    */
  /* compiler did not drop the two stores to value1 and value2 and did  */
  /* not put the rounds into registers, which `volatile` reproduces.    */
  volatile int rounds;  /* the rounds fought so far (unk_0x266)  */
  volatile int losses;  /* the rounds lost                       */
  long total2;          /* the opponent's wealth in gold         */
  long amount;          /* a sum of gold, or the potions needed  */
  volatile long value2; /* the opponent's wealth (never read)    */
  volatile long value1; /* the player's wealth (never read)      */
  char companion[20];   /* the lady or the lad in the tent       */
  char line[80];        /* a line to be centred                  */
  int wins;             /* the rounds won so far (unk_0x264)     */
  int result;           /* the outcome of the last round         */

  total2 = 0;
  /* the companion and the pronouns, by the flag bit 0x800 of status_bits */
  if (vda->plr.status_bits & 0x800) {
    strcpy(companion, "farmer's daughter");
    strcpy(him, "him");
    strcpy(he, "he");
    strcpy(his, "his");
  } else {
    strcpy(companion, "strapping farm lad");
    strcpy(him, "her");
    strcpy(he, "she");
    strcpy(his, "her");
  }
  if (usrptr->substt == 200) {
    /* state 200: clear the counters and the weapon choice */
    vda->plr.unk_0xFF = 0;
    vda->plr.voters = 0;
    vda->plr.unk_0x103 = 0; /* the joust results shown   */
    vda->unk_0x264 = 0;     /* rounds won                */
    vda->unk_0x266 = 0;     /* rounds fought             */
    vda->duel_kind[0] = 0;  /* no weapon chosen yet      */
    /* the challenge, with the ANSI colours of the text */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
    }
    prfmsg(FARMRKID, companion, vda->plr2.key3, vda->plr2.key4);
    prf("\nHurling your gauntlet into the pavilion, you challenge %s "
        "to test steel with\n",
        him);
    prf("thee, if %s hast the courage.\n\n", he);
    prf("%s %s comes stumbling out of %s tent, blinking\n", vda->plr2.key3,
        vda->plr2.key4, his);
    prf("at the bright sunlight.  From behind the tent flap you hear "
        "a squeal and catch\n");
    prf("a glimpse of bare flesh, and you realize that %s, too, has "
        "been sampling the\n",
        he);
    prf("local delights.\n\n");
    outprf(usrnum);
    clrprf();
    /* what the opponent says, in two colours */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    prf("\"Courage?\" ");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
    }
    prf("booms thy adversary, ");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    prf("\"It takes no courage\n");
    prf("to face THEE, %s %s!\"\n\n", vda->plr.key3, vda->plr.key4);
    /* the stakes of the player: the gold (+0x63), the potions (+0x57) */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
    }
    prfmsg(TITTRING, l2as(vda->plr.gold), vda->plr.potions);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
    }
    outprf(usrnum);
    clrprf();
    if (vda->plr.gold + vda->plr.potions * 25 < 200) {
      /* too poor to wager: the challenge is scorned */
      prfmsg(SCORNED);
      outprf(usrnum);
      clrprf();
      usrptr->substt = 200;
      return;
    }
    if (vda->plr2.gold < vda->plr.gold ||
        vda->plr2.potions < vda->plr.potions) {
      /* the opponent cannot match both stakes: their  */
      /* wealth in gold                                */
      if ((total2 = vda->plr2.gold + vda->plr2.potions * 25) <
              vda->plr.gold + vda->plr.potions * 25 &&
          total2 != 0) {
        /* they are poorer than the player: they offer   */
        /* all they have                                 */
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("\"I came unprepared for such a challenge, and have "
            "not enough wealth upon my\n");
        prf("person to match such a wager,\" ");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLCYAN);
        }
        prf("saith thy opponent, ");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("\"but if thou wouldst\n");
        prf("accept, I offer all I have, %s pieces of gold and "
            "%u potions, as a prize\n",
            l2as(vda->plr2.gold), vda->plr2.potions);
        prf("in the unlikely event thou shouldst best me.  Is "
            "this good enough?\" (Y/N)  ");
        outprf(usrnum);
        clrprf();
        /* the stakes as texts: their gold, their potions */
        sprintf(vda->plr2.typed_text, "%s", l2as(vda->plr2.gold));
        sprintf(vda->plr.typed_text, "%u", vda->plr2.potions);
        usrptr->substt = 620;
        return;
      }
      if (total2 != 0) {
        if (vda->plr2.potions < vda->plr.potions) {
          /* short of potions: make it up with gold */
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FLYELLOW);
          }
          prf("\"I have not enough potions to match thee, "
              "but I will substitute five and twenty\n");
          prf("pieces of gold for each potion that I am "
              "shy,\" ");
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FLCYAN);
          }
          prf("saith thy opponent.  ");
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FLYELLOW);
          }
          sprintf(vda->plr.typed_text, "%u", vda->plr2.potions);
          strcpy(vda->plr2.typed_text,
                 l2as(vda->plr.gold +
                      (vda->plr.potions - vda->plr2.potions) * 25));
          prf("\"Therefore I am putting up %u potions and %s "
              "pieces of gold.\"\n",
              vda->plr2.potions, vda->plr2.typed_text);
          outprf(usrnum);
          clrprf();
          usrptr->substt = 620;
          btuinj(usrnum, 240);
          return;
        }
        /* short of gold: make it up with potions, one for */
        /* every 25 gold, the last one rounded up          */
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("\"I have not enough gold to match thee, but I will "
            "substitute one potion\n");
        prf("for every five and twenty pieces of gold that I am "
            "shy,\" ");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLCYAN);
        }
        prf("saith thy opponent.\n");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        amount = (vda->plr.gold - vda->plr2.gold) / 25;
        if ((vda->plr.gold - vda->plr2.gold) % 25) {
          amount++;
        }
        sprintf(vda->plr.typed_text, "%s", l2as(amount));
        strcpy(vda->plr2.typed_text,
               l2as(vda->plr2.gold -
                    (25 - (vda->plr.gold - vda->plr2.gold) % 25)));
        prf("\"Therefore I am putting up %u potions and %s "
            "pieces of gold.\"\n",
            (int)amount, vda->plr2.typed_text);
        outprf(usrnum);
        clrprf();
        usrptr->substt = 620;
        btuinj(usrnum, 240);
        return;
      }
      if (total2 == 0) {
        /* they have nothing at all: no wager */
        prf("Thy opponent wanders about the camp, opening packs "
            "and purses, and says,\n");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("\"I would be happy to take you up on your wager, "
            "but alas, I have no gold or\n");
        prf("potions upon me at this time.  Perhaps I can take "
            "thy gold on another day.\"\n");
        outprf(usrnum);
        clrprf();
        usrptr->substt = 200;
        btuinj(usrnum, 240);
        return;
      }
    } else {
      /* they can match both: the player's stakes stand */
      sprintf(vda->plr2.typed_text, "%s", l2as(vda->plr.gold));
      sprintf(vda->plr.typed_text, "%u", vda->plr.potions);
      prf("Your opponent makes no reply to your challenge, but "
          "only snarls at you and\n");
      prf("begins donning %s battle trappings.  You interpret this "
          "as acceptance.\n",
          his);
      outprf(usrnum);
      clrprf();
      usrptr->substt = 620;
      btuinj(usrnum, 240);
      return;
    }
  }
  if (usrptr->substt == 620) {
    /* state 620: do the terms please the player? */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLWHITE);
    }
    prfmsg(OKTERMS);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    prf("Which do you choose?  ");
    outprf(usrnum);
    clrprf();
    usrptr->substt = 630;
    return;
  }
  if (usrptr->substt == 630 || usrptr->substt == 640) {
    /* states 630 and 640: the weapons; 'J' (74) is a joust */
    wins = vda->unk_0x264;
    rounds = vda->unk_0x266;
    if (usrptr->substt == 630) {
      if (cmd_char == 'J') {
        strcpy(vda->duel_kind, "J");
      } else {
        vda->duel_kind[0] = 0;
      }
    }
    if (rounds - wins < 2 && wins < 2 && strlen(vda->duel_kind) == 0) {
      /* the match is not decided and no joust: ask again */
      usrptr->substt = 600;
      btuinj(usrnum, 240);
      return;
    }
  }
  if (usrptr->substt == 610 || vda->duel_kind[0] == 'J') {
    /* state 610 or a joust: fight one round */
    usrptr->substt = 1642;
    wins = vda->unk_0x264;
    rounds = vda->unk_0x266;
    if (strlen(vda->duel_kind) != 0) {
      result = draw_joust_result();
    } else {
      result = play_weapons_duel();
    }
    usrptr->substt = 1643;
    /* 1 = the player won the round, 0 = lost it, else a tie */
    if (result == 1) {
      rounds++;
      wins++;
    } else if (result == 0) {
      rounds++;
    }
    if (wins < 2 && rounds - wins < 2) {
      /* the match goes on: show the score */
      usrptr->substt = 1644;
      if (wins == 0) {
        sprintf(line, "\nThou hast thus far lost %d out of %d.", rounds,
                rounds);
      } else {
        sprintf(line, "\nThou hast thus far won %d out of %d.", wins, rounds);
      }
      print_centred_line(line);
      vda->unk_0x264 = wins;
      vda->unk_0x266 = rounds;
    }
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FWHITE);
      outprf(usrnum);
      clrprf();
    }
  }
  usrptr->substt = 1645;
  losses = rounds - wins;
  if (wins > 1 || losses > 1) {
    /* the match is decided: both sides' wealth, as a mark */
    usrptr->substt = 1646;
    value2 = vda->plr2.gold + vda->plr2.potions * 25L;
    value1 = vda->plr.gold + vda->plr.potions * 25L;
    usrptr->substt = 1647;
    if (wins > 1) {
      /* the player has won the match */
      prf("\n\n\n");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(XCLBLINK);
        prfmsg(FLGREEN);
        outprf(usrnum);
        clrprf();
      }
      usrptr->substt = 1648;
      print_centred_line("CONGRATULATIONS!!!  YOU WON!!!");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
        prfmsg(XCLNORM);
        outprf(usrnum);
        clrprf();
      }
      sprintf(line, "Thou hast defeated %s %s!", vda->plr2.key3,
              vda->plr2.key4);
      print_centred_line(line);
      sprintf(line, "Thou receivest %s gold pieces and %s potions.",
              vda->plr2.typed_text, vda->plr.typed_text);
      print_centred_line(line);
      /* the stakes pass from the opponent to the player */
      amount = atol(vda->plr2.typed_text);
      vda->plr.gold += amount;
      vda->plr.potions += (unsigned)atol(vda->plr.typed_text);
      vda->plr2.potions -= (unsigned)atol(vda->plr.typed_text);
      vda->plr2.gold -= amount;
      if (vda->plr2.gold < 0) {
        vda->plr2.gold = 0; /* no debts            */
      }
      if (vda->plr2.potions + (unsigned)atol(vda->plr.typed_text) <
          vda->plr2.potions) {
        vda->plr2.potions = 0; /* the count wrapped   */
      }
      vda->plr2.status_bits |= 0x200; /* work out their rating */
      save_player_record(&vda->plr2);
      prf("\n\n");
      outprf(usrnum);
      clrprf();
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
      prf("Thy purse containest %s GPs, and thou hast %u potions.  "
          "Thy charming\n",
          l2as(vda->plr.gold), vda->plr.potions);
      prf("companion, the %s, beams up at you and winks, so you\n", companion);
      prf("return to your tent, deciding to dally a bit longer "
          "upon the plain.\n\n");
      outprf(usrnum);
      clrprf();
      /* mail the loser an account of the duel, from "A Loyal */
      /* Observer"; the date is the player's (last_played)     */
      strcpy(vda->msg.key0, vda->plr2.key4);
      strcpy(vda->msg.sent_date, vda->plr.last_played);
      strcpy(vda->msg.body,
             "Your worship, while thou wast tippling in the "
             "plains, thou lost a duel \n");
      sprintf(line, "to %s %s\n", vda->plr.key3, vda->plr.key4);
      strcat(vda->msg.body, line);
      sprintf(line,
              "Thine intemperance cost thee %s GPs and %s "
              "Potions.",
              vda->plr2.typed_text, vda->plr.typed_text);
      strcat(vda->msg.body, line);
      strcpy(vda->msg.title, "");
      strcpy(vda->msg.key1, "A Loyal Observer");
      store_mail_message();
    } else if (rounds - wins > 1) {
      /* the opponent has won the match */
      prf("\n\n\n");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(XCLBLINK);
        prfmsg(FLRED);
      }
      print_centred_line("THINE OPPONENT HAST DEFEATED THEE!!!!");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(XCLNORM);
        prfmsg(FLYELLOW);
      }
      outprf(usrnum);
      clrprf();
      if (vda->plr.knights != 0) {
        /* the player has knights (+0x55) to be ashamed of */
        print_centred_line(
            "Thou hast been shamed before thy "
            "knights!");
      }
      sprintf(line,
              "Thy opponent rides off with %s of thy gold "
              "pieces and %s of thy Potions!",
              vda->plr2.typed_text, vda->plr.typed_text);
      print_centred_line(line);
      /* the stakes pass from the player to the opponent */
      amount = atol(vda->plr2.typed_text);
      vda->plr2.gold += amount;
      vda->plr2.potions += (unsigned)atol(vda->plr.typed_text);
      vda->plr2.status_bits |= 0x200; /* work out their rating */
      save_player_record(&vda->plr2);
      vda->plr.gold -= amount;
      vda->plr.potions -= (unsigned)atol(vda->plr.typed_text);
      if (vda->plr.gold < 0) {
        vda->plr.gold = 0; /* no debts            */
      }
      if (vda->plr.potions + (unsigned)atol(vda->plr.typed_text) <
          vda->plr.potions) {
        vda->plr.potions = 0; /* the count wrapped   */
      }
      vda->plr.status_bits |= 0x200; /* work out their rating */
      prf("\n\n");
      outprf(usrnum);
      clrprf();
      /* mail the winner an account of the duel */
      strcpy(vda->msg.key0, vda->plr2.key4);
      strcpy(vda->msg.sent_date, vda->plr.last_played);
      sprintf(vda->msg.body,
              "Whilst in the plains, a besotted "
              "%s %s\n",
              vda->plr.key3, vda->plr.key4);
      sprintf(line,
              "challenged thee to a duel and lost. Thou hast "
              "thus won %s GPs\n",
              vda->plr2.typed_text);
      strcat(vda->msg.body, line);
      sprintf(line, "and %s potions.  Thine honor wast unsullied!",
              vda->plr.typed_text);
      strcat(vda->msg.body, line);
      strcpy(vda->msg.title, "");
      strcpy(vda->msg.key1, "A Loyal Observer");
      store_mail_message();
      prf("Thy purse containest %s GPs and thou hast %u potions.  "
          "Thy charming\n",
          l2as(vda->plr.gold), vda->plr.potions);
      prf("companion, the %s, spits in your face and runs away, "
          "you\n",
          companion);
      prf("return to your tent, lest anyone should notice the "
          "anguish you suffer.\n\n");
      outprf(usrnum);
      clrprf();
    }
    /* the match is over: back to the menu, nothing chosen */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    outprf(usrnum);
    clrprf();
    usrptr->substt = 200;
    vda->duel_kind[0] = 0;
    vda->plr.typed_text[0] = 0;
    vda->plr2.typed_text[0] = 0;
  } else {
    usrptr->substt = 640;
  }
  btuinj(usrnum, 240);
}

/*
The battle for a city or a county, one round at a time (input state 284,
the caller is the input routine; no direct caller).  The player has just
typed how many knights they risk (the text in typed_word); an empty line
counts as none, which is the answer "run".
  - Against a King (the second record's flag bit 1) fewer than fifteen
    knights is refused at once, and the question is asked again.
  - More knights than the player has: "You don't HAVE that many!".
  - None (run): the cowardice counter (unk_0xFF) grows.  Three flights and
    the knights desert to the enemy and the player is sent home.
  - Otherwise the enemy is the county's garrison (cnty.knights) or the
    other player's knights (plr2.knights, ten per knight when they are the
    King).  No more knights fight than the enemy has.  Each side kills a
    random share (0 to the number of knights) of the other, a status table
    is shown and the losses are added to the two battle counters (unk_0x264
    the enemy's, unk_0x266 the player's).
  - The enemy wiped out: the city is taken from its ruler (a mail message
    tells the ruler), a King's city makes the winner King (take_the_throne), a
    city of the map gives its coffers away and the winner is asked to post
    a guard or to kill or spare; a player's city is paid for in ransom.
  - The player's knights wiped out: the player is sent home, the ruler is told.
  - Otherwise the new troop counts are stored and the question is asked
    again (state 284 and the run-or-fight prompt).
Original address: 3:4702.
*/
void resolve_city_battle_round(void) {
  unsigned int enemies; /* the enemy troops still standing       */
  int count;            /* the knights risked in this round      */
  unsigned int lost;    /* the player's knights lost this round  */
  unsigned int killed;  /* the enemy's troops killed this round  */
  int found;            /* result of the news insert             */
  long ransom;          /* the gold and vault of the loser       */
  char word[8];         /* "pieces", "are" or "is"               */
  char pron[4];         /* "his" or "her"                        */
  struct news item;     /* the news item for a captured player   */
  char line[82];        /* the line being added to the mail      */

  /* the typed number of knights; nothing typed means none */
  if (typed_word[0] == 0) {
    count = 0;
  } else {
    count = (int)atol(typed_word);
  }
  if (count != 0 && (vda->plr2.status_bits & 1) && count < 15 &&
      strcmp(vda->plr.key1, "M5") == 0) {
    /* a King is never attacked with fewer than fifteen knights */
    prf("You must risk at LEAST fifteen knights if you expect to win "
        "the throne!\n");
    outprf(usrnum);
    clrprf();
    usrptr->substt = 284;
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR);
    }
    prf("\n\n\n\n\n");
    outprf(usrnum);
    clrprf();
    print_centred_line("What do you do?");
    print_centred_line("(R)un or (F)ight");
    return;
  }
  if (vda->plr.knights < count) {
    /* more knights than plr.knights (+0x55) */
    prf("You don't HAVE that many!\n\n");
    outprf(usrnum);
    clrprf();
    usrptr->substt = 284;
    show_run_or_fight_prompt();
  } else {
    if (count < 0) {
      count = 0; /* a negative number is none  */
    }
    if (count == 0) {
      /* the player runs away */
      if (vda->plr.knights == 0) {
        /* (sic) no knights at all: the enemy count is set to */
        /* the player's own knights, which is zero, and so   */
        /* the city falls below                             */
        enemies = vda->plr.knights;
      } else {
        /* the flights from battle, counted in unk_0xFF */
        vda->plr.unk_0xFF++;
        if (vda->plr.unk_0xFF == 1) {
          prf("Your knights grow restive at your display of "
              "cowardice.\n");
        }
        if (vda->plr.unk_0xFF == 2) {
          prf("Your retinue threatens to abandon you if you "
              "continue to shame them.\n");
        }
        if (vda->plr.unk_0xFF == 3) {
          prf("Your knights have abandoned you and driven you "
              "away in disgrace!\n");
          prf("They have joined the forces of %s %s!\n", vda->plr2.key3,
              vda->plr2.key4);
          /* the knights join the garrison (cnty.knights) */
          vda->cnty.knights += vda->plr.knights;
          vda->plr.knights = 0;
          vda->plr.status_bits |= 0x200;
        }
        outprf(usrnum);
        clrprf();
        /* fewer than three flights: ask again, else home */
        if (vda->plr.unk_0xFF < 3) {
          usrptr->substt = 284;
          return;
        }
        vda->plr.unk_0xFF = 0;
        usrptr->substt = 200;
        btuinj(usrnum, 240);
        return;
      }
    } else {
      /* a real round: the cowardice counter starts again */
      vda->plr.unk_0xFF = 0;
      strcpy(word, "are");
      /* the enemy: the garrison (cnty.knights) or the other */
      /* player's knights (plr2.knights)                     */
      if (vda->cnty.kind == 0) {
        enemies = vda->cnty.knights;
      } else {
        enemies = vda->plr2.knights;
        if (vda->plr2.status_bits & 1) {
          enemies = vda->plr2.knights * 10;
          prf("The %s's sorcerer creates ten warriors for each "
              "royal knight!\n",
              king_rec.key3);
          prf("Therefore, thou art battling %d opponents.\n", enemies);
        }
      }
      /* one against one: no more knights than enemies fight */
      if (count > enemies) {
        prf("Chivalry demands one upon one combat.  Excess "
            "knights must wait their turn.\n\n");
        count = enemies;
      }
      if (count == 1) {
        strcpy(word, "is");
      }
      prf("\n%d of thy knights %s advancing upon the enemy.\n", count, word);
      outprf(usrnum);
      clrprf();
      /* each side kills a share of 0 to count of the other */
      killed = (int)(((long)rand() * (count + 1)) / 32768L);
      lost = (int)(((long)rand() * (count + 1)) / 32768L);
      vda->plr.knights -= lost; /* the knights left */
      if (lost != 0) {
        vda->plr.status_bits |= 0x200;
      }
      vda->unk_0x266 += lost; /* the player's total losses */
      /* the enemy troops left, after the player's kills */
      if (killed <= enemies) {
        enemies -= killed;
      } else {
        killed = enemies; /* no more than there are */
        enemies = 0;
      }
      if (vda->cnty.kind == 0) {
        vda->cnty.knights -= killed;
      } else {
        vda->plr2.knights -= killed;
      }
      vda->unk_0x264 += killed; /* the enemy's total losses  */
      /* the table of the round */
      prf("     STATUS of the BATTLE\n");
      prf("    ~~~~~~~~~~~~~~~~~~~~~~\n");
      prf("   YOU               THEM\n");
      prf("%6u     dead    %6u\n", lost, killed);
      prf("%6d    remain   %6u\n\n", vda->plr.knights, enemies);
      outprf(usrnum);
      clrprf();
    }
    /* the round is over: who is left standing? */
    if (enemies == 0) {
      /* the enemy is wiped out: the city falls */
      vda->plr.status_bits |= 0x200;
      if (vda->cnty.kind == 0) {
        /* a city of the map: the ruler is told by mail */
        sprintf(vda->msg.body, "%s %s hast captured thy city!\n", vda->plr.key3,
                vda->plr.key4);
        sprintf(line,
                "%s at %s was overthrown at a cost of %d of "
                "thy knights.\n",
                vda->cnty.key2, vda->cnty.key0, vda->unk_0x264);
        strcat(vda->msg.body, line);
        if (strcmp(vda->plr.key1, "M5") != 0) {
          strcpy(word, "pieces");
          if (vda->town.coffers == 1) {
            word[5] = 0;
          }
          sprintf(line,
                  "%u %s of gold disappeared from thy "
                  "coffers.\n",
                  vda->town.coffers, word);
          strcat(vda->msg.body, line);
        }
        if (lost != 0) {
          sprintf(line,
                  "Thy valiant warriors fought bravely, "
                  "killing %d of the enemy.\n",
                  vda->unk_0x266);
        } else {
          sprintf(line,
                  "The battle was a disaster!  Not one of "
                  "thine enemies knights were slain!\n");
        }
        strcat(vda->msg.body, line);
        store_mail_message();
        if (!(vda->plr.status_bits & 1)) {
          if (vda->plr.knights != 0) {
            strcpy(vda->town.key0, vda->plr.key4);
          } else {
            vda->town.key0[0] = 0;
          }
        }
        vda->cnty.knights = 0; /* no garrison left      */
        if (strcmp(vda->plr.key1, "M5") != 0) {
          if (vda->plr.knights != 0) {
            /* a King frees the city; others loot it */
            if (vda->plr.status_bits & 1) {
              prf("All hail %s %s the Magnificent and "
                  "Merciful!\n",
                  vda->plr.key3, vda->plr.key4);
              prf("Thou hast freed the city from the "
                  "tyrannical %s!\n\n",
                  vda->town.key0);
              vda->town.key0[0] = 0;
            } else {
              prf("Thou art victorious!  Thou hast won "
                  "the city!  Thy surviving warriors\n");
              prf("begin looting and pillaging, as is "
                  "their right by custom.\n\n");
            }
            outprf(usrnum);
            clrprf();
            usrptr->substt = 200; /* back to the map    */
            if (!(vda->plr.status_bits & 1)) {
              advise_posting_a_guard();
            }
          } else {
            if (!(vda->plr.status_bits & 1)) {
              prf("Thou hast slain thine enemies, but "
                  "thou has lost all thy retinue.  "
                  "Alas,\n");
              prf("thou hast no one to claim thy city "
                  "for thee.  'Tis but an empty "
                  "victory.\n");
              outprf(usrnum);
              clrprf();
              vda->cnty.knights = 0;
              usrptr->substt = 200;
              btuinj(usrnum, 240);
            }
          }
          /* the city's coffers (town.coffers): the winner */
          /* gets half of the gold                         */
          if (vda->town.coffers != 0) {
            prf("\nHalf the gold in the coffers disappeared "
                "during the foray.  You take the\n");
            prf("remaining %u gold pieces and place them in "
                "your purse.\n\n",
                vda->town.coffers >> 1);
            vda->plr.gold += vda->town.coffers >> 1;
            vda->town.coffers = 0;
          } else {
            prf("\nUnfortunately, the tax coffers were "
                "found to be empty of gold pieces.\n\n");
          }
          outprf(usrnum);
          clrprf();
          /* the city and the county are written back */
          save_city_record(&vda->town.key1);
          save_county_record(vda->plr.key1);
        } else {
          /* the King's own city: the winner takes the throne */
          take_the_throne();
          return;
        }
        if (vda->plr.knights != 0 && !(vda->plr.status_bits & 1)) {
          ask_kill_or_spare();
        }
      } else {
        /* the other player is captured and pays a ransom: */
        /* their purse (plr2.gold) and their vault (plr2.vault) */
        sprintf(vda->msg.body,
                "%s %s hast captured thee at "
                "%s!\n",
                vda->plr.key3, vda->plr.key4, vda->plr.key1);
        sprintf(line,
                "%d of thy knights were lost.  They slew %d "
                "of their opponents.\n",
                vda->unk_0x264, vda->unk_0x266);
        strcat(vda->msg.body, line);
        ransom = vda->plr2.gold + vda->plr2.vault;
        strcpy(word, "pieces");
        item.key0 = time(NULL);
        sprintf(item.line,
                "%s %s hast been captured by "
                "%s\n%s, who received a ransom of %s %s of "
                "Gold!",
                vda->plr2.key3, vda->plr2.key4, vda->plr.key3, vda->plr.key4,
                l2as(ransom), word);
        count = 0;         /* tries at the insert    */
        setbtv(news_file); /* the news file          */
        do {
          found = dinsbtv(&item);
          item.key0++;
          count++;
        } while (found == 0 && count < 10);
        rstbtv();
        if (ransom == 1) {
          word[5] = 0; /* "piece" for one      */
        }
        sprintf(line,
                "%ld gold %s from thy purse and vault were "
                "delivered up as ransom.\n",
                ransom, word);
        strcat(vda->msg.body, line);
        sprintf(line,
                "Thou hast been safely returned to "
                "Camelot.\n");
        strcat(vda->msg.body, line);
        store_mail_message();
        if (vda->plr2.status_bits & 0x800) {
          strcpy(pron, "his");
        } else {
          strcpy(pron, "her");
        }
        prf("Thou hast captured thy opponent!  Friends and family "
            "of the defeated\n");
        prf("%s %s give you %s %s gold pieces as ransom.\n", vda->plr2.key3,
            vda->plr2.key4, pron, l2as(ransom));
        vda->plr.gold += vda->plr2.gold;
        vda->plr2.gold = 0;
        vda->plr.vault += vda->plr2.vault;
        vda->plr2.vault = 0;
        strcpy(vda->plr2.key1, "M5"); /* sent home to Camelot */
        prf("You now have %s GPs in the vault and %s in thy "
            "purse\n\n",
            l2as(vda->plr.vault), l2as(vda->plr.gold));
        outprf(usrnum);
        clrprf();
        vda->plr2.status_bits |= 0x200; /* rate them again   */
        save_player_record(&vda->plr2); /* their record      */
        usrptr->substt = 200;
        btuinj(usrnum, 240);
      }
    } else {
      /* enemies are left: the player has lost only when no  */
      /* knight of theirs is left                             */
      if (vda->plr.knights == 0) {
        /* all the player's knights are dead */
        usrptr->substt = 200;
        btuinj(usrnum, 240);
        vda->plr.status_bits |= 0x200;
        battle_lost_all_knights(enemies); /* the enemies left */
        sprintf(vda->msg.body, "%s %s attacked %s at %s.\n", vda->plr.key3,
                vda->plr.key4, vda->cnty.key2, vda->cnty.key0);
        sprintf(line,
                "%d of thy knights were slain, but your "
                "forces slew the entire company\n",
                vda->unk_0x264);
        strcat(vda->msg.body, line);
        sprintf(line,
                "of %d attackers.  Great honor is due the "
                "remaining %d defenders!\n",
                vda->unk_0x266, vda->cnty.knights);
        strcat(vda->msg.body, line);
        if (vda->cnty.kind != 0) {
          sprintf(line,
                  "They captured %s %s and demanded "
                  "ransom!\n",
                  vda->plr.key3, vda->plr.key4);
          strcat(vda->msg.body, line);
          sprintf(line,
                  "%ld gold pieces and %u potions have "
                  "been collected for thee!\n",
                  vda->plr.gold + vda->plr.vault, vda->plr.potions);
          strcat(vda->msg.body, line);
          vda->plr.gold = 0;    /* purse, vault and      */
          vda->plr.vault = 0;   /* potions (+0x57) go    */
          vda->plr.potions = 0; /* to the ruler          */
        }
        store_mail_message();
      }
    }
    /* store the troops left: the garrison, or the other player's */
    /* knights (a King's count is one tenth, rounded up)          */
    if (vda->cnty.kind == 0) {
      vda->cnty.knights = enemies;
      save_county_record(vda->plr.key1);
    } else if (vda->plr2.status_bits & 1) {
      vda->plr2.knights = enemies / 10 + 1;
    } else {
      vda->plr2.knights = enemies;
    }
    /* both sides still stand: ask run or fight again */
    if (enemies != 0 && vda->plr.knights != 0) {
      usrptr->substt = 284;
      show_run_or_fight_prompt();
    }
  }
}

/*
The once-a-day check when a game session starts.  The player's own
record is read (DATAFILE, key 0 = the user-ID, no lock) and today's date
is made into a "mm/dd/yy" text.  When the player has no record the date
text is only stored in their record and the helper at 3:6314 runs.  When
the record's date text (last_played) names another day, this is the first
session of the day: today's date is stored, the three words moves_used,
jousts_used and joust_losses are cleared, the flag bits 0x000C and 0x0440
of status_bits are cleared and bit 0x0200 is set (save_player_record saves only
a record with this bit, and works out its rating again); the "new day" flag is
passed to the Camelot start-up (2:BB03).  On the same day, when a credit
amount is stored in flat_rate, those credits are given back with
dedcrd and the player is told so.  The record is written back with
dupdbtv and a failure of that write is reported to the sysop.  Last, a
user who is not in state 25 is moved to the state that 2:BB03 returns.
Original address: 3:57BB.
*/
void check_new_day_on_logon(void) {
  int found;              /* did the player's record exist?        */
  char text[10];          /* today's date as "mm/dd/yy"            */
  char dupok;             /* result of the record update           */
  char newday;            /* 1 when the date changed              */
  struct dosdate_t today; /* today's date from DOS                 */

  setbtv(player_file);
  found = obtbtv(vda, uacoff(usrnum)->userid, 0, 5);
  _dos_getdate(&today);
  sprintf(text, "%2u/%2u/%2u", today.month, today.day, today.year % 100);
  if (found) {
    newday = 0;
    if (date_text_to_day_number(vda->plr.last_played) !=
        date_text_to_day_number(text)) {
      /* the first session of a new day */
      newday = 1;
      strcpy(vda->plr.last_played, text); /* today's date      */
      vda->plr.status_bits &= 0xFFF3;     /* status_bits: heat */
      vda->plr.moves_used = 0;            /* daily words,      */
      vda->plr.jousts_used = 0;           /*   moves, jousts   */
      vda->plr.joust_losses = 0;          /*   and losses      */
      vda->plr.status_bits &= 0xFBBF;
      vda->plr.status_bits |= 0x200; /* rate them again   */
    } else if (flat_rate != 0) {
      dedcrd(-flat_rate, 1); /* give the credits back */
      prf("You have played already today.  Your credits have been "
          "restored.\n");
      outprf(usrnum);
      clrprf();
    }
    dupok = dupdbtv(vda);
    rstbtv();
    if (!dupok) {
      report_game_error("Duplicate collision during user update");
    }
  } else {
    rstbtv();
    strcpy(vda->plr.last_played, text); /* a new player      */
    create_new_player();
  }
  if (usrptr->substt != 25) {
    usrptr->substt = show_status_and_pay_wages(newday);
  }
}

/*
Looks a player up in the player file (DATAFILE) by the key value and the
key number given (4 is the character's name, the way the callers use it)
and leaves the record in the second player record of the volatile data area,
plr2 (+0x110).  Returns the Btrieve result: non-zero when the record
was found.
Original address: 3:59D2.
*/
int load_other_player(char* key,  /* the key value to look for             */
                      int keynum) /* the key number of the lookup          */
{
  int found; /* result of the Btrieve read            */

  setbtv(player_file);
  found = obtbtv(&vda->plr2, key, keynum, 5);
  rstbtv();
  return (found);
}

/*
A duel on an open plain between the player and a stranger who is picked
by chance.  The screen is cleared (ANSI) or scrolled, the player's
weapons (cmd_char, '1' to '3' taken to 0 to 2: mace and dagger, net
and trident, sword and shield) and the stranger's, drawn at random, are
named.  The same weapons give the tie message DUELTIE (state 640,
returns -1).  Otherwise one of the 13 duel texts DUEL1 + 0 to 12 is shown
(the player's weapons and the stranger's choose the group, chance picks
within it).  Returns 0 when the text is one of the lost duels (0 and 1,
6 to 9, 12) and 1 when the player wins; the state becomes 640.
Original address: 3:5A26.
*/
STATIC int play_weapons_duel(void) {
  char pick;        /* the stranger's weapons, 0 to 2        */
  int mine;         /* the same, as a word                   */
  char weapons[20]; /* the weapons named in words            */
  int duel;         /* the number of the duel message        */

  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(ACLRSCR); /* ANSI: clear the screen  */
    prfmsg(FLGREEN); /* ANSI colour: green      */
  } else {
    prf("\n\n\n\n\n\n\n\n"); /* scroll the old screen   */
  }
  prf("\n\n");
  cmd_char -= '1';                            /* '1' to '3' becomes 0 to 2 */
  pick = (char)(((long)rand() * 3) / 32768L); /* the stranger's choice   */
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLCYAN); /* ANSI colour: cyan       */
  }
  if (cmd_char == 0) {
    strcpy(weapons, "a mace and dagger");
  } else if (cmd_char == 1) {
    strcpy(weapons, "a net and trident");
  } else {
    strcpy(weapons, "a sword and shield");
  }
  prf("\n\nThou art standing upon an open plain with %s.\n", weapons);
  if (!pick) {
    strcpy(weapons, "a mace and dagger");
  } else if (pick == 1) {
    strcpy(weapons, "a net and trident");
  } else {
    strcpy(weapons, "a sword and shield");
  }
  prf("\nThy opponent, carrying %s, emerges from the camp.\n\n", weapons);
  outprf(usrnum);
  clrprf();
  if ((mine = pick) == cmd_char) {
    /* the same weapons: a tie */
    prfmsg(DUELTIE);
    outprf(usrnum);
    clrprf();
    usrptr->substt = 640;
    return (-1);
  }
  switch (cmd_char) {
    case 0:
      duel = (mine - 1) * 2 + (unsigned)(((long)rand() * 2) / 32768L);
      break;
    case 1:
      if (pick) {
        duel = (int)(((long)rand() * 2) / 32768L) + 6;
      } else {
        duel = (int)(((long)rand() * 2) / 32768L) + 4;
      }
      break;
    case 2:
      if (pick) {
        duel = (int)(((long)rand() * 3) / 32768L) + 10;
      } else {
        duel = (int)(((long)rand() * 2) / 32768L) + 8;
      }
      break;
  }
  prfmsg(DUEL1 + duel);
  outprf(usrnum);
  clrprf();
  usrptr->substt = 640;
  if (duel < 2 || (duel > 5 && duel < 10) || duel == 12) {
    return (0);
  }
  return (1);
}

/*
The player asks for help.  The sex of the adviser is picked by chance and
three words are made from it: the object ("him" or "her"), the subject ("he" or
"she") and the possessive ("his" or "her").  In Camelot (map place "M5") a user
who is not in state 200 is shown the sage's message MMHELP and the main menu
(KMAINMNU for the King, bit 1 of status_bits, else MAINMENU), then two
centred lines about choosing a letter, and the state becomes 10.  Anywhere
else the farmer's message QMHELP is shown with the possessive twice, the
object and the subject, and the state becomes 300.
Original address: 3:5CBE.
*/
void ask_for_help_in_camelot(void) {
  char obj[4];  /* "him" or "her"                        */
  char subj[4]; /* "he" or "she"                         */
  char poss[4]; /* "his" or "her"                        */

  /* pick the adviser's sex by chance and make the three words */
  if ((int)(((long)rand() * 2) / 32768L) == 0) {
    strcpy(obj, "him");
    strcpy(subj, "he");
    strcpy(poss, "his");
  } else {
    strcpy(obj, "her");
    strcpy(subj, "she");
    strcpy(poss, "her");
  }
  if (strcmp(vda->plr.key1, "M5") == 0 && usrptr->substt != 200) {
    /* in Camelot: the sage shows the menu */
    prfmsg(MMHELP, obj, subj);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR);
    } else {
      prf("\n\n\n");
    }
    if (vda->plr.status_bits & 1) {
      prfmsg(KMAINMNU, " ");
    } else {
      prfmsg(MAINMENU, " ");
    }
    prf("\n");
    /* two centred lines that tell them what to enter */
    print_centred_line(
        "\"Tell me the letter of the selection for which "
        "you need assistance.\" ");
    print_centred_line(
        "For an overview, enter  A        To exit help, "
        "enter  X");
    usrptr->substt = 10;
  } else {
    /* elsewhere: the farmer */
    prfmsg(QMHELP, poss, poss, obj, subj);
    prf("\n\n");
    usrptr->substt = 300;
  }
  outprf(usrnum);
  clrprf();
}

/*
Hiring knights.  Two states of the user are served here.  In any state but 114
the price of one knight is read from the options file
(KKNTPRIC for the King, KNTPRIC for the others, BMKTPRIC at the map
places "A0" and "Z9", the black market) and the number they can
pay for (the gold (+0x63) divided by the price) is worked out.  With no
money the player is scolded and goes back to the game (state 200 at "A0"
and "Z9", else 110); otherwise they are asked how many knights they wish to
hire and the state becomes 114.  In state 114 the typed number
(typed_word) is read; a negative one calls the helper at 3:965F.
Otherwise bit 0x200 of status_bits is set, the price is read again and,
when the gold covers the number times the price, the knights (+0x55) are
added, the cost is taken from the gold and the player is told how many
knights and how much gold they have now; if not, the player is scolded.  At the
end the output is sent and the state goes to 200 or 110 as above.
Original address: 3:5E6D.
*/
void hire_knights(void) {
  char* opt;    /* the price option text (allocated)     */
  long cost;    /* the price of the knights asked for    */
  long most;    /* the most knights they can pay for     */
  char word[8]; /* "knight" or "knights"                 */
  int price;    /* the price of one knight               */
  int count;    /* the number of knights asked for       */

  if (usrptr->substt != 114) {
    setmbk(option_msgs);
    if (vda->plr.status_bits & 1) {
      opt = stgopt(KKNTPRIC);
    } else {
      opt = stgopt(KNTPRIC);
    }
    if (strcmp(vda->plr.key1, "A0") == 0 || strcmp(vda->plr.key1, "Z9") == 0) {
      opt = stgopt(BMKTPRIC);
    }
    rstmbk();
    price = (int)atol(opt);
    galfree(opt);
    most = vda->plr.gold / price;
    if (most == 0) {
      scold_penniless_player();
      if (strcmp(vda->plr.key1, "A0") == 0 ||
          strcmp(vda->plr.key1, "Z9") == 0) {
        usrptr->substt = 200;
      } else {
        usrptr->substt = 110;
      }
    } else {
      usrptr->substt = 114;
      prf("\nHow many knights wouldst thou hire?  (Max=%s)   ", l2as(most));
      outprf(usrnum);
      clrprf();
    }
  } else {
    prf("\n");
    count = (int)atol(typed_word);
    if (count < 0) {
      scold_jester();
    } else {
      vda->plr.status_bits |= 0x200;
      setmbk(option_msgs);
      if (vda->plr.status_bits & 1) {
        opt = stgopt(KKNTPRIC);
      } else if (strcmp(vda->plr.key1, "A0") == 0 ||
                 strcmp(vda->plr.key1, "Z9") == 0) {
        opt = stgopt(BMKTPRIC);
      } else {
        opt = stgopt(KNTPRIC);
      }
      rstmbk();
      price = (int)atol(opt);
      cost = (long)price * count;
      galfree(opt);
      if (vda->plr.gold < cost) {
        scold_penniless_player();
      } else {
        vda->plr.knights += count; /* the knights hired */
        vda->plr.gold -= cost;     /* the gold paid     */
        if (vda->plr.knights != 1) {
          strcpy(word, "knights");
        } else {
          strcpy(word, "knight");
        }
        prf("\nThou hast %u %s attending thee\n", vda->plr.knights, word);
        prf("and thy purse containest %s gold pieces\n", l2as(vda->plr.gold));
      }
    }
    outprf(usrnum);
    clrprf();
    usrptr->substt =
        (strcmp(vda->plr.key1, "A0") == 0 || strcmp(vda->plr.key1, "Z9") == 0)
            ? 200
            : 110;
  }
}

/*
A small message routine: the "hit Enter" line is shown.  A player with
ANSI turned on first gets the colour message (message 237), then every
player gets message 69, and the output is sent.
Original address: 3:623A.
*/
void show_hit_enter_prompt(void) {
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FCYAN); /* the colour, ANSI only     */
  }
  prfmsg(HITENTER); /* the "hit Enter" line      */
  outprf(usrnum);
  clrprf();
}

/*
The battle question.  The user's state is set to 280 (the answer to
the question is read in that state).  A player who has knights (the count,
plr.knights) is asked how many of them they will risk in the battle; one
without knights skips the question: the two words unk_0x264 and unk_0x266
of the volatile data area are cleared, the typed number is set to "0"
and the routine at 3:4702 carries on with the battle.
Original address: 3:6284.
*/
void ask_knights_to_risk(void) {
  usrptr->substt = 280; /* the battle question       */
  if (vda->plr.knights != 0) {
    /* the number of knights */
    prf("\nHow many of thy %d knights wilt thou risk this battle? ",
        vda->plr.knights);
    outprf(usrnum);
    clrprf();
  } else {
    vda->unk_0x264 = vda->unk_0x266 = 0; /* two words cleared         */
    strcpy(typed_word, "0");             /* no knights sent           */
    resolve_city_battle_round();
  }
}

/*
A new player starts the game.  Their title is "Lady" or "Lord" by the sex
in their account (the status_bits are 0x0000 for a lady and 0x0800 for a
lord; an ANSI user also gets 0x0200, rate them again), and they are welcomed.
The record is then set up as a starting character: their name is the user-ID
(key4), they stand in Camelot ("M5", the map place in key1), have 20 knights,
no potions, standing 0, no daily counts (moves_used, jousts_used,
joust_losses), no highwaymen hired against them (thugs), 300 gold (gold, a
long), 100 in the vault (vault, a long) and an empty map (map_seen[10]: all
clear, only entry 5, the King's place, holds 0x1000).  The record is
inserted into the player file.  When another player already has the name,
the name is made unique by adding a two digit number (cut to 28 characters
first when it is too long) until it is free (or 99 numbers have been
tried), and the player is told their new name.  Last the user is put in state
25 and asked whether they want to be known by a different name while they
play.
Original address: 3:6314.
*/
STATIC void create_new_player(void) {
  unsigned char i; /* the map entry, the number    */
  char found;      /* the result of the file call  */

  if (uacoff(usrnum)->sex != 'M') {
    strcpy(vda->plr.key3, "Lady");
    vda->plr.status_bits = 0;
  } else {
    vda->plr.status_bits = 0x800;
    strcpy(vda->plr.key3, "Lord");
  }
  if (uacoff(usrnum)->ansifl & 1) {
    vda->plr.status_bits += 0x200; /* rate them again           */
  }
  prf("\nWelcome to Excalibur! %s %s.\n\n\n", vda->plr.key3,
      uacoff(usrnum)->userid);
  outprf(usrnum);
  clrprf();
  strcpy(vda->plr.key0, uacoff(usrnum)->userid); /* their user-ID    */
  strcpy(vda->plr.key4, vda->plr.key0);          /* their name, the same      */
  strcpy(vda->plr.key1, "M5");                   /* they start in Camelot     */
  vda->plr.knights = 20;                         /* knights (+0x55)           */
  vda->plr.potions = 0;                          /* potions (+0x57)           */
  vda->plr.standing = 0;                         /* standing (+0x59)          */
  vda->plr.moves_used = 0;                       /* daily counts,             */
  vda->plr.jousts_used = 0;                      /*   moves, jousts           */
  vda->plr.joust_losses = 0;                     /*   and losses              */
  vda->plr.gold = 300L;                          /* gold (+0x63)              */
  vda->plr.vault = 100L;                         /* vault (+0xD3)             */
  vda->plr.thugs = 0;
  for (i = 0; i < 10; i++) {
    if (i == 5) {
      vda->plr.map_seen[i] = 0x1000L; /* the King's place       */
    } else {
      vda->plr.map_seen[i] = 0L;
    }
  }
  setbtv(player_file);
  found = qrybtv(vda->plr.key4, 4, 55); /* is the name taken?        */
  if (!found) {
    found = dinsbtv(vda);
    rstbtv();
    if (!found) {
      report_game_error("Duplicate collision new user");
    }
  } else {
    prf("There is already a player using the name of %s.\n", vda->plr.key4);
    found = 1;
    for (i = 1; found && i < 100; i++) {
      if (strlen(vda->plr.key4) < 29) {
        sprintf(vda->plr.key4, "%s%02d", vda->plr.key0, i);
      } else {
        strncpy(vda->plr.key4, vda->plr.key0, 28);
        if (i < 10) {
          strcat(vda->plr.key4, "0");
        }
        itoa(i, vda->plr.typed_text, 10);
        strcat(vda->plr.key4, vda->plr.typed_text);
        vda->plr.typed_text[0] = 0;
      }
      found = qrybtv(vda->plr.key4, 4, 55);
    }
    dinsbtv(vda);
    rstbtv();
    prf("Therefore you are being assigned the name %s.\n", vda->plr.key4);
  }
  usrptr->substt = 25;
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLBLUE);
  }
  print_centred_line(
      "Dost thou wish to be known by a different name "
      "whilst");
  print_centred_line(
      "dallying in the kingdom of Excalibur! ?  "
      "If so, enter Y. ");
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLWHITE);
  }
  outprf(usrnum);
  clrprf();
}

/*
A forced decision.  A player who is not yet in state 285 is told their
fate (message 88, then message 173 with their title, key3) and put in that
state.  In that state the answer is read from cmd_char: K (kill) shows
message 171 and clears the city's flag bits (town.flag_bits); S (spare)
shows message 151 and sets them to 2.  Any other answer is told that they
MUST decide.  After a valid answer the user is put in state 286.
Original address: 3:680A.
*/
void ask_kill_or_spare(void) {
  if (usrptr->substt != 285) {
    prfmsg(LDRSFATE);
    prfmsg(ROTINHEL, vda->plr.key3); /* their title               */
    outprf(usrnum);
    clrprf();
    usrptr->substt = 285;
    return;
  }
  switch (cmd_char) {
    case 'K':
      prfmsg(RIVULETS);
      vda->town.flag_bits = 0; /* the city's flag_bits      */
      break;
    case 'S':
      prfmsg(PIGEONS);
      vda->town.flag_bits = 2;
      break;
    default:
      prf("\nMy %s, you MUST decide.\n", vda->plr.key3);
      prf("(K)ill them, or (S)pare them?\n");
      outprf(usrnum);
      clrprf();
      return;
  }
  outprf(usrnum);
  clrprf();
  usrptr->substt = 286;
}

/*
A battle is lost.  Every knight of the player has fallen.  The number of
enemies still standing is given (zero when the enemy fell too).  With
none left the player is only told that there is little to celebrate.
Otherwise the player tries to run: a chance of one in the number of the
remaining enemies (a roll from 0 to the count less one: 0 or 1 lets them
escape) wins; any other roll gets them captured.  A captured
player is sent back to Camelot ("M5"); their potions, their gold and their
vault (potions, gold, vault) go to the other player's record (plr2), the
captured player has nothing left of them, their daily counts are reset and both
records are marked "rate again" (status_bits, 0x200) and the other player's is
saved.
Original address: 3:6924.
*/
STATIC void battle_lost_all_knights(unsigned int enemies_left) {
  int roll; /* the chance to escape          */

  prf("Thou hast lost the battle!  All of thy knights hath fallen.\n");
  if (enemies_left != 0) {
    prf("%u of thy opponents remain standing. You attempt to escape,\n",
        enemies_left);
    roll = (int)(((long)rand() * enemies_left) / 32768L);
    if (roll <= 1) {
      prf("and are successful.  Capture would have cost thee "
          "heavily.\n");
      outprf(usrnum);
      clrprf();
    } else {
      prf("but you are, unfortunately, captured.  Thou art "
          "returned to\n");
      prf("Camelot in exchange for your purse, any gold which "
          "thou hast\n");
      prf("in the vaults, and any potions thou mayest possess.\n");
      outprf(usrnum);
      clrprf();
      strcpy(vda->plr.key1, "M5");           /* back in Camelot     */
      vda->plr2.potions += vda->plr.potions; /* the potions   */
      vda->plr2.gold += vda->plr.gold;       /* the gold      */
      vda->plr2.vault += vda->plr.vault;     /* the vault      */
      prf("Thou canst not make any more moves for this day, nor "
          "canst thou\n");
      prf("be allowed to joust until thy wounds heal, which, with "
          "the magical\n");
      prf("assistance of Camelot surgeons, wilt be upon the "
          "morrow.\n\n");
      outprf(usrnum);
      clrprf();
      vda->plr.moves_used = 20; /* the daily counts    */
      vda->plr.joust_losses = 5;
      vda->plr.jousts_used = 12;
      vda->plr.potions = 0;          /* no potions left     */
      vda->plr.gold = 0L;            /* no gold left        */
      vda->plr.vault = 0L;           /* no vault            */
      vda->plr.status_bits |= 0x200; /* rate them again     */
      vda->plr2.status_bits |= 0x200;
      save_player_record(&vda->plr2);
    }
  } else {
    prf("All thy knights hath fallen, but thine enemy hast been "
        "vanquished!\n");
    prf("Alone and injured, there is naught thou canst do, and thou "
        "canst\n");
    prf("find but little cause to celebrate.\n\n");
    outprf(usrnum);
    clrprf();
  }
}

/*
A wandering mishap on the map.  The player is told they have wandered into
the realm of wizards and dragons.  They lose a share of their knights (their
count in knights, divided by a number from 1 to 9; nobody is lost when the
share comes to nothing), and they reappear at a random place of the map (a
letter A-Z and a digit 0-9, key1), which is announced centred.  The city
routine at 3:1C83 then takes over for the new place and the rating is
marked to be calculated again (status_bits, 0x200).
Original address: 3:6B64.
*/
STATIC void wander_off_the_map(void) {
  char text[80];     /* the line shown centred        */
  unsigned int lost; /* divisor, then knights lost   */

  prf("\n\nThou hast wandered into the realm of wizards and dragons.\n");
  prf("Heaven only knows if or where thou shalt show up again!\n");
  outprf(usrnum);
  clrprf();
  lost = (int)(((long)rand() * 9) / 32768L) + 1; /* a divisor from 1 to 9  */
  lost = vda->plr.knights / lost;                /* the share lost         */
  if (lost == 0) {
    prf("By the grace of God, nobody has been lost.\n");
  } else {
    vda->plr.knights -= lost;
    prf("Sadly, %d of thy knights were lost.\n", lost);
    prf("Thou hast but %u of thy retinue left.\n", vda->plr.knights);
    outprf(usrnum);
    clrprf();
  }
  vda->plr.key1[0] =
      (char)(((long)rand() * 26) / 32768L) + 'A'; /* the letter */
  vda->plr.key1[1] = (char)(((long)rand() * 10) / 32768L) + '0'; /* the digit */
  vda->plr.key1[2] = 0;
  prf("\n");
  outprf(usrnum);
  clrprf();
  sprintf(text, "Thou hast magically reappeared in the kingdom at %s.",
          vda->plr.key1);
  print_centred_line(text);
  arrive_at_map_place(0);
  vda->plr.status_bits |= 0x200; /* rate them again               */
}

/*
Reading the mail (the O command of the Camelot menu, and the later
answers).  The typed
letter is kept in cmd_char.  When it is "X" (exit) only the way back
is chosen: the state becomes 200 (out in the country) or 110 (in
Camelot).  Otherwise the message file is
opened and the player's mail is looked up by their character name (the key,
key4); the number of messages they have already read, unk_0xFF, is stepped
over.
State other than 550: with no message left the player is told their
mailbox is empty and the count is cleared.  Otherwise the count goes up
by one and the next message is shown (the title and name of the reader,
the date, the text, the sender), and the question "(K)eep it, or
(T)rash it?" sets state 550.
State 550: the answer to that question has come in.  The messages
already read are stepped over again; when the answer is "T" the message
is deleted, the count goes down and the
Master of the post burns it.  When more mail follows the player is asked
to press Enter (state 560), otherwise they are sent back to the map
(state 200, or 110 in Camelot) with an injected Enter.
Original address: 3:6D07.
*/
void read_mail(void) {
  int i;     /* the messages stepped over     */
  int found; /* the result of the file call   */

  if (cmd_char == 'X') {
    if (strcmp(vda->plr.key1, "M5")) {
      usrptr->substt = 200;
    } else {
      usrptr->substt = 110;
    }
    return;
  }
  setbtv(msg_file);
  found = obtbtv(&vda->msg, vda->plr.key4, 0, 5); /* their first message */
  if (usrptr->substt != 550) {
    for (i = 0; vda->plr.unk_0xFF > i; i++) {
      found = anpbtv(&vda->msg, 6); /* the next message    */
    }
    if (!found) {
      prf("\nSorry m'%s, but thy mailbox is empty right now.\n\n",
          vda->plr.key3);
      outprf(usrnum);
      clrprf();
      rstbtv();
      vda->plr.unk_0xFF = 0;
      return;
    }
    rstbtv();
    vda->plr.unk_0xFF++; /* one message more read  */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR); /* ANSI: clear the screen */
    } else {
      prf("\n\n\n\n\n\n\n\n\n\n"); /* scroll the old screen  */
    }
    outprf(usrnum);
    clrprf();
    prf("\n%s %s                       %s\n", vda->plr.key3, vda->plr.key4,
        vda->msg.sent_date);    /* to, with the date  */
    prf("%s\n", vda->msg.body); /* the text           */
    prf("\n                          From: %s %s\n\n", vda->msg.title,
        vda->msg.key1); /* the sender         */
    outprf(usrnum);
    clrprf();
    usrptr->substt = 550;
    prf("(K)eep it, or (T)rash it?   (K/t) ");
    outprf(usrnum);
    clrprf();
  } else {
    for (i = 1; vda->plr.unk_0xFF > i; i++) {
      anpbtv(&vda->msg, 6);
    }
    if (cmd_char == 'T') {
      delbtv();
      vda->plr.unk_0xFF--;
      prf("The Master of the %s's post tosses the message into a "
          "brazier of hot coals,\n",
          king_rec.key3);
      prf("where it is immediately consumed.\n");
      outprf(usrnum);
      clrprf();
    }
    found = anpbtv(&vda->msg, 6);
    if (found) {
      usrptr->substt = 560;
      prf("You have more mail, m'%s.  Press <Enter> to read it, X "
          "<Enter> to exit.  ",
          vda->plr.key3);
      outprf(usrnum);
      clrprf();
    } else {
      if (strcmp(vda->plr.key1, "M5")) {
        usrptr->substt = 200;
      } else {
        usrptr->substt = 110;
      }
      btuinj(usrnum, 240);
    }
    rstbtv();
  }
}

/*
A joust is drawn.  The player's state is kept, the screen is cleared (ANSI)
or scrolled and a random result is chosen among six (0-5), one that is
not yet marked in the word unk_0x103 (a bit for each result seen; the
bit, 1 shifted left by the result, is worked out twice in the source and
kept by the compiler).  The bit is set, the matching joust message
(PJOUST0 to PJOUST5) is shown, in green for an ANSI user, and the old
state is restored.  The answer is 1 for the first three results (0-2),
otherwise 0.
Original address: 3:70C9.
*/
STATIC int draw_joust_result(void) {
  char roll;    /* the joust result, 0 to 5      */
  int oldstate; /* the state to put back         */

  oldstate = usrptr->substt;
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(ACLRSCR); /* ANSI: clear the screen        */
  }
  prf("\n\n\n");
  usrptr->substt = 1641;
  do {
    roll = (char)(((long)rand() * 6) / 32768L);
  } while (vda->plr.unk_0x103 & (1 << roll));
  vda->plr.unk_0x103 |= 1 << roll; /* this result is used up        */
  prfmsg(PJOUST0 + roll);
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLGREEN); /* ANSI colour: green            */
  }
  outprf(usrnum);
  clrprf();
  usrptr->substt = oldstate;
  return (roll < 3);
}

/*
Writing a message record.  The record vda->msg of the volatile data
area is inserted into the message file.  When that fails, the sysop gets
the error and the player a screen about the carrier pigeon killed by an
archer; their mail count (unk_0xFF) is set to 9.
Original address: 3:71E0.
*/
void store_mail_message(void) {
  int found; /* the result of the file call   */

  setbtv(msg_file);
  found = dinsbtv(&vda->msg);
  if (!found) {
    shocst("Excalibur! Error: ", "Error attempting to write message");
    prf("\n");
    vda->plr.unk_0xFF = 9;
    print_centred_line("               ***   MAILING ERROR   ***");
    print_centred_line(
        "*** An archer hast slain and fed upon the "
        "carrier pigeon. ***");
    print_centred_line(
        "Alas and alack!  Messages cannot now be "
        "delivered.");
    print_centred_line(
        "Thy sysop will attempt to obtain another "
        "pigeon very soon.");
    prf("\n\n");
    outprf(usrnum);
    clrprf();
  }
  rstbtv();
}

/*
A message is shown (message 21, COST100) and the user's state becomes 275.
Original address: 3:72A6.
*/
void ask_king_patrol_decree(void) {
  prfmsg(COST100);
  outprf(usrnum);
  clrprf();
  usrptr->substt = 275;
}

/*
The printfile function of the game was never finished: the player is told
so.  Nothing in the module calls this routine.
Original address: 3:72DB.
*/
STATIC void print_file_not_ready(
    int unused) /* (sic) an argument nobody passes */
{
  prf("Sorry, the printfile function is not implemented yet.\n\n");
  outprf(usrnum);
  clrprf();
}

/*
The Camelot Town Crier (the N command of the Camelot menu).  The news
file is opened (NEWSFILE) and read from its last record backwards.  The
newest item is announced with "Hear Ye!  Hear Ye!"; each older one with
"There is yet more news to relate".  Players with ANSI colour see the
headline in yellow and the text in cyan.  An empty file gives "All is
quiet in Camelot".  The player is then told in white to press on, and
the screen is flushed.
Original address: 3:7308.
*/
void read_town_crier_news(void) {
  struct news item; /* the news record being shown          */
  int found;        /* is there a news item to show?        */

  setbtv(news_file);
  found = obtbtv(&item, NULL, 0, 12); /* the newest item              */
  if (found) {
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    prf("\nHear Ye!  Hear Ye!  The Camelot Town Crier Hast News of "
        "Great Import!\n");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
    }
    prf("%s\n", item.line);
  } else {
    prf("All is quiet in Camelot.  There is no news to report.\n");
  }
  outprf(usrnum);
  clrprf();
  while (found) {
    found = obtbtv(&item, &item, 0, 8); /* the item before it           */
    if (found) {
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      prf("\nThere is yet more news to relate:\n");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLCYAN);
      }
      prf("%s\n", item.line);
      outprf(usrnum);
      clrprf();
    }
  }
  rstbtv();
  prfmsg(FLWHITE);
  prf("\n\n");
  outprf(usrnum);
  clrprf();
}

/*
A meeting with another player's character.  The mail counter (unk_0xFF)
and the words voters and unk_0x103 are cleared, and the player file is
read by the character name in the second record's key 4.  When the named player
is found and stands in the same place as the player, the county kind
(cnty.kind) decides: kind 4 is handled by 3:2FA7, any other fills the message
record (the sender "A Friend", the date from the player's own record, no text)
and asks the knights to risk it (3:6284).  When the named player has gone
elsewhere the player is told they left hurriedly.
Original address: 3:747F.
*/
void meet_named_player(void) {
  int found; /* did the second player's record exist? */

  vda->plr.unk_0xFF = 0;
  vda->plr.voters = 0;
  vda->plr.unk_0x103 = 0;
  setbtv(player_file);
  found = obtbtv(&vda->plr2, vda->plr2.key4, 4, 5);
  rstbtv();
  if (found) {
    if (strcmp(vda->plr2.key1, vda->plr.key1) == 0) {
      if (vda->cnty.kind != 4) {
        strcpy(vda->msg.key0, vda->plr2.key4);
        strcpy(vda->msg.sent_date, vda->plr.last_played);
        strcpy(vda->msg.title, "");
        strcpy(vda->msg.key1, "A Friend");
        ask_knights_to_risk();
      } else {
        plains_duel_for_stakes();
      }
    } else {
      prf("%s %s left hurriedly.  Prithee be not dismayed.\n\n", vda->plr2.key3,
          vda->plr2.key4);
      outprf(usrnum);
      clrprf();
    }
  }
}

/*
The "What do you do?" prompt of an encounter: two centred lines.
Original address: 3:7644.
*/
void show_run_or_fight_prompt(void) {
  print_centred_line("What do you do?");
  print_centred_line("(R)un or (F)ight");
}

/*
Sending out a scout (a knight of the player) on the map.  State 290 is
the direction question.
Not yet in it: the screen is cleared (ANSI) or ten lines are fed; with no
knights (+0x55) the player is told so and goes on at 240; otherwise the
question "Direction?" is asked (with the compass unless the quick flag, bit
2 of status_bits, is set) and the state becomes 290.
In it: "+" gives up (state 200).  The typed letter in typed_text[0] (N, S,
E or W) and, for the diagonals, a second letter in typed_text[1] move the
county code (letter A-Z, digit 0-9) one step; stepping off the map loses
the scout (message SCOUTGON, one knight less, moves_used counts the day's
turns used).  Otherwise the place is marked as seen on the player's map
(the long map_seen[digit], bit letter - 'A') and the county is read.  In a
plain county (kind 0) the scout is back with a report (turns +2, capped at
20, or 30 for the King) and, for a city, the owner, the defenders
(cnty.knights), the coffers (town.coffers) and the tax (town.daily_taxes)
are told; the scout is lost (FLAYED).  Elsewhere the scout reports the
county and who else is there (the herald of other players in the same
place), the player awards the scout a medal, and one more turn is used.  Last
the player goes back to the place they stood in, state 200.
Original address: 3:7662.
*/
void send_out_scout(void) {
  int bad;      /* the scout stepped off the map        */
  char found;   /* did the next player's record exist?  */
  char code[3]; /* the county code being scouted        */

  if (usrptr->substt != 290) {
    /* first call: clear the screen and ask for a direction */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR);
    } else {
      prf("\n\n\n\n\n\n\n\n\n");
    }
    if (vda->plr.knights == 0) {
      prf("Thou hast no knights to send scouting!\n");
      outprf(usrnum);
      clrprf();
      btuinj(usrnum, 240);
      return;
    }
    prfmsg(SCOUTDIR);
    usrptr->substt = 290; /* wait for the direction */
    outprf(usrnum);
    if (!(vda->plr.status_bits & 2)) {
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      prfmsg(COMPASS);
    }
    prf("Direction? (+ to quit)  ");
    outprf(usrnum);
    clrprf();
    return;
  }
  /* the direction has been typed */
  if (vda->plr.typed_text[0] == '+') {
    usrptr->substt = 200; /* given up               */
    btuinj(usrnum, 240);
    return;
  }
  vda->plr.status_bits |= 0x200; /* rate them again                 */
  bad = 0;
  strcpy(code, vda->plr.key1); /* start from their own place      */
  /* move the code one step: letter = east/west, digit = south/north */
  if (vda->plr.typed_text[0] == 'N') {
    if (code[1] == '0') {
      bad = 1;
    } else {
      code[1]--;
      if (vda->plr.typed_text[1] == 'W') {
        if (code[0] == 'A') {
          bad = 1;
        } else {
          code[0]--;
        }
      } else if (vda->plr.typed_text[1] == 'E') {
        if (code[0] == 'Z') {
          bad = 1;
        } else {
          code[0]++;
        }
      }
    }
  } else if (vda->plr.typed_text[0] == 'S') {
    if (code[1] == '9') {
      bad = 1;
    } else {
      code[1]++;
      if (vda->plr.typed_text[1] == 'W') {
        if (code[0] == 'A') {
          bad = 1;
        } else {
          code[0]--;
        }
      } else if (vda->plr.typed_text[1] == 'E') {
        if (code[0] == 'Z') {
          bad = 1;
        } else {
          code[0]++;
        }
      }
    }
  } else if (vda->plr.typed_text[0] == 'E') {
    if (code[0] == 'Z') {
      bad = 1;
    } else {
      code[0]++;
    }
  } else if (vda->plr.typed_text[0] == 'W') {
    if (code[0] == 'A') {
      bad = 1;
    } else {
      code[0]--;
    }
  }
  if (bad) {
    /* off the edge of the map: the scout is lost */
    prfmsg(SCOUTGON);
    outprf(usrnum);
    clrprf();
    usrptr->substt = 200;
    vda->plr.knights--; /* the scout is lost               */
    vda->plr.moves_used++;
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLWHITE);
    }
    return;
  }
  find_county_by_code(code); /* read the county scouted         */
  vda->plr.map_seen[code[1] - '0'] |= 1L << (code[0] - 'A'); /* seen on map */
  if (vda->cnty.kind == 0) {
    /* a plain county: the turns used and the report on the place */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLBLUE);
    }
    vda->plr.moves_used += 2;
    if (!(vda->plr.status_bits & 1)) {
      if (vda->plr.moves_used > 20) {
        vda->plr.moves_used = 20;
      }
    }
    if (vda->plr.status_bits & 1) {
      if (vda->plr.moves_used > 30) {
        vda->plr.moves_used = 30;
      }
    }
    prfmsg(SCOUTLAT, vda->cnty.key2, code);
    outprf(usrnum);
    clrprf();
    load_city_record(vda->cnty.key1); /* the city of the county */
    if (strlen(vda->town.key0) > 1) {
      load_other_player(vda->town.key0, 4);
      if (strcmp(vda->town.key0, vda->plr.key4) == 0) {
        prf("It is owned by thee");
      } else {
        prf("It is owned by %s %s\n", vda->plr2.key3, vda->town.key0);
      }
      prf("and defended by %d warrior", vda->cnty.knights);
      if (vda->cnty.knights > 1) {
        prf("s.\n");
      } else {
        prf(".\n");
      }
      outprf(usrnum);
      clrprf();
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      prf("    There are %u gold pieces accumulated in the "
          "coffers.\n",
          vda->town.coffers); /* coffers   */
      if (strcmp(vda->town.key0, vda->plr.key4) != 0) {
        if (strcmp(vda->plr2.key1, code) == 0) {
          prf("    The owner is in the city at this "
              "time.\n");
        } else {
          prf("    The owner is not about the city at "
              "present.\n");
        }
      }
    }
    prf("    Their daily tax rate is %d gold pieces.\n\n",
        vda->town.daily_taxes); /* the daily taxes      */
    prfmsg(FLAYED);             /* the scout is flayed     */
    outprf(usrnum);
    clrprf();
    vda->plr.knights--;
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FWHITE);
    }
  } else {
    /* any other county: who else stands there */
    prfmsg(SCOUTRPT, vda->plr.key3, code, vda->cnty.key2);
    setbtv(player_file);
    found = obtbtv(&vda->plr2, code, 1, 5);
    if (found) {
      prf("I saw the herald of %s %s\n", vda->plr2.key3, vda->plr2.key4);
      prf("who must be somewhere in the vicinity.\n\n");
      while (anpbtv(&vda->plr2, 6)) {
        prf("I saw also the herald of %s %s.\n\n", vda->plr2.key3,
            vda->plr2.key4);
      }
      outprf(usrnum);
      clrprf();
    }
    rstbtv();
    print_centred_line("You award him a medal and a pat on the back.");
    print_centred_line("His excursion cost thee one move.");
    vda->plr.moves_used++;
  }
  find_county_by_code(vda->plr.key1); /* back to their own place   */
  usrptr->substt = 200;
}

/*
Selling knights.  The player offers some of their retinue (the knights) for
sale; the buyer is the King in Camelot (the county "M5") or, in the two
outlaw places "A0" and "Z9", the black market.
First call (the state is not 115): unless the buyer is the black market,
a King who already holds 2999 knights or more is not buying (the
"surfeit" text) and the state becomes 110; otherwise the player is asked
how many knights they will sell and the state becomes 115.
Second call (state 115): the typed number (the text buffer
typed_word) is checked.  A negative number is a jest (3:965F); more
than the player has gets the not-enough scolding.  Otherwise the King's
limit of 3150 knights may cut the number down.  The knights leave the
retinue, the price from the options (BMKNTBUY for the black market, else
KNTBUY) times the number is added to gold, the King's guard (cnty.knights)
grows by the knights sold, and a sale of more than 24 knights is posted in
the town crier's news.  The player is told what they have left, and the state
becomes 200 in the outlaw places and 110 elsewhere.
Original address: 3:7E0E.
*/
void sell_knights(void) {
  int found;        /* the result of the news insert        */
  char word[8];     /* "knights", or "knight"               */
  char* price;      /* the price text from the options      */
  struct news item; /* the news item for a big sale         */
  int count;        /* the knights offered, then a counter  */

  if (usrptr->substt != 115) {
    if (strcmp(vda->plr.key1, "A0") != 0 && strcmp(vda->plr.key1, "Z9") != 0 &&
        king_rec.knights + vda->cnty.knights > 2999) {
      prf("The %s hast a surfeit of knights and is not buying "
          "today.\n\n",
          king_rec.key3);
      outprf(usrnum);
      clrprf();
      usrptr->substt = 110;
    } else {
      if (strcmp(vda->plr.key1, "A0") == 0 ||
          strcmp(vda->plr.key1, "Z9") == 0) {
        prf("\nHow many knights wouldst thou sell?   ");
      } else {
        prf("\nHow many knights wouldst thou sell to %s %s?   ", king_rec.key3,
            king_rec.key4);
      }
      outprf(usrnum);
      clrprf();
      usrptr->substt = 115;
    }
  } else {
    count = (int)atol(typed_word); /* the typed number       */
    if (count < 0) {
      scold_jester();
    } else if (vda->plr.knights < count) {
      scold_penniless_player();
    } else {
      if (strcmp(vda->plr.key1, "A0") != 0 &&
          strcmp(vda->plr.key1, "Z9") != 0) {
        find_county_by_code("M5"); /* the King's county      */
      }
      setmbk(option_msgs);
      if (strcmp(vda->plr.key1, "A0") == 0 ||
          strcmp(vda->plr.key1, "Z9") == 0) {
        price = stgopt(BMKNTBUY);
      } else {
        price = stgopt(KNTBUY);
      }
      rstmbk();
      if (strcmp(vda->plr.key1, "A0") != 0 &&
          strcmp(vda->plr.key1, "Z9") != 0 &&
          king_rec.knights + vda->cnty.knights < 3000 &&
          (int)(king_rec.knights + vda->cnty.knights + count) > 3150) {
        prf("\n\nThe king already owns many knights.  He is "
            "only willing to purchase\n");
        count = 3150 - king_rec.knights - vda->cnty.knights;
        prf("%d from thee at this time.\n", count);
        outprf(usrnum);
        clrprf();
      }
      if (count) {
        vda->plr.status_bits |= 0x200; /* save the record        */
      }
      vda->plr.knights -= count;
      if (strcmp(vda->plr.key1, "A0") != 0 &&
          strcmp(vda->plr.key1, "Z9") != 0) {
        vda->cnty.knights += count; /* the King's knights     */
        save_county_record(vda->plr.key1);
      }
      vda->plr.gold += count * (int)atol(price); /* the gold    */
      if (count > 24) {
        item.key0 = time(NULL);
        sprintf(item.line, "%s %s sold %d knights to the %s.", vda->plr.key3,
                vda->plr.key4, count, king_rec.key3);
        count = 0;
        setbtv(news_file);
        do {
          found = dinsbtv(&item);
          item.key0++;
          count++;
        } while (found == 0 && count < 10);
        rstbtv();
      }
      strcpy(word, "knights");
      if (vda->plr.knights == 1) {
        word[6] = 0;
      }
      prf("Thou hast %u %s attending thee\n", vda->plr.knights, word);
      prf("and thy purse containest %s gold pieces\n", l2as(vda->plr.gold));
      outprf(usrnum);
      clrprf();
      galfree(price);
    }
    find_county_by_code(vda->plr.key1);
    usrptr->substt =
        strcmp(vda->plr.key1, "A0") == 0 || strcmp(vda->plr.key1, "Z9") == 0
            ? 200
            : 110;
  }
}

/*
Recording a penalty.  A penalty record (PNLTYFIL) is built in a local: the
name (key 0), the amount (days), a kind character (kind) and the date text
of the player record (last_played) copied into set_date; it is then
inserted.
Original address: 3:8380.
*/
void record_penalty(char* char_name, /* the name, the record's key 0         */
                    int* amount,     /* the amount, days                      */
                    char penalty_kind) /* the kind of penalty */
{
  struct penalty pen; /* the record to insert                 */

  pen.days = *amount;
  strcpy(pen.key0, char_name);
  pen.kind = penalty_kind;
  strcpy(pen.set_date, vda->plr.last_played);
  setbtv(penalty_file);
  insbtv(&pen);
  rstbtv();
}

/*
The fight with the dragon.  The player's record is marked for saving, and
the odds (DRGNODDS) and the cost of the encounter in moves (DRGNMOVS) are
read from the options.  The odds are halved for a player who has as many
knights as the odds, otherwise they are cut by half the knights.  The
player is shown the screen of the fight and told their chance, their knights
are mentioned (a lone knight tosses the player the knight's sword and rides
off), and the dice are thrown: a roll of nought slays the dragon (the news is
posted, the player takes the hoard dragon_hoard, Camelot's purse is emptied and
its guard dismissed).  Otherwise the dragon wins: the player's moves used grow
by 3 (to at most 20, or 30 for the King), half their knights are lost
(rounded down), and a player left without knights who is carrying gold has
it taken into the hoard.
Original address: 3:83F7.
*/
void fight_the_dragon(void) {
  char* odds_text;  /* the odds from the options            */
  char* moves_text; /* the moves cost from the options      */
  int found;        /* the result of the news insert        */
  struct news item; /* the news item for a dragon slain     */
  int odds;         /* the chance, 1 in odds                */
  int moves;        /* the moves the encounter costs        */

  vda->plr.status_bits |= 0x200; /* save the record            */
  setmbk(option_msgs);
  odds_text = stgopt(DRGNODDS);
  moves_text = stgopt(DRGNMOVS);
  rstmbk();
  moves = (int)atol(moves_text);
  odds = (int)atol(odds_text);
  if (vda->plr.knights >= odds) {
    odds /= 2;
  } else {
    odds -= vda->plr.knights / 2;
  }
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(ACLRSCR);
  } else {
    prf("\n\n\n\n\n\n\n\n");
  }
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(XCLBLINK);
    prfmsg(FLRED);
  }
  print_centred_line("THOU HAST CHOSEN TO SLAY THE FEARSOME DRAGON!");
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(XCLNORM);
    prfmsg(FLGREEN);
  }
  prf("\n\nSerfs marvel at thy courage, knowing thou hast 1 chance in "
      "%d of success.\n\n",
      odds);
  outprf(usrnum);
  clrprf();
  if (vda->plr.knights > 1) {
    prfmsg(DRGNCOMS);
  } else if (vda->plr.knights == 1) {
    vda->plr.knights = 0;
    prfmsg(UPTHINE);
    outprf(usrnum);
  }
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLGREEN);
  }
  if ((int)(((long)rand() * odds) / 32768L) == 0) {
    prfmsg(DRGNTIRS);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(XCLBLINK);
      prfmsg(FLYELLOW);
    }
    print_centred_line("THOU HAST SLAIN THE DRAGON!!!!!");
    prf("\n");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(XCLNORM);
      prfmsg(FLBLUE);
      prfmsg(ACLRSCR);
    }
    item.key0 = time(NULL);
    sprintf(item.line,
            "%s %s hast SLAIN the DRAGON\nand ACQUIRED "
            "her HOARD of %s GOLD PIECES!",
            vda->plr.key3, vda->plr.key4, l2as(dragon_hoard));
    odds = 0;
    setbtv(news_file);
    do {
      found = dinsbtv(&item);
      item.key0++;
      odds++;
    } while (found == 0 && odds < 10);
    rstbtv();
    prfmsg(GETHOARD, dragon_hoard);
    outprf(usrnum);
    vda->plr.gold += dragon_hoard; /* the hoard is theirs   */
    dragon_hoard = 0L;
    find_county_by_code("M5");
    load_city_record(vda->cnty.key1);
    vda->town.coffers = 0; /* the city purse          */
    save_city_record(&vda->town.key1);
    find_county_by_code(vda->plr.key1);
    vda->cnty.knights = 0;
    save_county_record(vda->plr.key1);
  } else {
    prfmsg(FEARSOME);
    outprf(usrnum);
    if ((!(vda->plr.status_bits & 1) && 20 - moves < vda->plr.moves_used) ||
        ((vda->plr.status_bits & 1) && 30 - moves < vda->plr.moves_used)) {
      prf("You discover that you have no moves left!\n\n");
    } else {
      prf("The encounter hast cost thee %s of thy remaining "
          "moves!\n\n",
          moves_text);
    }
    if (vda->plr.knights > 1) {
      prf("More than half thy knights hath been slain, and but "
          "%d remain.\n",
          vda->plr.knights - (vda->plr.knights + 1) / 2);
    } else {
      prf("Alone, with no retinue to support thee, you realize a "
          "dire need for prayer.\n");
    }
    vda->plr.knights = (vda->plr.knights + 1) / 2;
    if (vda->plr.knights == 0 && vda->plr.gold != 0) {
      prf("The dragon lies curled about thy purse, picking at the "
          "shiny coins with one claw.\n");
      dragon_hoard += vda->plr.gold; /* into the hoard       */
      vda->plr.gold = 0L;
    }
    outprf(usrnum);
    clrprf();
    vda->plr.moves_used += 3; /* moves_used, 3 more      */
    if (!(vda->plr.status_bits & 1) && vda->plr.moves_used > 20) {
      vda->plr.moves_used = 20;
    }
    if ((vda->plr.status_bits & 1) && vda->plr.moves_used > 30) {
      vda->plr.moves_used = 30;
    }
  }
}

/*
Travelling by potion.  The player drinks potions (+0x57) to be carried to
another place on the map, and may take some of their knights (+0x55) along.
First call (the state is neither 350 nor 360): the county of the place they
stand in (key1) is read.  If cnty.kind is nought ("within city limits")
or cnty.knights is -1 ("regions under the protection of" the ruler, the
shared record's key 3), a burly fellow in a wooden star forbids it
(centred text) and the call ends.  Otherwise the screen is cleared, the
potions and knights they have and their place are shown, and a player with
knights is asked how many shall accompany them (state 350); one without
knights goes straight on with a count of nought (unk_0xFF).
State 350: the count of knights to take (unk_0xFF, typed by the player and
left there by the input routine) is checked, the compare being unsigned so
that a negative number fails the first test: it must be less than the
potions they have (the trip costs the knights and one more), no more than
the knights they have, and a player with knights needs two potions at least.
A refusal prints its text (the first sends them back to state 200); a good
count prints how many knights are left behind (message LEFTBHND), asks
where they wish to go (state 360) and keeps the count in unk_0xFF.
State 360: the place typed (typed_text) is repeated with the knights taken
(unk_0xFF) and the cost in potions (unk_0xFF plus one), and the player is
asked whether that is right (state 370).
Original address: 3:89F9.
*/
void travel_by_potion(void) {
  char text[82]; /* the line about the ruler, centred    */
  int count;     /* the knights taken along (unk_0xFF)   */

  if (usrptr->substt != 350 && usrptr->substt != 360) {
    find_county_by_code(vda->plr.key1); /* their place's county   */
    if (vda->cnty.kind == 0 || vda->cnty.knights == -1) {
      prf("\n");
      print_centred_line(
          "A burly looking fellow wearing a wooden "
          "star approaches saying,");
      if (vda->cnty.kind == 0) {
        /* (sic) the opening quote is never closed */
        print_centred_line(
            "\"Thou mayest not quaff potions "
            "within city limits!");
      } else {
        /* (sic) no quote marks around this line */
        sprintf(text,
                "Thou mayest not quaff potions in regions "
                "under the protection of the %s.",
                king_rec.key3);
        print_centred_line(text);
      }
      prf("\n");
      outprf(usrnum);
      clrprf();
      return;
    }
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR);
    } else {
      prf("\n\n\n\n\n\n\n\n");
    }
    prf("Thou hast %d potions and %u of thy guards are with thee.\n",
        vda->plr.potions, vda->plr.knights);
    prf("Thou art located at %s\n\n", vda->plr.key1);
    if (vda->plr.knights != 0) {
      prf("How many knights shall accompany thee? ");
      outprf(usrnum);
      clrprf();
      usrptr->substt = 350;
      return;
    }
    usrptr->substt = 350;
    vda->plr.unk_0xFF = 0; /* no knights go along    */
  }
  if (usrptr->substt == 350) {
    count = vda->plr.unk_0xFF; /* the number typed       */
    /* (unsigned compare: a negative count is far too many) */
    if (vda->plr.potions - 1 < count) {
      prf("Bah! Thou dost not posess that many potions!  "
          "Begone!\n\n");
      outprf(usrnum);
      clrprf();
      usrptr->substt = 200;
    } else if (vda->plr.knights < count) {
      /* (sic) no newline at the end of this text */
      prf("There are not that many warriors with thee!");
      outprf(usrnum);
      clrprf();
    } else if (count > 0 && vda->plr.potions < 2) {
      prf("Thou hast only enough for thyself, Your Grace.\n\n");
      outprf(usrnum);
      clrprf();
      /* A dead store: nothing reads count again.  Without a
         statement here the compiler merges this arm's tail
         into the first arm's, which the original's code does
         not do; the original's own statement is not known
         (count=-1, count=count and count++ give the same
         code). */
      count = 0;
    } else {
      if (vda->plr.knights != count) {
        prfmsg(LEFTBHND, vda->plr.knights - count);
        outprf(usrnum);
        clrprf();
      }
      prf("\n");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLBLUE);
        outprf(usrnum);
        clrprf();
      }
      print_centred_line("Where dost thou wish to go?");
      print_centred_line("Enter coordinate, A0-Z9");
      print_centred_line("(XX for menu, M5 for Camelot)");
      usrptr->substt = 360;
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
        outprf(usrnum);
        clrprf();
      }
      vda->plr.unk_0xFF = count;
    }
    return;
  }
  if (usrptr->substt != 360) {
    return;
  }
  /* the place typed (typed_text), the knights taken, the potion cost */
  prfmsg(PTIONVER, vda->plr.typed_text, vda->plr.unk_0xFF,
         vda->plr.unk_0xFF + 1);
  outprf(usrnum);
  clrprf();
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLGREEN);
  }
  prfmsg(PTNRIGHT);
  outprf(usrnum);
  clrprf();
  usrptr->substt = 370;
}

/*
Moving over the map one step.  The moves of a day are 20, or 30 when bit 1
of status_bits is set (the King), less the moves used (moves_used).
Any state outside 260-270: the place is shown; a player with no moves left
is told that, having run away, they are logged off for today (state 0, then
the menu by btuinj 240); one with moves left goes to state 260 and the
menu (btuinj 240).
State 262: the direction typed (typed_word, at most two letters, made
upper case) must be N, NW, NE, W, E, SW, SE, S or + .  Anything else is
not understood: they stay where they are (state 200).  "+" only shows the
colour message FWHITE and hands over to the city routine at 3:1C83 with 1.
A direction moves the map code of their place (key1, the letter key1[0] for
east and west, the digit key1[1] for south and north) one step, the rating
is marked to be calculated again (status_bits, bit 0x200) and the city
routine is called with 0; a step off the edge of the map sends them to the
wander-off-the-map mishap (3:6B64) instead.  Every other state calls the
city routine with 1.  Afterwards the state becomes 200 unless the city
routine left it at 270 or 265.
Original address: 3:8E3D.
*/
void move_on_the_map(void) {
  int left;        /* the moves the player has left today  */
  unsigned char i; /* the position in the typed direction  */
  char ok;         /* the direction is one that is known   */
  char code[3];    /* the direction typed, upper-cased     */

  ok = 0;
  /* outside the journey's states (260-270) work out the moves left */
  if (usrptr->substt < 260 || usrptr->substt > 270) {
    /* 20 moves a day, 30 for the King; moves_used counts them */
    if ((vda->plr.status_bits & 1) == 0) {
      left = 20 - vda->plr.moves_used;
    } else {
      left = 30 - vda->plr.moves_used;
    }
    prf("Thou art at location %s\n\n", vda->plr.key1);
    /* no moves left: logged off for the day */
    if (left == 0) {
      prf("Since thou hast run away and all thy moves were used, "
          "thou shalt be\n");
      prf("logged off for today...Fare thee well %s %s!\n", vda->plr.key3,
          vda->plr.key4);
      outprf(usrnum);
      clrprf();
      usrptr->substt = 0;
      btuinj(usrnum, 240);
      return;
    }
    usrptr->substt = 260;
    btuinj(usrnum, 240);
    return;
  }
  /* state 262: the direction has been typed */
  if (usrptr->substt == 262) {
    vda->plr.status_bits |= 0x200; /* rate them again         */
    /* copy the typed text (typed_word), at most two letters */
    for (i = 0; i < 3; i++) {
      code[i] = typed_word[i];
      if (code[i] == 0) {
        break;
      }
    }
    if (i == 3 && code[2] != 0) {
      code[2] = 0;
    }
    strupr(code);
    if (strcmp(code, "N") == 0 || strcmp(code, "NW") == 0 ||
        strcmp(code, "NE") == 0 || strcmp(code, "W") == 0 ||
        strcmp(code, "E") == 0 || strcmp(code, "SW") == 0 ||
        strcmp(code, "SE") == 0 || strcmp(code, "S") == 0 ||
        strcmp(code, "+") == 0) {
      ok = 1;
    }
    /* an unknown direction: they stay where they are */
    if (!(int)ok) { /* (tested as a word)     */
      prf("Thy orders hath not been understood.  Thou remainest "
          "at %s.\n",
          vda->plr.key1);
      usrptr->substt = 200;
      btuinj(usrnum, 240);
      return;
    }
    /* "+" gives up the journey */
    if (code[0] == '+') {
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
      outprf(usrnum);
      clrprf();
      arrive_at_map_place(1);
    } else {
      /* north: the digit (key1[1]) of their place goes down */
      if (code[0] == 'N') {
        if (vda->plr.key1[1] == '0') {
          wander_off_the_map();
          return;
        }
        vda->plr.key1[1]--;
        if (strlen(code) > 1) {
          if (code[1] == 'W') {
            if (vda->plr.key1[0] == 'A') {
              wander_off_the_map();
            } else {
              vda->plr.key1[0]--;
            }
          }
          if (code[1] == 'E') {
            if (vda->plr.key1[0] == 'Z') {
              wander_off_the_map();
            } else {
              vda->plr.key1[0]++;
            }
          }
        }
      }
      /* south: the digit goes up */
      if (code[0] == 'S') {
        if (vda->plr.key1[1] == '9') {
          wander_off_the_map();
          return;
        }
        vda->plr.key1[1]++;
        if (strlen(code) > 1) {
          if (code[1] == 'W') {
            if (vda->plr.key1[0] == 'A') {
              wander_off_the_map();
            } else {
              vda->plr.key1[0]--;
            }
          }
          if (code[1] == 'E') {
            if (vda->plr.key1[0] == 'Z') {
              wander_off_the_map();
            } else {
              vda->plr.key1[0]++;
            }
          }
        }
      }
      /* west: the letter (key1[0]) goes back, east: forward */
      if (strcmp(code, "W") == 0) {
        if (vda->plr.key1[0] == 'A') {
          wander_off_the_map();
          return;
        }
        vda->plr.key1[0]--;
      }
      if (strcmp(code, "E") == 0) {
        if (vda->plr.key1[0] == 'Z') {
          wander_off_the_map();
          return;
        }
        vda->plr.key1[0]++;
      }
      vda->plr.status_bits |= 0x200; /* rate them again         */
      arrive_at_map_place(0);
    }
  } else {
    arrive_at_map_place(1);
  }
  /* back to the place, unless the city routine set 270 or 265 */
  if (usrptr->substt != 270 && usrptr->substt != 265) {
    usrptr->substt = 200;
  }
}

/*
Save the city in the volatile data area back to the cities file.  The
argument is the key of the city (its number, key 1).  The cities file is
positioned on that record and the record is read into a local copy, then
the user's own city record (vda->town) is copied over parts of it:
  - the owner's name (key 0), always;
  - the coffers (coffers), unless the city has no owner and the county the
    player stands in is not "M5" (the King's county), when they are zero;
  - the flag bits (flag_bits), always;
  - the daily taxes (daily_taxes), only for the King when they are in "M5".
The local copy is written back, and then every user on line whose volatile
data area holds the same city (same number) gets a copy of the user's city
record, so that nobody goes on with an out-of-date city.  When the city is
not in the file the error report "Cannot update city!" is made.
Original address: 3:92E4.
*/
void save_city_record(/* write the city record back to the file */
                      int* city_num) /*   the key of the city (its number) */
{
  struct usracc* uap; /* the account of the other user        */
  char found;         /* did the Btrieve lookup find it?      */
  struct vdarec* vp;  /* the other user's volatile data area  */
  struct city rec;    /* the file's copy of the city          */

  setbtv(town_file);               /* the cities file                      */
  found = qrybtv(city_num, 1, 55); /* look the city up by its number       */
  if (found) {
    gabbtv(&rec, absbtv(), 1);        /* read it, taking the file position    */
    strcpy(rec.key0, vda->town.key0); /* the owner's name      */
    if (strlen(rec.key0) == 0 && strcmp(vda->cnty.key0, "M5") != 0) {
      rec.coffers = 0; /* nobody owns it: no coffers           */
    } else {
      rec.coffers = vda->town.coffers; /* the city's coffers    */
    }
    rec.flag_bits = vda->town.flag_bits; /* the flag bits         */
    if ((vda->plr.status_bits & 1) && strcmp(vda->plr.key1, "M5") == 0) {
      /* the King's taxes      */
      rec.daily_taxes = vda->town.daily_taxes;
    }
    updbtv(&rec); /* write it back                        */
    for (othusn = 0; othusn < nterms; othusn++) { /* each user     */
      uap = uacoff(othusn);
      if (instat(uap->userid, module_num)) { /* in the game   */
        vp = (struct vdarec*)vdaoff(othusn);
        if (othusp->substt != 0                   /* past sign-on  */
            && vp->town.key1 == vda->town.key1) { /* same city     */
          vp->town = vda->town;
        }
      }
    }
  } else {
    rstbtv(); /* give the file position back          */
    report_game_error("Cannot update city!");
  }
  rstbtv();
}

/*
Save the county in the volatile data area back to the counties file.  The
argument is the map code of the county ("A0" ...), key 0.  The counties
file is positioned on that record and the record is read into a local copy,
the number of knights on guard (knights) is taken from the user's county
record (vda->cnty), and the copy is written back.  Then every user on line
whose volatile data area holds the same county (same map code) gets a copy
of the user's county record.  When the county is not in the file the error
report "Cannot update county!" is made.
Original address: 3:94EA.
*/
void save_county_record(/* write the county record back to file */
                        char* map_code) /*   the map code of the county */
{
  char found;        /* did the Btrieve lookup find it?      */
  struct vdarec* vp; /* the other user's volatile data area  */
  struct county rec; /* the file's copy of the county        */

  setbtv(county_file);             /* the counties file                    */
  found = qrybtv(map_code, 0, 55); /* look the county up by its map code   */
  if (found) {
    gabbtv(&rec, absbtv(), 0);       /* read it, taking the file position    */
    rec.knights = vda->cnty.knights; /* the knights on guard  */
    updbtv(&rec);                    /* write it back                        */
    for (othusn = 0; othusn < nterms; othusn++) { /* each user     */
      othuap = uacoff(othusn);
      if (instat(othuap->userid, module_num)) { /* in game    */
        vp = (struct vdarec*)vdaoff(othusn);
        if (othusp->substt != 0 /* past sign-on  */
            && strcmp(vp->cnty.key0, vda->cnty.key0) == 0) {
          vp->cnty = vda->cnty; /* same county          */
        }
      }
    }
  } else {
    rstbtv(); /* give the file position back          */
    report_game_error("Cannot update county!");
  }
  rstbtv();
}

/*
The jest.  A negative number was typed where a count was asked for (the
knights to sell, the knights to hire).  A player who is not the King is
told that their wit draws them closer to the headsman's axe; the King is told
that the low humour does not become them.  ANSI users get the yellow before
and the white after.
Original address: 3:965F.
*/
void scold_jester(void) /* scold a jester                       */
{
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FYELLOW);
  }
  if ((vda->plr.status_bits & 1) == 0) {
    prf("Thy wit draws thee ever closer to the headsman's axe!\n");
  } else {
    prf("Your Majesty, this low humour doth not become thee!\n");
  }
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FWHITE);
  }
  outprf(usrnum);
  clrprf();
}

/*
The wizard's lair.  The amulets (status_bits 0x10, highwaymen, and 0x20, a
cutpurse) are won by a riddle and the way out of the maze is a series of
turns; this function leads the player through it, state by state.
State 200 (the lair): the screen is cleared, the wizard speaks (WARLOCK,
HOWTOWIN, DONTFAIL) and the player is asked "(Y)es or (N)o?" (state 340,
bit 0x40 of status_bits is set to say the lair has been entered).
States below 342 (the answer): a player who already has both amulets is
sent away ("Bah, begone!"), loses one of them (chosen by chance) and is
back in state 200.  Otherwise one of eight riddles is asked (WARLOKQ1 + the
roll), its answer (an option text, or the option PTIONBUY for the third) is
kept in typed_text and the state is 342.
State 342: one of six clues (WARLOKQA + the roll) is shown; state 343.
State 343: the amulet won is chosen (the highwaymen one if they have the
cutpurse one, the other way round, by chance when they have neither) and the
player is told what it guards against; state 346.
State 346: the maze is made, four turns (the letters L, R, U, D are put in
typed_text, a turn never undoing the one before it), the counters unk_0xFF
and unk_0x103 are cleared, and the player is asked which way to go
at the first intersection (state 347).
Any other state sends them back to 200 and asks for the rating to be saved.
Original address: 3:96EA.
*/
void warlock_riddle_encounter(void) /* the wizard's lair                    */
{
  unsigned char i; /* the roll, then the turn counter      */
  char* opt;       /* the answer text, from the options    */
  char word[12];   /* "highwaymen" or "a cutpurse"         */
  char dir;        /* the direction rolled, 0 to 3         */

  if (usrptr->substt == 200) {
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR);
    } else {
      prf("\n\n\n\n\n\n\n\n");
    }
    vda->plr.status_bits |= 0x40; /* they have been to the lair */
    prfmsg(WARLOCK);
    prfmsg(HOWTOWIN);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(XCLBLINK);
      prfmsg(FLYELLOW);
    }
    prfmsg(DONTFAIL);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(XCLNORM);
      prfmsg(FLGREEN);
    }
    prf("(Y)es or (N)o? : ");
    outprf(usrnum);
    clrprf();
    usrptr->substt = 340; /* the answer comes next  */
    return;
  }
  if (usrptr->substt < 342) {                    /* the answer to the offer */
    if ((vda->plr.status_bits & 0x30) == 0x30) { /* both amulets   */
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLRED);
      }
      prf("\"Bah, begone!  You waste my time.  Thou hadst both "
          "amulets when thou\n");
      prf("didst arrive, but for disturbing my incantations, thou "
          "now has but one!\"\n\n");
      prf("You find yourself transported outside of the wizards "
          "lair, unable to re-enter.\n");
      prf("(Not that you would want to... he is in a most foul "
          "temper.\n\n");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      if ((int)(((long)rand() * 2) / 32768L) == 0) {
        vda->plr.status_bits &= 0xFFEF; /* loses the first      */
        prf("Thine amulet to ward thee against highwaymen hast "
            "disappeared!\n\n");
      } else {
        vda->plr.status_bits &= 0xFFDF; /* loses the second     */
        prf("Thine amulet to ward thee against a cutpurse hast "
            "disappeared!\n\n");
      }
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLWHITE);
      }
      outprf(usrnum);
      clrprf();
      usrptr->substt = 200; /* start again            */
      return;
    }
    prf("\n"); /* a riddle is asked      */
    i = (char)(((long)rand() * 8) / 32768L);
    prfmsg(WARLOKQ1 + i); /* one of eight riddles   */
    outprf(usrnum);
    clrprf();
    if (i == 2) {
      setmbk(option_msgs);
      opt = stgopt(PTIONBUY);
      rstmbk();
    } else {
      opt = stgopt(WARLOKA1 + i);
    }
    strcpy(vda->plr.typed_text, opt); /* the answer to the riddle */
    galfree(opt);
    usrptr->substt = 342; /* the clue comes next    */
    return;
  }
  if (usrptr->substt == 342) {
    prf("\n");
    i = (char)(((long)rand() * 6) / 32768L);
    prfmsg(WARLOKQA + i); /* one of six clues       */
    outprf(usrnum);
    clrprf();
    usrptr->substt = 343; /* the amulet comes next  */
    return;
  }
  if (usrptr->substt == 343) {
    /* the amulet they are given is the one they do not have yet */
    if (vda->plr.status_bits & 0x10) {
      strcpy(word, "a cutpurse"); /* they have the other one */
      vda->plr.status_bits |= 0x20;
    } else if (vda->plr.status_bits & 0x20) {
      strcpy(word, "highwaymen");
      vda->plr.status_bits |= 0x10;
    } else if ((int)(((long)rand() * 2) / 32768L) == 0) { /* by chance  */
      strcpy(word, "highwaymen");
      vda->plr.status_bits |= 0x10;
    } else {
      strcpy(word, "a cutpurse");
      vda->plr.status_bits |= 0x20;
    }
    prf("Examining the amulet, you find it is a ward against %s.\n\n", word);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLWHITE);
    }
    outprf(usrnum);
    clrprf();
    usrptr->substt = 346; /* the maze comes next    */
  }
  if (usrptr->substt == 346) {
    /* make the maze: four turns, L R U or D, none undoing the last */
    for (i = 0; i < 4; i++) {
      dir = (char)(((long)rand() * 4) / 32768L); /* 0 L, 1 R, 2 U, 3 D */
      if (!i) {                                  /* the first turn is free  */
        if (!dir) {
          vda->plr.typed_text[0] = 'L';
        } else if (dir == 1) {
          vda->plr.typed_text[0] = 'R';
        } else if (dir == 2) {
          vda->plr.typed_text[0] = 'U';
        } else if (dir == 3) {
          vda->plr.typed_text[0] = 'D';
        }
      } else {
        /* roll again while the roll undoes the turn before  */
        switch (vda->plr.typed_text[i - 1]) {
          case 'L':
            while (dir == 1) {
              dir = (char)(((long)rand() * 4) / 32768L);
            }
            break;
          case 'R':
            while (dir == 0) {
              dir = (char)(((long)rand() * 4) / 32768L);
            }
            break;
          case 'U':
            while (dir == 3) {
              dir = (char)(((long)rand() * 4) / 32768L);
            }
            break;
          case 'D':
            while (dir == 2) {
              dir = (char)(((long)rand() * 4) / 32768L);
            }
            break;
        }
        if (!dir) { /* write the turn         */
          vda->plr.typed_text[i] = 'L';
        } else if (dir == 1) {
          vda->plr.typed_text[i] = 'R';
        } else if (dir == 2) {
          vda->plr.typed_text[i] = 'U';
        } else if (dir == 3) {
          vda->plr.typed_text[i] = 'D';
        }
      }
    }
    vda->plr.typed_text[4] = 0; /* end of the maze text    */
    vda->plr.unk_0xFF = 0;      /* no turn taken yet       */
    vda->plr.unk_0x103 = 0;     /* nothing met in the maze */
    usrptr->substt = 347;       /* the first turn is asked */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
    }
    prfmsg(MAZEHINT);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    prf("Which direction do you choose for the first intersection "
        "(L,R,U,D)?  ");
    outprf(usrnum);
    clrprf();
  } else {
    /* any other state: back to the lair's door */
    usrptr->substt = 200;
    vda->plr.status_bits |= 0x200; /* save the record        */
  }
}

/*
Advice after a city has been won.  The message POSTAGRD ("It would be wise
to post a guard, %s in order to protect thy newly won fief.") is shown with
the player's title (key3) filled in.
Original address: 3:9E2C.
*/
STATIC void advise_posting_a_guard(
    void) /* advise the new owner to post a guard */
{
  prfmsg(POSTAGRD, vda->plr.key3); /* the title, key3         */
  outprf(usrnum);
  clrprf();
}

/*
The player has beaten the King (or Queen) in a battle for the crown and
takes the throne.  What happens, in order:
  - the crown messages are shown and the line "THOU HAST DEFEATED THE
    KING!!!!!" (the old ruler's title, from the shared player record, in
    capitals) is centred on the screen;
  - the news records get "The old King hast been overthrown! Long live ..."
    (up to 10 tries, the key being the time, counted up when taken);
  - a player who had a highwayman or cutpurse contract (thugs with its
    employer's name in other_party) is told the contract is forfeit by a
    mail message from "Stool Pigeon" to the employer;
  - the old ruler (the second player record, plr2) is made a Lord or Lady
    and flagged (plr2.status_bits: bit 0x200 set, bit 1 cleared); the new
    ruler gets bit 1 of status_bits (the King); the winner's record is
    copied to the shared one and the old ruler's record is saved;
  - every city the new ruler owns is searched for in the cities file, its
    county's guard knights (knights) are added to the King's
    (vda->cnty.knights) and the city's coffers (coffers) to the new ruler's
    gold (gold); both are zeroed in the files;
  - the new ruler's knights (+0x55) join the guard and the guard is
    reported.  When court cases are still undecided (see the (sic) in the
    code) the new ruler is asked to (F)orgive them or (K)eep them in court,
    input state 310; otherwise the state is 110;
  - the King's city is set up as Camelot (the city record's owner becomes
    the King's name, flags cleared) and the city and county are saved.
Original address: 3:9E66.
*/
STATIC void take_the_throne(void) /* the throne is taken                  */
{
  char word[10];     /* the old ruler's title, in capitals   */
  int found;         /* result of the Btrieve call           */
  char line[42];     /* the line shown, or a contract text   */
  struct city rec;   /* a city of the new ruler              */
  struct news item;  /* the news record                      */
  struct county cnt; /* the county of that city              */
  int count;         /* tries at the news insert             */
  int more;          /* did the Btrieve search find one?     */

  vda->unk_0x264 = vda->unk_0x266 = 0;
  vda->plr.unk_0xFF = 0; /* no turn taken in the maze */
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(XCLBLINK);
    prfmsg(FLRED);
  }
  strcpy(word, king_rec.key3); /* the old ruler's title     */
  strupr(word);
  sprintf(line, "THOU HAST DEFEATED THE %s!!!!!", word);
  print_centred_line(line);
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(XCLNORM);
  }
  outprf(usrnum);
  clrprf();
  if (vda->plr.status_bits & 0x800) { /* the winner is a man       */
    strcpy(vda->plr.key3, "King");
  } else {
    strcpy(vda->plr.key3, "Queen");
  }
  item.key0 = time(NULL);
  sprintf(item.line,
          "The old %s hast been overthrown!\nLong live %s "
          "%s!",
          word, vda->plr.key3, vda->plr.key4);
  count = 0;
  setbtv(news_file); /* the news file             */
  do {
    found = dinsbtv(&item);
    item.key0++;
    count++;
  } while (found == 0 && count < 10);
  rstbtv();
  if (vda->plr.thugs != 0 && strlen(vda->plr.other_party) != 0) {
    /* a contract against the winner: tell its employer it is off */
    strcpy(vda->msg.key0, vda->plr.other_party);      /* the employer   */
    strcpy(vda->msg.sent_date, vda->plr.last_played); /* the date       */
    if (vda->plr.thugs < 0) {
      strcpy(line, "cutpurse is");
    } else {
      sprintf(line, "%d highwaymen are", vda->plr.thugs);
    }
    sprintf(vda->msg.body, "Your %s not willing to take on %s %s.\n", line,
            vda->plr.key3, vda->plr.key4);
    strcat(vda->msg.body, "The contract is therefore forfeit.\n");
    strcpy(vda->msg.key1, "Stool Pigeon");
    strcpy(vda->msg.title, "A");
    store_mail_message();
  }
  vda->plr.thugs = 0; /* no contract any more      */
  vda->plr.other_party[0] = 0;
  vda->plr.status_bits |= 0x200;
  if (vda->plr2.status_bits & 0x800) { /* the old ruler's title     */
    strcpy(vda->plr2.key3, "Lord");
  } else {
    strcpy(vda->plr2.key3, "Lady");
  }
  vda->plr2.status_bits |= 0x200;
  vda->plr2.status_bits &= 0xFFFE; /* no longer the King        */
  vda->plr.status_bits |= 1;       /* the new King              */
  king_rec = vda->plr;             /* the shared copy           */
  save_player_record(&vda->plr2);  /* the old ruler's record    */
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(XCLNORM);
    prfmsg(FLMAGENT);
  }
  sprintf(line, "\nLONG LIVE %s %s!!!", vda->plr.key3, vda->plr.key4);
  prf("\n"); /* (sic) the line is not shown */
  outprf(usrnum);
  clrprf();
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLGREEN);
  }
  setbtv(town_file);         /* the cities file           */
  find_county_by_code("M5"); /* Camelot's county          */
  vda->cnty.knights = 0;     /* the guard is counted anew */
  more = qrybtv(vda->plr.key4, 0, 55);
  while (more) { /* each city they own    */
    gabbtv(&rec, absbtv(), 0);
    setbtv(county_file); /* the counties file         */
    obtbtv(&cnt, &rec.key1, 1, 5);
    vda->cnty.knights += cnt.knights; /* its guard knights         */
    cnt.knights = 0;
    updbtv(&cnt);
    rstbtv();
    rec.key0[0] = 0;              /* the city has no owner now */
    vda->plr.gold += rec.coffers; /* its coffers, the gold     */
    rec.coffers = 0;
    updbtv(&rec);
    more = qrybtv(vda->plr.key4, 0, 55);
  }
  rstbtv();
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLGREEN);
  }
  vda->cnty.knights = vda->cnty.knights + vda->plr.knights;
  vda->plr.knights = 0; /* the retinue joins them    */
  if (vda->cnty.knights != 0) {
    prf("%d knights from thy cities and retinue are defending "
        "Camelot!\n",
        vda->cnty.knights);
    prf("Any gold pieces in thy cities' coffers hath been added to "
        "thy purse.\n");
  } else {
    prf("Thou hast no guard to defend Camelot.\n");
  }
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FWHITE);
  }
  outprf(usrnum);
  clrprf();
  setbtv(book_file); /* the court book            */
  more = qrybtv(NULL, 3, 62);
  /* (sic) the test reads the offset of the file's key pointer, not a   */
  /* record field: the original's defect, kept exactly                 */
  if (more && (int)book_file->key < 8) {
    prf("\nYour Majesty, there are court cases left undecided.  Wilt "
        "thou\n");
    prf("(F)orgive all past crimes (default), or (K)eep the cases in "
        "court?\n");
    prf("Prithee select an option, F or K :   ");
    outprf(usrnum);
    clrprf();
    usrptr->substt = 310; /* the answer comes next     */
  }
  if (usrptr->substt != 310) {
    usrptr->substt = 110;
  }
  strcpy(vda->town.key0, vda->plr.key4); /* the King owns the city    */
  vda->town.flag_bits = 0;
  save_city_record(&vda->cnty.key1);
  save_county_record(vda->plr.key1);
}

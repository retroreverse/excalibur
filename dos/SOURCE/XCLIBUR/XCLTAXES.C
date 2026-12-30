/***************************************************************************
 *                                                                         *
 *   XCLTAXES.C                                                            *
 *                                                                         *
 *   Excalibur!, the third file of the module: the Taxman who collects     *
 *   the taxes when a player leaves Camelot, the daily maintenance (the    *
 *   routine the module block calls at midnight), the King's throne room,  *
 *   the registration keyword check, and the player record save routine.   *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include <dos.h>
#include "majorbbs.h"
#include "brkthu.h"
#include "excalibr.h"
#include "xclibrsa.h"
#include "xclibur.h"

/*
The Taxman: what happens to a player who leaves Camelot.  A platoon of the
King's guard stops the player and The Taxman takes an inventory of the
holdings and collects the tax on them.  Nothing is asked of the player: the
whole scene is shown at once and the tax is taken from the record.  The tax
rate is the one the ruler set for Camelot, the daily_taxes word of the city
record, vda->town.daily_taxes (+0x25C).  Money and goods paid are added to the
King's shared record (king_rec).  ANSI colour messages are sent only to users
who have ANSI switched on.

First the county of the King's place (the map code "M5") and its city are
loaded and the greeting is shown.  Then the cities file is read by key 0
with the player's character name (the owner) and the cities found are counted.
For each one the flag word of the city, vda->town.flag_bits (+0x260), is tested
for bit 4, "the city is defended, no tribute"; the count of those is turned
into a percentage of the cities, and a player with any is told that the same
percentage is added to the tax.  (sic) The flag word tested is the one in the
volatile data area, the Camelot city record loaded above, not the record read
in the loop, so the percentage is 0 or 100.

Next the potions.  A player with two or more knights has them hidden by the
guards (ALRTGRDS) and they are not taxed, but one time in twelve a potion is
dropped and the Taxman finds them (KLUTZ): that potion is lost and the rest
are put on the list.  A player with fewer than two knights has nobody to hide
them and they are always listed.

The wealth is added up (vault at half rate, purse, knights at 10 GPs each,
and the potions at 25 GPs each when they are on the list) and listed line by
line, each line padded to a column:
    the vault, at half rate (the long plr.vault, divided by 2)
    the potions (plr.potions) at 25 GPs each, when they are on the list
    the knights (plr.knights) at 10 GPs each
    the purse (the long plr.gold)
The tax is the rate times the total, over 100, plus the extra percentage when
there is one.  It is taken from the vault first, then from the purse, then by
taking knights (10 GPs each, rounded up), who join the guard of Camelot (the
county record's knights field, vda->cnty.knights), and last by taking potions
(25 GPs each, rounded up).
Original address: 4:0000.
*/
void taxman_collects_tax(void) {
  int count = 0;    /* the number of cities owned          */
  long tax;         /* the tax still to be paid            */
  long total;       /* the value of the holdings           */
  char num[8];      /* a number as text                    */
  char text[80];    /* the line being built                */
  char line[16];    /* the right-hand column of a line     */
  struct city rec;  /* the file's copy of a city           */
  int defended = 0; /* the cities defended                 */
  int declared;     /* are the potions on the list?        */
  int pct = 0;      /* the percentage of defended cities   */
  int more;         /* is there another city?              */

  /* the greeting */
  vda->plr.status_bits |= 0x200; /* the record will be saved            */
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLGREEN);
  }
  prf("As you attempt to leave Camelot, you are accosted by a platoon of "
      "the\n");
  prf("%s's guard led by a ruthless scoundrel known only as The Taxman, "
      "who saith\n",
      king_rec.key3);
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLCYAN);
  }
  outprf(usrnum);
  clrprf();
  find_county_by_code("M5");
  load_city_record(vda->cnty.key1);
  prf("\"Camelot is pleased to offer you its hospitality, but now you must "
      "assist in\n");
  prf("paying for its maintenance and protection.  The %s hath set a tax "
      "rate of\n",
      king_rec.key3);
  prf("%d%%, so let us now make an inventory of thy holdings.\"\n\n",
      vda->town.daily_taxes);
  outprf(usrnum);
  clrprf();

  /* count the cities of this player and the defended ones */
  setbtv(town_file);
  more = obtbtv(&rec, vda->plr.key4, 0, 5); /* key 0: the owner's name  */
  while (more) {
    count++;
    if (vda->town.flag_bits & 4) { /* defended, flag_bits (sic) */
      defended++;
    }
    more = anpbtv(&rec, 6);
  }
  rstbtv();
  if (defended) {
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    prf("One of The Taxman's guards seems to recognize you and walks "
        "over to whisper\n");
    prf("in his ear.  \"AHA!\" The Taxman shouts, \"I hear that %d%% of "
        "thy holdings\n",
        pct = defended * 100 / count);
    prf("doth not pay tribute!  Thine own tax is now increased by a "
        "like percent!\"\n\n");
    outprf(usrnum);
    clrprf();
  }

  /* a player with two or more knights has the potions hidden */
  declared = vda->plr.knights < 2; /* too few knights to hide them  */
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FWHITE);
  }
  if (declared == 0) {
    if (vda->plr.potions != 0) {
      if ((int)(((long)rand() * 12) / 32768L) != 0) { /* 11 in 12 */
        prfmsg(ALRTGRDS); /* hidden, not taxed        */
      } else {
        prfmsg(KLUTZ); /* a potion is dropped      */
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLCYAN);
        }
        prf("\"At least that's one potion you won't have to "
            "declare!\" he laughs.\n\n");
        outprf(usrnum);
        clrprf();
        vda->plr.potions--; /* the potion that broke    */
        declared = 1;
      }
    }
  }
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLYELLOW);
  }

  /* the inventory */
  /* the total: half the vault, the purse and the knights at 10 GPs each */
  total = vda->plr.vault / 2             /* the vault, plr.vault       */
          + vda->plr.gold                /* the purse, plr.gold        */
          + (long)vda->plr.knights * 10; /* the knights, plr.knights   */
  prf("Thou hast the following wealth:\n");
  sprintf(text, "In the vault, %ld gold pieces taxed at half rate make ",
          vda->plr.vault);
  while (strlen(text) < 65) {
    strcat(text, " ");
  }
  sprintf(line, "%6s\n", l2as(vda->plr.vault / 2));
  strcat(text, line);
  prf(text);
  outprf(usrnum);
  clrprf();
  if (declared) {
    if (vda->plr.potions != 0) {
      sprintf(text,
              "Thy potions number %u and at 25 GPs each have "
              "worth of ",
              vda->plr.potions);
      while (strlen(text) < 65) {
        strcat(text, " ");
      }
      sprintf(line, "%6s\n", itoa(vda->plr.potions * 25, num, 10));
      strcat(text, line);
      prf(text);
      total += vda->plr.potions * 25; /* the potions, plr.potions */
    }
  }
  sprintf(text,
          "Thy retinue of %u knights measured at 10 GPs each is "
          "worth ",
          vda->plr.knights);
  while (strlen(text) < 65) {
    strcat(text, " ");
  }
  sprintf(line, "%6s\n", itoa(vda->plr.knights * 10, num, 10));
  strcat(text, line);
  prf(text);
  prf("The contents of thy purse amount to                              "
      "%6s\n",
      l2as(vda->plr.gold));
  prf("                                                                  "
      "~~~~~~~~~\n");
  outprf(usrnum);
  clrprf();

  /* the tax: the rate times the total, over 100 */
  sprintf(text, "Thy tax is %s gold pieces, based on a total of          ",
          l2as(tax = (long)vda->town.daily_taxes * total / 100));
  while (strlen(text) < 64) {
    strcat(text, " ");
  }
  sprintf(line, "%7s\n\n", l2as(total));
  strcat(text, line);
  prf(text);
  /* the extra percentage from the defended cities, if any */
  if (pct != 0) {
    if (tax != 0) {
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLRED);
      }
      if (tax != 0) { /* (sic) tested twice */
        total = (long)(pct + 100) * tax / 100;
        tax = total;
        sprintf(text,
                "Increased by %d%%, that cometh to %ld gold "
                "pieces!\n",
                pct, total);
        prf(text);
        outprf(usrnum);
        clrprf();
      }
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
    }
  }

  /* take the tax: from the vault, the purse, the knights, the potions */
  /* first from the vault */
  if (vda->plr.vault < tax) {
    prf("You haven't enough money in the %s's vault to pay thy taxes.\n",
        king_rec.key3);
    tax -= vda->plr.vault;
    king_rec.vault += vda->plr.vault;
    vda->plr.vault = 0;
  } else {
    prf("The tax will be deducted from thy account in the %s's "
        "vaults.\n",
        king_rec.key3);
    vda->plr.vault -= tax;
    king_rec.vault += tax;
    tax = 0;
  }
  /* then from the purse */
  if (vda->plr.gold < tax) {
    prf("There is not enough cash in thy purse to pay what thou still "
        "owest!\n");
    prf("So we must impress some of your knights into the service of "
        "the %s!\n",
        king_rec.key3);
    tax -= vda->plr.gold;
    king_rec.gold += vda->plr.gold;
    vda->plr.gold = 0;
  } else if (tax != 0) {
    vda->plr.gold -= tax;
    sprintf(text,
            "Thou hast now no money in the vault, and %ld gold "
            "pieces in thy purse.\n",
            vda->plr.gold);
    prf(text);
    king_rec.gold += tax;
    tax = 0;
  }
  /* then by taking knights at 10 GPs each */
  if ((long)(vda->plr.knights * 10) < tax) {
    prf("Thou hast not enough knights in thy retinue to pay what thou "
        "still owest!\n");
    prf("So we must confiscate some of thy potions as well!\n");
    tax -= vda->plr.knights * 10;
    vda->cnty.knights = vda->cnty.knights + vda->plr.knights;
    /* the Camelot guards, cnty.knights */
    vda->plr.knights = 0;
  } else if (tax != 0) {
    vda->cnty.knights += (int)((tax + 9) / 10);
    vda->plr.knights -= (int)((tax + 9) / 10);
    tax = 0;
    prf("Thou hast now no money, and %d knights in thy retinue.\n",
        vda->plr.knights);
  }
  /* last by taking potions at 25 GPs each */
  if (tax != 0) {
    vda->plr.potions -= (int)((tax + 24) / 25);
    king_rec.potions += (int)((tax + 24) / 25);
    prf("Thou now hast no money, no retinue, and %d potions.\n",
        vda->plr.potions);
  }
  /* the farewell */
  prf("Have a pleasant journey!\n\n");
  outprf(usrnum);
  clrprf();
}

/*
The daily maintenance: the routine the module block calls at midnight
(mcurou).  The sysop's console is told what is going on with a title and a
line for each step, and the steps are:

 1  The King's shared record (king_rec) gets its rating computed and is
    written back to the players file.  A failure is reported to the console.
 2  Inactive players.  The option PLYRINAC says how many days a player may
    stay away.  For every player record the registration keyword (option
    VALIDATN) is checked with check_registration_key() and the demo flag
    demo_flag is set (1 = demo, 0 = registered).  A registered system
    deletes a player who has stayed away longer than the limit (the ruler is
    spared).  A record that claims to be the King or Queen, but is not the
    current ruler held in king_rec, is stripped of the crown and
    becomes a Lord or a Lady.  (sic) In a demo the number of days is not
    worked out, the test uses the value left by an earlier pass.
 3  Contracts.  A player who has a contract against them (the hirer's name in
    other_party) loses it when the hirer no longer exists.
 4  Cities.  Each city is checked against its county.  A city of a county
    with no guard falls and has no owner; any other city except Camelot
    ("M5") may lose one or two knights from its county's guard in the night,
    which the owner is told by a mail message with a fixed sender text, and its
    coffers are refilled according to the guard.
 5  The dragon.  The county that holds the dragon (guard of -100) is found.
    The dragon moves one step on the map (a letter and a digit, never to
    "M5"), or is placed at random when its place is not a valid map code.
    The county it left gets its guard back to 0 and the county it arrived
    in gets -100.  A city it lands on loses its owner and its coffers, and
    the gold is added to Camelot's coffers (limits: options DRAGNMIN and
    DRAGNMAX).
 6  Court records.  The option COURSTOR is the number of days a closed case
    (stage 8) is kept; cases are moved from stage 1 to 2 when the court has
    spoken, and from 2 to 4 when votes have been cast.
 7  Penalties of the players are counted down by one.
 8  Messages older than the option MSGLIFE days are deleted.
 9  News items older than the option NEWSLIFE days are deleted.
Original address: 4:0AA3.
*/
void xclibur_midnight_cleanup(void) /* the daily maintenance (mcurou)       */
{
  int n;              /* days, a die roll or a limit          */
  int expired;        /* has the news item run out of time?   */
  int moved = 0;      /* has the dragon moved?                */
  char today[9];      /* today as mm/dd/yy                    */
  char* limit;        /* the option text DRAGNMIN, DRAGNMAX   */
  char code[3];       /* the map code the dragon left         */
  char* days;         /* the option text with a number of days */
  char* key;          /* the registration keyword option      */
  struct dosdate_t d; /* the date from DOS                    */
  char err[22];       /* the error line for the console       */
  struct county cnty; /* the county being looked at           */
  struct city town;   /* the city being looked at             */
  struct xmsg msg;    /* the message to an owner / purged     */
  struct court book;  /* the court case                       */
  struct penalty pen; /* the penalty record                   */
  struct player plr;  /* the player record                    */
  struct news item;   /* the news item                        */
  int found;          /* result of the last Btrieve call      */
  int extra = 0;      /* a switch, later a sum of gold        */

  shocst("Begin Excalibur! maintenance.",
         "Excalibur! has begun its daily maintenance routines.");
  _dos_getdate(&d);
  sprintf(today, "%2d", d.month);
  sprintf(today + 2, "/%2d", d.day);
  sprintf(today + 5, "/%2d", d.year % 100);

  /* the King's record: recompute the rating, write it back */
  setmbk(option_msgs);
  setbtv(player_file); /* the players file                     */
  king_rec.key2 = (long)king_rec.knights * 20 + king_rec.gold + king_rec.vault +
                  (long)king_rec.potions * 25;
  found = qrybtv(king_rec.key0, 0, 55);
  if (found) {
    gabbtv(&plr, absbtv(), 0);
    updbtv(&king_rec);
    king_rec.status_bits &= 0xFDFF; /* the rating is current now    */
  } else {
    shocst("Excalibur! Cleanup Error ",
           "Error writing King into database at cleanup.");
  }

  /* inactive players, false kings */
  days = stgopt(PLYRINAC);
  for (found = qrybtv(NULL, 0, 62); found; found = qrybtv(&plr, 0, 58)) {
    gabbtv(&plr, absbtv(), 0);
    key = stgopt(VALIDATN); /* the keyword option     */
    found = check_registration_key(key);
    galfree(key);
    if (found) {
      demo_flag = 0;
    } else {
      demo_flag = 1;
    }
    if (!demo_flag) {
      if (!extra) {
        shocst("Excalibur! player maintenance.",
               "Excalibur! is checking for inactive players.");
        extra = 1;
      }
      /* the days since the last session: plr.last_played (+0x4C)  */
      /* is the date text of the player's last session          */
      n = date_text_to_day_number(today) -
          date_text_to_day_number(plr.last_played);
      /* bit 1 of plr.status_bits (+0x5B) is set for the King,    */
      /* who is never deleted                                   */
      if (!(plr.status_bits & 1) && (int)atol(days) < n) {
        delbtv(); /* gone for too long      */
        continue;
      }
    }
    if (strcmp(plr.key3, "King") == 0 || strcmp(plr.key3, "Queen") == 0 ||
        (plr.status_bits & 1)) {
      /* (sic) in a demo n was not worked out above: it holds  */
      /* what an earlier record left in it                      */
      if (!demo_flag || (int)atol(days) >= n) {
        if (strcmp(king_rec.key0, plr.key0) != 0) {
          getbtv(&plr, plr.key4, 4, 5);
          plr.status_bits &= 0xFFFE; /* no longer the King     */
          if (strcmp(plr.key3, "King") != 0 && strcmp(plr.key3, "Lord") != 0) {
            strcpy(plr.key3, "Lady");
          } else {
            strcpy(plr.key3, "Lord");
          }
          updbtv(&plr);
        }
      }
    }
    /* plr.other_party (+0x69) is the name of the player who hired   */
    /* plr.thugs (+0x67) highwaymen against this player, and         */
    /* plr.taunt (+0x87) is the contract's text                      */
    if (strlen(plr.other_party) != 0) { /* a contract             */
      found = qrybtv(plr.other_party, 4, 55);
      if (found == 0) { /* the hirer is gone      */
        plr.other_party[0] = 0;
        plr.thugs = 0;
        plr.taunt[0] = 0;
        updbtv(&plr);
      }
    }
  }
  galfree(days);

  /* contracts on players who no longer exist */
  for (found = qrybtv(NULL, 0, 62); found; found = qrybtv(&plr, 0, 58)) {
    gabbtv(&plr, absbtv(), 0);
    if (strlen(plr.other_party) != 0) {
      found = qrybtv(plr.other_party, 4, 55);
      if (found == 0) {
        plr.other_party[0] = 0;
        plr.thugs = 0;
        plr.taunt[0] = 0;
        updbtv(&plr);
      }
    }
  }
  rstbtv();
  rstmbk();

  /* the cities */
  shocst("Excalibur! is collecting taxes.",
         "Excalibur! is collecting taxes in the cities.");
  setbtv(town_file); /* the cities file        */
  for (found = qrybtv(NULL, 0, 62); found; found = qnpbtv(56)) {
    extra = 0; /* city to be rewritten   */
    gabbtv(&town, absbtv(), 0);
    setbtv(county_file); /* the counties file      */
    found = obtbtv(&cnty, &town.key1, 1, 5);
    if (found == 0) {
      rstbtv();
      rstbtv();
      sprintf(err, "Missing City #%d\n", town.key1);
      report_game_error(err);
    }
    if (strcmp(cnty.key0, "M5") != 0) {
      if (strlen(town.key0) != 0) { /* the city has an owner  */
        setbtv(player_file);
        found = qrybtv(town.key0, 4, 55);
        if (found == 0) {
          cnty.knights = 0; /* the owner is gone      */
        }
        rstbtv();
      }
      /* cnty.knights (+0x17) is the number of knights guarding */
      /* the county, town.coffers (+0x20) the city's coffers    */
      /* and town.flag_bits (+0x22) its flags: bit 2 is "no       */
      /* raids"                                                  */
      if (cnty.knights == 0) { /* no guard: city falls   */
        town.key0[0] = 0;
        town.coffers = 0;
        town.flag_bits = 2;
        extra = 1;
      }
      if (!(town.flag_bits & 2)) {
        n = (int)(((long)rand() * 12) / 32768L) + 1;
        if (n < 3) { /* knights vanish         */
          if (n > cnty.knights) {
            n = cnty.knights;
          }
          cnty.knights -= n;
          strcpy(msg.key0, town.key0);
          strcpy(msg.sent_date, today);
          strcpy(msg.key1, "The Underground");
          strcpy(msg.title, "");
          if (n > 1) {
            sprintf(msg.body,
                    "%d of thy knights in %s at %s have "
                    "mysteriously vanished!\n",
                    n, cnty.key2, cnty.key0);
          } else {
            sprintf(msg.body,
                    "One of thy knights in %s at %s has "
                    "mysteriously vanished!\n",
                    cnty.key2, cnty.key0);
          }
          setbtv(msg_file);
          dinsbtv(&msg);
          rstbtv();
          extra = 1;
        }
      }
      /* town.daily_taxes (+0x1E) is what the city yields each  */
      /* night; each knight of the guard takes 10 gold off it.   */
      /* (sic) The test is (!flag_bits) & 2, never true, so only  */
      /* the second arm runs                                      */
      if (!town.flag_bits & 2) {
        if (town.daily_taxes / 2 > cnty.knights * 10) {
          town.coffers += town.daily_taxes / 2 - cnty.knights * 10;
        }
      } else {
        if (cnty.knights * 10 < town.daily_taxes) {
          town.coffers += town.daily_taxes - cnty.knights * 10;
        }
      }
      town.flag_bits &= 0xFFF7;
      if (extra) {
        updbtv(&cnty);
      }
      rstbtv();
      updbtv(&town);
    } else {
      rstbtv(); /* Camelot is left alone  */
    }
  }
  rstbtv();

  /* the dragon */
  shocst("Excalibur!'s dragon is moving.", "Excalibur! is moving the dragon.");
  extra = 0;
  code[0] = 0;
  dragon_place[0] = 0;
  setbtv(county_file);
  for (found = qrybtv(NULL, 0, 62); found; found = qnpbtv(56)) {
    gabbtv(&cnty, absbtv(), 0);
    /* a guard of -100 knights marks the dragon's county */
    if (cnty.knights == -100) { /* the dragon's county    */
      strcpy(dragon_place, cnty.key0);
      break;
    }
  }
  rstbtv();
  if (dragon_place[0] < 'A' || dragon_place[0] > 'Z' || dragon_place[1] < '0' ||
      dragon_place[1] > '9') {
    moved = 1; /* no valid place         */
    do {
      dragon_place[0] = (int)(((long)rand() * 26) / 32768L) + 'A';
      dragon_place[1] = (int)(((long)rand() * 10) / 32768L) + '0';
      dragon_place[2] = 0;
    } while (strcmp(dragon_place, "M5") == 0);
  } else {
    strcpy(code, dragon_place);
    do {
      n = (int)(((long)rand() * 3) / 32768L) - 1;
      dragon_place[0] += n;
      if (dragon_place[0] < 'A') {
        dragon_place[0] = 'Z';
      }
      if (dragon_place[0] > 'Z') {
        dragon_place[0] = 'A';
      }
      n = (int)(((long)rand() * 3) / 32768L) - 1;
      dragon_place[1] += n;
      if (dragon_place[1] < '0') {
        dragon_place[1] = '9';
      }
      if (dragon_place[1] > '9') {
        dragon_place[1] = '0';
      }
      dragon_place[2] = 0;
    } while (strcmp(dragon_place, "M5") == 0);
  }
  setbtv(county_file);
  if (strlen(code) != 0 && strcmp(code, dragon_place) != 0) {
    moved = 1;
    found = qrybtv(code, 0, 55); /* the county it left     */
    if (found) {
      gabbtv(&cnty, absbtv(), 0);
      cnty.knights = 0;
      updbtv(&cnty);
    }
  }
  if (moved) {
    found = qrybtv(dragon_place, 0, 55); /* the county it reached  */
    if (found) {
      gabbtv(&cnty, absbtv(), 0);
      cnty.knights = -100;
      updbtv(&cnty);
    }
  }
  rstbtv();
  /* cnty.kind (+0x15) is the kind of county, 0 = a city */
  if (cnty.kind == 0) { /* it landed on a city    */
    setbtv(town_file);
    found = qrybtv(&cnty.key1, 1, 55);
    if (found) {
      gabbtv(&town, absbtv(), 1);
      town.key0[0] = 0;
      extra = town.coffers; /* the coffers            */
      town.coffers = 0;
      updbtv(&town);
    }
    rstbtv();
  }
  setbtv(county_file);
  obtbtv(&cnty, "M5", 0, 5);
  rstbtv();
  setbtv(town_file);
  found = obtbtv(&town, &cnty.key1, 1, 5); /* Camelot's city         */
  if (found) {
    setmbk(option_msgs);
    limit = stgopt(DRAGNMIN);
    n = (int)atol(limit);
    if (town.coffers < n) {
      town.coffers = n;
    }
    if (extra) {
      town.coffers += extra;
    }
    limit = stgopt(DRAGNMAX);
    n = (int)atol(limit);
    if (town.coffers > n) {
      town.coffers = n;
    }
    rstmbk();
    updbtv(&town);
  }
  rstbtv();

  /* the court book */
  shocst("Excalibur! files court records.",
         "Excalibur! is cleaning up the court records.");
  setmbk(game_msgs);
  setbtv(book_file);
  found = qrybtv(NULL, 0, 62);
  setmbk(option_msgs);
  days = stgopt(COURSTOR);
  rstmbk();
  while (found) {
    gabbtv(&book, absbtv(), 0);
    n = date_text_to_day_number(today) - date_text_to_day_number(book.key2);
    if (book.key3 == 8 && (int)atol(days) < n) {
      delbtv();
      found = qrybtv(book.key0, 0, 59);
    } else {
      /* book.key3 (+0x00) is the stage of the case,            */
      /* book.statement (+0x371) the court's own words,         */
      /* book.guilty_votes (+0x502) and                         */
      /* book.innocent_votes (+0x504) the two vote counts.      */
      /* The sum is tested as an unsigned number                */
      if (strlen(book.statement) != 0 && book.key3 == 1) {
        book.key3 = 2;
        updbtv(&book);
      } else if (book.key3 == 2 &&
                 (unsigned)(book.innocent_votes + book.guilty_votes)) {
        book.key3 = 4;
        updbtv(&book);
      }
      found = qnpbtv(56);
    }
  }
  rstbtv();
  galfree(days);

  /* the penalties */
  shocst("Excalibur! updating penalties.",
         "Excalibur! is updating the player penalty records.");
  setbtv(penalty_file);
  for (found = qrybtv(NULL, 0, 62); found; found = qnpbtv(56)) {
    gabbtv(&pen, absbtv(), 0);
    /* pen.kind (+0x27) is the kind of penalty, 'F' for ever;       */
    /* pen.days (+0x28) the days still to run                        */
    if (pen.kind != 'F' && pen.days != 0) {
      pen.days--;
      updbtv(&pen);
    }
  }
  rstbtv();

  /* old messages */
  shocst("Excalibur! purging messages.",
         "Excalibur! is purging old messages from the database.");
  setmbk(option_msgs);
  setbtv(msg_file);
  days = stgopt(MSGLIFE);
  found = qrybtv(NULL, 0, 62);
  while (found) {
    gabbtv(&msg, absbtv(), 0);
    n = date_text_to_day_number(today) - date_text_to_day_number(msg.sent_date);
    if ((int)atol(days) < n) {
      delbtv();
      found = qrybtv(msg.key0, 0, 59);
    } else {
      found = qnpbtv(56);
    }
  }
  galfree(days);
  rstbtv();

  /* old news */
  shocst("Excalibur! purging old news.",
         "Excalibur! is purging old news items from the database.");
  days = stgopt(NEWSLIFE);
  rstmbk();
  setbtv(news_file);
  do {
    found = obtbtv(&item, NULL, 0, 12);
    if (found) {
      /* item.key0 (+0x00) is the time the item was made.  (sic)    */
      /* 24*60*60 is worked out as an int and wraps to 20864, so an */
      /* item lives for fewer seconds than the days say             */
      expired = time(NULL) - (int)atol(days) * (24 * 60 * 60) > item.key0;
      if (expired) {
        delbtv();
      }
    }
  } while (found && expired);
  galfree(days);
  rstbtv();
  shocst("End of Excalibur! maintenance.",
         "Excalibur! has completed its daily maintenance routines.");
  rstmbk();
}

/*
The King's throne room: the court sitting of the ruler of Camelot.  It
runs in two input states, 34 (the ruler has just arrived) and 35 (the next
case is wanted), and then shows one case of the court book.

State 34: the screen is cleared, "Welcome your Majesty!" and "All Hail"
with the ruler's title and name are shown, and the court book (BOOKFILE,
key 1, first record) is searched for a case whose stage is not 8 (closed).
When one is found the ruler is told that petitioners are waiting.

State 35 (called again by the machinery after each case): the search
continues behind the case the ruler last looked at (the case name is kept in
the second player record, vda->plr2.key4 (+0x13E), as the key),
skipping closed cases.  When another case is there the ruler is told so.
When none is left the ruler is told that the court cases for today are at an
end, the input state goes back to the Camelot menu (110, or 200 away from
the King's place M5) and the routine ends.

A case found is shown in full: the heading naming the two parties, the
plaintiff's complaint, the defendant's defence and the court's own
statement when there are any, and then what the stage of the case (the
first byte of the record) asks for:
   0  waiting for the defendant.  If the defendant has said nothing for
      the number of days of the option COURSTOR the right to a defence is
      forfeit, the case is marked as awaiting the court (1) and goes on as
      stage 1; otherwise the ruler is told it is still waiting
   1  waiting for the ruler: the DISPOSIT menu is shown and the input
      state becomes 37
   2  the citizens are being polled; the verdict comes tomorrow
   4  the polling is done: the votes are shown with their percentages;
      when more voted guilty the ruler is told so (GUILTY) and asked for
      the sentence (state 38, with the guilty percentage and the total
      votes left in the second player record), otherwise the charges are
      dismissed, the case is closed (stage 8) with a verdict text
   anything else: the record is garbled.
Unless the ruler has to decide (state 37) the routine ends by injecting
input 240, so that the next case is looked for at once.
Original address: 4:197C.
*/
void kings_court_session(void) /* the King's court, states 34, 35      */
{
  unsigned found; /* result of the last Btrieve call; later             */
                  /*   all the votes cast on the case    */
  int days;       /* days the defendant has been silent;                      */
                  /*   later percent of votes for guilty */
  char* opt;      /* the option text COURSTOR                                */
  int innocent;   /* percent of the votes for innocent                    */
  struct court c; /* the court case being shown                         */
  char text[82];  /* a line to be centred                                */

  found = 0;
  if (usrptr->substt == 34) {
    if (uacoff(usrnum)->ansifl & ANSON) {
      prfmsg(ACLRSCR); /* ANSI: clear the screen                  */
      prfmsg(FLYELLOW);
    } else {
      prf("\n\n\n\n\n"); /* no ANSI: blank lines                  */
    }
    print_centred_line("Welcome your Majesty!");
    if (uacoff(usrnum)->ansifl & ANSON) {
      prfmsg(FLMAGENT);
    }
    sprintf(text, "All Hail %s %s", king_rec.key3,
            king_rec.key4); /* the title and the name           */
    print_centred_line(text);
    if (uacoff(usrnum)->ansifl & ANSON) {
      prfmsg(FLYELLOW);
    }
    setbtv(book_file);
    found = obtbtv(&c, NULL, 1, 12); /* the first case, by key 1          */
    if (found) {
      while (found) {
        if (c.key3 != 8) { /* not closed: this one waits       */
          break;
        }
        found = obtbtv(&c, c.key1, 1, 8); /* the next case          */
      }
    }
    rstbtv();
    if (found) {
      prf("\n");
      if (uacoff(usrnum)->ansifl & ANSON) {
        prfmsg(FLYELLOW);
      }
      print_centred_line(
          "Your Highness, there are petitioners "
          "awaiting judgement at court.");
      prf("\n");
      outprf(usrnum);
      clrprf();
    }
  }
  if (usrptr->substt == 35) {
    setbtv(book_file);
    strcpy(c.key1, vda->plr2.key4); /* the last case, key4 (+0x2E)    */
    do {
      found = obtbtv(&c, c.key1, 1, 8); /* the case after it           */
    } while (found && c.key3 == 8); /* skipping the closed ones      */
    rstbtv();
    if (found) {
      if (uacoff(usrnum)->ansifl & ANSON) {
        prfmsg(ACLRSCR);
      }
      print_centred_line(
          "Your Highness, there is yet another case "
          "for you to consider.");
      prf("\n\n");
      outprf(usrnum);
      clrprf();
    } else {
      if (strcmp(vda->plr.key1, "M5") != 0) {
        usrptr->substt = 200; /* away from Camelot               */
      } else {
        usrptr->substt = 110; /* the Camelot menu                */
      }
      print_centred_line(
          "Your Majesty, that is the end of the "
          "court cases for today.");
    inject_next: /* shared by the three exits                        */
      btuinj(usrnum, 240);
      return;
    }
  }
  usrptr->substt = 35;
  if (found) {
    sprintf(text, "The case of %s %s vs. %s\n", c.title, c.key0, c.key1);
    print_centred_line(text);
    prf("\n%s %s, the plaintiff, spake thusly:  ", c.title, c.key0);
    if (uacoff(usrnum)->ansifl & ANSON) {
      prfmsg(FLGREEN);
    }
    prf("%s\n", c.complaint); /* complaint (+0x4F), the plaintiff      */
    outprf(usrnum);
    clrprf();
    if (strlen(c.defence) != 0) {
      if (uacoff(usrnum)->ansifl & ANSON) {
        prfmsg(FLYELLOW);
      }
      prf("\n%s, when allowed to speak in defense, saith:  ", c.key1);
      if (uacoff(usrnum)->ansifl & ANSON) {
        prfmsg(FLCYAN);
      }
      prf("%s\n", c.defence); /* defence (+0x1E0), the defendant */
      outprf(usrnum);
      clrprf();
    }
    if (strlen(c.statement) != 0) {
      if (uacoff(usrnum)->ansifl & ANSON) {
        prfmsg(FLYELLOW);
      }
      prf("\nThou hast issued the following statement in this "
          "matter:  ");
      if (uacoff(usrnum)->ansifl & ANSON) {
        prfmsg(FLMAGENT);
      }
      prf("%s\n", c.statement); /* statement (+0x371), the court   */
      outprf(usrnum);
      clrprf();
    }
    if (uacoff(usrnum)->ansifl & ANSON) {
      prfmsg(FLYELLOW);
    }
    strcpy(vda->plr2.key4, c.key1); /* key4 (+0x2E), the defendant    */
    /* other_party (+0x69), the plaintiff */
    strcpy(vda->plr2.other_party, c.key0);
    switch (c.key3) { /* the stage of the case                       */
      case 0:
        setmbk(option_msgs);
        opt = stgopt(COURSTOR); /* days the defendant may wait        */
        rstmbk();
        days = date_text_to_day_number(vda->plr.last_played) -
               date_text_to_day_number(c.key2);
        if ((int)atol(opt) < days) {
          prf("\nIt hast been a week with no defense from the "
              "accused, therefore\n");
          prf("the right to a defense is forfeit!  The case shall "
              "continue.\n\n");
          outprf(usrnum);
          clrprf();
          strcpy(c.defence,
                 "The accused spaketh naught in "
                 "defense.\n");
          /* today's date      */
          strcpy(c.key2, vda->plr.last_played);
          setbtv(book_file);
          found = obtbtv(&c, c.key0, 0, 5);
          if (found == 0) {
            prf("Error seeking court record\n");
            rstbtv();
            if (strcmp(vda->plr.key1, "M5") != 0) {
              usrptr->substt = 200;
            } else {
              usrptr->substt = 110;
            }
            return;
          }
          c.key3 = 1; /* now waits for the court                   */
          updbtv(&c);
          rstbtv();
        } else {
          prf("\nThis case is awaiting the statement of the "
              "defendant.\n\n");
          outprf(usrnum);
          clrprf();
        }
        galfree(opt);
        if (!c.key3) {
          break;
        }
      case 1:
        prf("\nThis case is awaiting thy disposition, Your Majesty.\n");
        prfmsg(DISPOSIT);
        outprf(usrnum);
        clrprf();
        usrptr->substt = 37;
        break;
      case 2:
        prf("\nThe citizens of the realm are being polled this very "
            "day.\n");
        prf("Their verdict will be ready for thee upon the "
            "morrow.\n\n");
        break;
      case 4:
        prf("\n      Here is the will of thy people on this case, "
            "Your Higness:\n");
        /* all votes: innocent_votes + guilty_votes */
        found = c.innocent_votes + c.guilty_votes;
        if (found == 0) {
          prf("Nobody voted either innocent or guilty upon this "
              "case.\n");
        } else {
          innocent = c.innocent_votes * 100 / found;
          days = c.guilty_votes * 100 / found;
          prf("                    Innocent: %3d%%\n", innocent);
          prf("                    Guilty  : %3d%%\n", days);
          prf("                Total Votes : %3u\n", found);
        }
        outprf(usrnum);
        clrprf();
        if (innocent < days) {
          vda->plr2.unk_0xFF = days; /* guilty percent, unk_0xFF   */
          vda->plr2.voters = found;  /* total votes, voters      */
          prfmsg(GUILTY);
          if (uacoff(usrnum)->ansifl & ANSON) {
            prfmsg(FLGREEN);
          }
          prf("Prithee make thy selection, Highness.  1,2,3,4, or "
              "5? ");
          if (uacoff(usrnum)->ansifl & ANSON) {
            prfmsg(FWHITE);
          }
          outprf(usrnum);
          clrprf();
          usrptr->substt = 38;
          return;
        } else {
          prfmsg(NOTGUILT);
          outprf(usrnum);
          clrprf();
          setbtv(book_file);
          getbtv(&c, c.key1, 1, 5);
          strcpy(c.verdict,
                 "The defendant hast been declared "
                 "innocent of all charges.");
          c.key3 = 8; /* the case is closed                        */
          updbtv(&c);
          rstbtv();
          goto inject_next;
        }
      default:
        prf("\nThe records on this case are garbled.  The sysop will "
            "be notified.\n");
        outprf(usrnum);
        clrprf();
        break;
    }
    if (usrptr->substt != 37) {
      if (uacoff(usrnum)->ansifl & ANSON) {
        prfmsg(ACLRSCR);
      } else {
        prf("\n\n\n\n\n\n\n\n");
      }
      outprf(usrnum);
      clrprf();
    }
  }
  if (usrptr->substt != 37) {
    goto inject_next;
  }
}

/*
The tax rate question for the King.  The King is first put back in the throne
room: when the map position of the county record in the volatile data area
(vda->cnty.key0, the county's map code) is not the King's place "M5", the
routine that loads the county record is called for "M5"; when the city number
of the city record (vda->town.key1) is not the city number of the county record
(vda->cnty.key1, the city the county belongs to) the routine that loads the
city record is called for that city.  The screen is then cleared (the ANSI
clear message, or eight newlines without ANSI), the extra ANSI message follows,
then the IRS message, in which the master of the treasury asks for the new tax
rate of Camelot (the Taxman collects it from the nobles who leave the city),
and the input state moves on to 40.
Original address: 4:22E5.
*/
void prompt_king_tax_rate(void) /* ask the King for the tax rate        */
{
  if (strcmp(vda->cnty.key0, "M5") != 0) { /* not at the King's place    */
    find_county_by_code("M5"); /* load the county record for "M5"  */
  }
  if (vda->town.key1 != vda->cnty.key1) { /* not in the home city       */
    load_city_record(vda->cnty.key1);     /* load the home city        */
  }
  if (uacoff(usrnum)->ansifl & ANSON) {
    prfmsg(ACLRSCR); /* the ANSI clear screen                        */
  } else {
    prf("\n\n\n\n\n\n\n\n"); /* no ANSI: eight newlines              */
  }
  if (uacoff(usrnum)->ansifl & ANSON) {
    prfmsg(FLMAGENT); /* the ANSI colour for the screen              */
  }
  prfmsg(IRS); /* the tax office's message                              */
  outprf(usrnum);
  clrprf();
  usrptr->substt = 40; /* the next input state                            */
}

/*
Registration keyword check.  Purpose: tell a registered system from a
demonstration copy.  Inputs: the keyword the sysop typed (option
VALIDATN) and this system's registration number (bturno).  Effect: it
returns 1 when the keyword is valid for this system and 0 when it is not;
the input routine's first state and the daily maintenance set the demo
flag from the result (a registered system runs the full game, any other
system the demonstration).  The steps are the original's, unchanged.
Original address: 4:23D5.
*/
int check_registration_key(           /* is the registration keyword right?   */
                           char* key) /*   the keyword typed                  */
{
  int digit;    /* working value of the check           */
  char code[9]; /* working text of the check            */
  int i;        /* loop count                           */
  int bad;      /* working flag                         */

  bad = 0;
  if (strcmp(bturno, "99029633") == 0) {
    return (0); /* refused */
  }
  if (strcmp(bturno, "92817153") == 0) {
    return (0); /* refused */
  }
  if (strcmp(bturno, "58182913") == 0) {
    return (0); /* refused */
  }
  if (strcmp(bturno, "97918915") == 0) {
    return (0); /* refused */
  }
  code[8] = '\0';
  for (i = 0; i < 8; i++) {
    switch (toupper(key[i])) {
      case 'J':
        if (i % 3 != 0) {
          bad = 1; /* refused */
        } else {
          digit = 0;
        }
        break;
      case 'A':
        if (i % 3 == 2) {
          bad = 1; /* refused */
        } else if (i % 3 == 1) {
          digit = 0;
        } else {
          digit = 1;
        }
        break;
      case 'M':
        if (i % 3 == 2) {
          digit = 0;
        } else if (i % 3 == 1) {
          digit = 1;
        } else {
          digit = 2;
        }
        break;
      case 'I':
        if (i % 3 == 2) {
          digit = 1;
        } else if (i % 3 == 1) {
          digit = 2;
        } else {
          digit = 3;
        }
        break;
      case 'P':
        if (i % 3 == 2) {
          digit = 2;
        } else if (i % 3 == 1) {
          digit = 3;
        } else {
          digit = 4;
        }
        break;
      case 'T':
        if (i % 3 == 2) {
          digit = 3;
        } else if (i % 3 == 1) {
          digit = 4;
        } else {
          digit = 5;
        }
        break;
      case 'R':
        if (i % 3 == 2) {
          digit = 4;
        } else if (i % 3 == 1) {
          digit = 5;
        } else {
          digit = 6;
        }
        break;
      case 'C':
        if (i % 3 == 2) {
          digit = 5;
        } else if (i % 3 == 1) {
          digit = 6;
        } else {
          digit = 7;
        }
        break;
      case 'E':
        if (i % 3 == 2) {
          digit = 6;
        } else if (i % 3 == 1) {
          digit = 7;
        } else {
          digit = 8;
        }
        break;
      case 'H':
        if (i % 3 == 2) {
          digit = 7;
        } else if (i % 3 == 1) {
          digit = 8;
        } else {
          digit = 9;
        }
        break;
      case 'O':
        if (i % 3 == 2) {
          digit = 8;
        } else if (i % 3 == 1) {
          digit = 9;
        } else {
          bad = 1; /* refused */
        }
        break;
      case 'S':
        if (i % 3 == 2) {
          digit = 9;
        } else {
          bad = 1; /* refused */
        }
        break;
      default:
        bad = 1; /* refused */
        break;
    }
    if (bad) {
      break;
    }
    code[i] = digit + '0';
  }
  if (bad) { /* refused */
    return (0);
  }
  if (strcmp(bturno, code) != 0) { /* refused */
    return (0);
  }
  return (1); /* the keyword is valid */
}

/*
Save a player record: the routine that 23 far callers across the module
use after they have changed a record.

The record is only touched when its "recompute the rating" flag, 0x200 in
status_bits, is set (the hang-up routine, 2:81CC, sets it and 3:840D ORs it
in).
The rating, key2 (the record's key 2 of the players file), is worked out as
    knights * 20  +  gold  +  vault  +  potions * 25
The players file is then positioned on the record by its first key (key 0,
the user-ID).  When it is found the flag is cleared, the old record is read
back into a local buffer (only to set the Btrieve position), and the new one
is written over it.  Then every user on line in this module whose first or
second player record in the volatile data area has the same user-ID gets a
copy of the new record, so nobody keeps playing with an out-of-date one.
When the record is not in the file the error report "Player not found!" is
made.  Last, the module's shared copy of the player is refreshed when it is
the same player.
Original address: 4:263C.
*/
void save_player_record(/* write back a player record          */
                        struct player* plr) /*   the record to save */
{
  char found;         /* did the Btrieve lookup find it?     */
  struct usracc* uap; /* the account of the other user       */
  struct vdarec* vp;  /* the other user's volatile data area */
  struct player old;  /* the file's copy, read for position  */

  if (plr->status_bits & 0x200) { /* the rating needs recomputing        */
    plr->key2 = (long)plr->knights * 20 + plr->gold + plr->vault +
                (long)plr->potions * 25;
    setbtv(player_file);        /* the players file                    */
    found = qrybtv(plr, 0, 55); /* look it up by key 0, the user-ID    */
    if (found) {
      plr->status_bits &= 0xFDFF; /* the rating is current now   */
      gabbtv(&old, absbtv(), 0);  /* get the file's copy, taking */
      updbtv(plr);                /*   the position; rewrite it */
      for (othusn = 0; othusn < nterms; othusn++) { /* each user */
        uap = uacoff(othusn);
        if ((char)instat(uap->userid, module_num)) {
          /* the user is playing the game */
          vp = (struct vdarec*)vdaoff(othusn);
          if (othusp->substt != 0) { /* past sign-on */
            if (strcmp(vp->plr.key0, plr->key0) == 0) {
              vp->plr = *plr;
            } else if (strcmp(vp->plr2.key0, plr->key0) == 0) {
              vp->plr2 = *plr;
            }
          }
        }
      }
    } else {
      rstbtv(); /* give the file position back         */
      report_game_error("Player not found!");
    }
    rstbtv();
    if (strcmp(king_rec.key0, plr->key0) == 0) { /* same player */
      king_rec = *plr; /* refresh the shared copy     */
    }
  }
}

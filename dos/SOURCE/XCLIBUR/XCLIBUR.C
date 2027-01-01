/***************************************************************************
 *                                                                         *
 *   XCLIBUR.C                                                             *
 *                                                                         *
 *   Excalibur!, the main file of the module: the start-up routine, which  *
 *   reads the options of the message file, opens the Btrieve files of the *
 *   game and registers the module, then the module's routines for logon,  *
 *   logoff, hangup and shut-down and the input state machine of the game, *
 *   with the demo-version and registration-keyword checks at its start.   *
 *   The file holds the Camelot side of the game (the menus, the King's    *
 *   court, the Royal Mailroom, the shops, the tiltyard, the map of the    *
 *   kingdom and the pecking order) and the variables that the other two   *
 *   files of the module share.                                            *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#ifndef GCWINNT
#define bgnedt bgnedt_noargs /* majorbbs.h: bgnedt is a pointer there */
#endif
#include "majorbbs.h"
#ifndef GCWINNT
#undef bgnedt
#endif
#define XCLIBUR_OWNER
#include "excalibr.h"
#include "xclibrsa.h"
#include "xclibur.h"

STATIC int xclibur_input(void);
STATIC void xclibur_shutdown(void);
STATIC void xclibur_hangup(void);
STATIC int xclibur_logoff(void);
STATIC int xclibur_logon(void);
STATIC int exit_game_save_king(void);    /* defined later (2:75C8)           */
STATIC int file_court_charge(void);      /* defined later (2:7755)        */
STATIC int road_fork_choice(void);       /* defined later (2:8236)        */
STATIC int ask_information_choice(void); /* defined elsewhere (2:90F1)  */
STATIC int tiltyard_joust(void);         /* defined later (2:91D5)      */
STATIC void show_knight_shoppe(void);    /* defined elsewhere (2:9BEB)   */
STATIC int show_kingdom_map(void); /* defined later in this file (2:AB7F)  */
STATIC int sorceress_potion_shop(void);    /* defined later (2:D03A)  */
STATIC int list_royal_pecking_order(void); /* defined later (2:E81A)   */
STATIC int royal_vault_deposit(void);      /* defined later (2:F085)   */
STATIC void make_war_on_ruler(void);       /* defined later (2:F3EB)   */
STATIC void build_questing_prompt(int show, char* choices); /* 2:6988 */
STATIC int prompt_for_mail_message(void);       /* defined earlier (2:A6F5)   */
#ifdef GCWINNT
STATIC VOID xclibur_status(VOID);
STATIC SHORT finish_court_deposition(SHORT cancel); /* 2:6EBC */
STATIC SHORT finish_mail_message(SHORT cancel);     /* 2:679E, mail editor end */
#else
STATIC int finish_court_deposition(int cancel); /* 2:6EBC */
STATIC int finish_mail_message(int cancel);     /* 2:679E, mail editor end */
#endif
STATIC int show_next_court_case(void);          /* 2:A0CD, called by state 43 */
STATIC int show_questing_menu(void);     /* 2:DBFF, called by state 200 */
STATIC void questing_menu_command(void); /* 2:E309, called by state 250 */
#ifndef GCWINNT
int bgnedt(int siz, char* buf, int tsiz, char* topic, int (*whndun)(),
           int flags); /* the editor (MAJORBBS @88, oldbgnedt) */
#endif

/*
The file's variables, in data-layout order (data segment 5, offsets 0000
to 028B; the literals of the code start at 028C).  The variables without
an initialiser follow the module block in the reverse of the order in
which they are declared, so they are written here from the highest
address down.
*/

struct module xclibur_module = {
    /* 5:0000  module interface block       */
    "",                       /*   name, from XCLIBUR.MDF at init     */
    xclibur_logon,            /*   user logon supplemental routine    */
    xclibur_input,            /*   input routine if selected          */
#ifdef GCWINNT
    xclibur_status,           /*   status-input routine               */
#else
    xclibur_input,            /*   status-input routine               */
#endif
    NULL,                     /*   "injoth" routine for this module   */
    xclibur_logoff,           /*   user logoff supplemental routine   */
    xclibur_hangup,           /*   hangup (lost carrier) routine      */
    xclibur_midnight_cleanup, /*   midnight cleanup routine           */
    NULL,                     /*   delete-account routine             */
    xclibur_shutdown          /*   finish-up (sys shutdown) routine   */
};

BTVFILE* player_file;    /* 5:0288  DATAFILE, the players        */
BTVFILE* town_file;      /* 5:0284  TOWNFILE, the cities         */
BTVFILE* county_file;    /* 5:0280  CNTYFILE, the counties       */
BTVFILE* msg_file;       /* 5:027C  MSGFILE, the player messages */
BTVFILE* book_file;      /* 5:0278  BOOKFILE, the court book     */
BTVFILE* penalty_file;   /* 5:0274  PNLTYFIL, the penalties      */
BTVFILE* news_file;      /* 5:0270  NEWSFILE, the news           */
#ifdef GCWINNT
HMCVFILE game_msgs;      /* 5:026C  XCLIBUR.MCV, the game texts  */
HMCVFILE option_msgs;    /* 5:0268  XCLIBRSA.MCV, the options    */
#else
FILE* game_msgs;         /* 5:026C  XCLIBUR.MCV, the game texts  */
FILE* option_msgs;       /* 5:0268  XCLIBRSA.MCV, the options    */
#endif
unsigned char demo_flag; /* 5:0267  demo flag, 1 = demo version  */
char dragon_place[3];    /* 5:0264  the dragon's map code        */
long dragon_hoard; /* 5:0260  the dragon's gold                            */
int game_error;    /* 5:025E  game error flag                                 */
static int credit_rate;      /* 5:025C  CRDTRATE option              */
int flat_rate;               /* 5:025A  FLATRATE option, credits     */
static int tell_flat_rate;   /* 5:0258  TELLUSRF option (Y/N)        */
static int tell_credit_rate; /* 5:0256  TELLUSRC option (Y/N)        */
static int msg_to_show;      /* 5:0254  message number being shown   */
int cmd_char; /* 5:0252  typed command, upper case                         */
static int demo_days_left;    /* 5:0250  days left of the demo        */
static int demo_length;       /* 5:024E  length of the demo in days   */
static char demo_notice[161]; /* 5:01AD  text of the demo messages    */
static int skip_save;   /* 5:01AB  leave without saving                      */
int module_num;         /* 5:01A9  module number                */
static int court_cases; /* 5:01A7  cases kept in the court book */
char warlock_place[3];  /* 5:01A4  place offering W (warlock)               */
char typed_word[81];    /* 5:0153  the first word typed         */
int typed_char;         /* 5:0151  first character typed        */
static struct date work_date; /* 5:014D  date converted to Unix time  */
struct player king_rec;       /* 5:003D  the ruler's player record    */

/*
init__xclibur: the module's start-up routine and its only export.  It
clears two work flags, gets the module name from XCLIBUR.MDF, registers
the module, opens the two message files, reads the options (the credit
rate, the flat rate and the two yes/no questions) and opens the seven
Btrieve files of the game with the file names and record lengths the
sysop's options give.  It reserves the per-user data area, counts the
players on file (key 3 holds one record per player) and looks up the
King, or else the Queen, of Camelot; with neither on file it reports an
error at the console and sets the error flag.
*/
void EXPORT init__xclibur(void) {
  char key;      /* key value for the player count        */
  char* fname;   /* the file name option being opened     */
  char text[82]; /* work text (cleared, never used)       */
  int found;     /* result of the last Btrieve call       */

  text[0] = 0;
  msg_to_show = 0;
  game_error = 0;
  stzcpy(xclibur_module.descrp, gmdnam("XCLIBUR.MDF"), MNMSIZ);
  module_num = register_module(&xclibur_module); /* module number     */
  game_msgs = opnmsg("XCLIBUR.MCV");             /* the game texts    */
  option_msgs = opnmsg("XCLIBRSA.MCV");          /* the options       */

  /* the credit rate and the flat rate; the yes/no questions are */
  /* only asked when the matching rate is in use                 */
  credit_rate = numopt(CRDTRATE, 0, 32767);
  flat_rate = numopt(FLATRATE, 0, 32767);
  if (flat_rate != 0) {
    tell_flat_rate = ynopt(TELLUSRF);
  }
  if (credit_rate != 0) {
    tell_credit_rate = ynopt(TELLUSRC);
  }

  /* the seven Btrieve files: file name option, record length */
  fname = stgopt(TOWNFILE);
  town_file = opnbtv(fname, 38); /* the cities        */
  galfree(fname);
  fname = stgopt(CNTYFILE);
  county_file = opnbtv(fname, 30); /* the counties      */
  galfree(fname);
  fname = stgopt(DATAFILE);
  player_file = opnbtv(fname, 272); /* the players       */
  galfree(fname);
  fname = stgopt(MSGFILE);
  msg_file = opnbtv(fname, 479); /* player messages   */
  galfree(fname);
  fname = stgopt(BOOKFILE);
  book_file = opnbtv(fname, 1367); /* the court book    */
  galfree(fname);
  fname = stgopt(PNLTYFIL);
  penalty_file = opnbtv(fname, 42); /* the penalties     */
  galfree(fname);
  fname = stgopt(NEWSFILE);
  news_file = opnbtv(fname, 165); /* the news          */
  galfree(fname);

#ifdef GCWINNT
  dclvda(sizeof(struct vdarec)); /* the per-user data area (struct vdarec) */
#else
  dclvda(1181); /* the per-user data area (struct vdarec) */
#endif

  /* count the players: key 3 of the court book file */
  setbtv(book_file);
  key = 2;
  court_cases = 0;
  found = qrybtv(&key, 3, 55);
  if (found) {
    court_cases = 1;
  }
  while (found) {
    found = qnpbtv(56);
    if (found) {
      court_cases++;
    }
  }
  rstbtv();

  /* the King of Camelot, or failing that the Queen */
  setbtv(player_file);
  found = obtbtv(&king_rec, "King", 3, 5);
  if (!found) {
    found = obtbtv(&king_rec, "Queen", 3, 5);
  }
  rstbtv();
  if (!found) {
    game_error = 1;
    shocst("Excalibur! Error ", "No designated King in Camelot!");
  }
  shocst("Excalibur! is online.", "Excalibur! has been initialized.");
}

/*
The input routine of the game (input state machine), named by the module
block as both the input routine and the status-input routine.  It runs
every time the player of this channel sends a line or a status code while
the module is in charge, and it does the work for the input state
(usrptr->substt) the player is in; the case labels are the states.  It
returns the state the player ends up in.

Before the states: a game with its error flag set says so and sends the
player away; the character typed (the first letter of the first word,
upper-cased, in cmd_char) and the player's record are looked after
first (the user's own record is refreshed from the shared copy when the
player is the King, and saved), a sysop with the "audit" option on gets
a line of the audit trail for the text, and a typed X in one of a few
menus takes the player out (state 400).

State 0 is the entry from the main menu and holds the registration and
demonstration check of the game: it tells a registered system from a
demonstration copy and limits the demonstration in time (inputs: the
keyword of the option VALIDATN, checked by check_registration_key,
today's date and the stand-in King's record; effect: a demonstration copy
shows its banner and the days left, and a player is sent away when the
period is over or the check fails).  The steps are the original's,
unchanged.  Then the shared files are refreshed and the player is put on
the road.

State 10 shows the help text of a command of the Camelot menu.  States
25 to 27 let the player choose the name of the character (ask, check,
confirm).  States 30 to 36 are the King's court: the accused is named
(30, 31), the text of the case is written (33), the King sits in
judgement (34, 35) and fixes the share of the fine that the plaintiff
gets (36).  States 45 and 47 let a citizen vote on a court case (45 shows
the case, 47 counts the vote).  States 50 to 70 are the mapmaker's: the
menu (50), the lord or lady wanted for 500 gold pieces (55, 60: the
name asked for; 65: where the person is and what they have) and a
county or map place wanted for 200 (70).  State 100 is the entry to
the Camelot menu (the credits asked for the game are announced and agreed
to there) and 110 the menu itself; 112 shows the status and pays the
wages; 113 to 115 hire and sell knights; 120 is the royal vaults; 130
and 132 the sorceress, 140 the beggar and 150 the fork of the road.
States 153 to 159 are the alley, where a cutpurse or highwaymen can be hired
against another player: the price (153, 154), the name of the victim
(156, 158) and a taunt for the victim to read (159).  State 165 lists the
pecking order of the kingdom, 170 and 175 go to the tiltyard, 200 and 250
are the questing menu and its commands, 260 to 270 are the moves on the
map and the meeting with a named player, and 275 to 288 are decrees and
city battles.  States 290 to 370 are the scouts, the help screens of the
questing menu (300), the pardons (310, 312), the shops and the road fork
(320), the warlock (340 to 347) and the trip by potion (350 to 370).
State 400 leaves the game.  States 500 to 560 are the Royal Mailroom: the
letter is written (500), the addressee chosen (510, 520) and the mail read
(550, 560).  States 600 to 640 are the stages of a duel on the plains for
stakes, run by plains_duel_for_stakes: the weapons (600, 610), the terms
(620), the kind of duel (630) and the duel itself (640).
*/
STATIC int xclibur_input(void) {
  unsigned char ok;           /* yes/no result of a check or lookup    */
  char place_code[3];         /* a map code (letter, digit) as text    */
  char first_letter[2];       /* a county's first letter, as text      */
  char* need_key;             /* the key a player needs (option text)  */
  unsigned char court_stage;  /* the key byte of a court book search   */
                              /* (state 45)                            */
  char* keyword;              /* the registration keyword (option)     */
  int result;                 /* a scratch result                      */
  int number;                 /* a scratch number: the audit option    */
                              /* here, a typed number or an amount     */
                              /* owed in the states below              */
  int from_vault, from_purse; /* what a fine took from a vault and     */
                              /* from a purse                          */
  int attempts;               /* tries at filing a news item           */
  long scaled;                /* a scaled amount                       */
  register int fine;          /* the fine of a court case, and the     */
                              /* price in gold of a cutpurse or thugs  */
  struct dosdate_t today;     /* today's date                          */
  char text[81];              /* general text buffer                   */
  char audit_line[32];        /* the line of the audit trail           */
  struct penalty pen;         /* a penalty record                      */
  struct court c;             /* a court book record                   */
  struct news item;           /* a news item                           */

  setmbk(game_msgs); /* the game's texts, XCLIBUR.MCV       */
  if (game_error) {  /* the game has an error: say so       */
    prfmsg(BOMBOUT);
    outprf(usrnum);
    clrprf();
    skip_save = 1;
    return (0);
  }
  cmd_char = ' '; /* no command letter yet (a blank)     */
  if (usrptr->substt != 0 && usrptr->substt != 170 && usrptr->substt != 400) {
    if (usrptr->substt != 100) {
      if (vda->plr.status_bits & 1) { /* status_bits bit 1: the King */
        vda->plr = king_rec;          /* take the shared record     */
      }
      save_player_record(&vda->plr);
    }
    strncpy(typed_word, margv[0], 80); /* the first word typed    */
    typed_word[80] = 0;
    typed_char = typed_word[0]; /* its first character     */
    if (status == 240) {        /* a cycle poll: nothing was typed  */
      typed_char = 0;
    }
    cmd_char = toupper(typed_char);
    result = 0;
    setmbk(option_msgs); /* the options, XCLIBRSA.MCV        */
    number = ynopt(AUDECHO);
    rstmbk();
    if (number && !haskey("MASTER") && strlen(typed_word) != 0) {
      /* the sysop wants the commands echoed to the audit trail:  */
      /* anybody but a master key holder is logged                */
      strncpy(text, typed_word, 60);
      text[60] = 0;
      sprintf(audit_line, "Excalibur! Command: %c", typed_char);
      shocst(audit_line, text);
    }
  }
  if (cmd_char == 'X') { /* X: leave from a few menus       */
    switch (usrptr->substt) {
      case 100: /* the Camelot menu entry          */
        skip_save = 1;
      case 110: /* the Camelot menu                */
      case 200: /* the other menu                  */
      case 250:
        usrptr->substt = 400; /* state 400: leave the game       */
        break;
      default:
        break;
    }
  }
  switch (usrptr->substt) {
    case 0: /* entry from the main menu        */
      skip_save = 0;
      vda->plr.knights = 0;             /* knights cleared on entry        */
      if (uacoff(usrnum)->ansifl & 1) { /* the player has ANSI        */
        msg_to_show = SAYHELLO;         /* ANSI greeting              */
      } else {
        msg_to_show = NAINTRO; /* plain greeting             */
      }
      prfmsg(msg_to_show);
      outprf(usrnum);
      clrprf();

      /*
      Registration and demonstration check.  Purpose: tell a registered
      system from a demonstration copy and limit the demonstration in
      time.  Inputs: the keyword of the option VALIDATN (XCLIBRSA.MCV),
      this system's registration number (check_registration_key,
      4:23D5), today's date and the stand-in King's record.  Effect:
      demo_flag is set for a demonstration copy, which shows its banner
      and the days left; when the period is over or the check fails the
      player is told so and sent away.  The steps are the original's,
      unchanged.
      */
      setmbk(option_msgs);
      keyword = stgopt(VALIDATN);
      if (stricmp(keyword, "EXTENDED") != 0) {
        demo_length = 21;
      } else {
        demo_length = 28;
      }
      rstmbk();
      ok = check_registration_key(keyword);
      galfree(keyword);
      if (!ok) {
        demo_flag = 1; /* demonstration version           */
      } else {
        demo_flag = 0; /* registered: the full game       */
      }
      if (demo_flag) {
        /* demo banner                                              */
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(XCLBLINK);
          prfmsg(FLRED);
        }
        prf("\n");
        print_centred_line("DEMONSTRATION VERSION");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(XCLNORM);
          prfmsg(FLWHITE);
          outprf(usrnum);
          clrprf();
        }

        ok = load_other_player("Arthur the Impotent", 4);
        if (ok) {
          setmbk(option_msgs);
          need_key = stgopt(KEYREQRD);
          rstmbk();
          if (strcmp(need_key, "ANY") != 0 && !haskey(need_key)) {
            ok = 0;
          }
          galfree(need_key);

          _dos_getdate(&today);
          sprintf(vda->plr2.taunt, "%2d", today.month);
          sprintf(&vda->plr2.taunt[2], "/%2d", today.day);
          sprintf(&vda->plr2.taunt[5], "/%2d", today.year % 100);
          if (strcmp(vda->plr2.key0, "dummy_Excalibur!_king") != 0) {
            ok = 0; /* refused                      */
          }
          if (vda->plr2.standing == 1) {
            if (vda->plr2.thugs != 0) {
              ok = 0;
            }
            result = 0;
            setbtv(player_file);
            result = qgtbtv(vda->plr2.key4, 4);
            if (result == 0) {
              result = qltbtv(vda->plr2.key4, 4);
            }
            rstbtv();
            if (result != 0) {
              ok = 0;
            } else {
              vda->plr2.standing = 0;
              vda->plr2.thugs = date_text_to_day_number(vda->plr2.taunt);
              vda->plr2.status_bits |= 0x200;
              save_player_record(&vda->plr2);
            }
          } else {
            if (vda->plr2.standing != 0) {
              ok = 0; /* refused                */
            }
          }
        }

        result = vda->plr2.thugs + demo_length;
        demo_days_left = result - date_text_to_day_number(vda->plr2.taunt);
        if (demo_days_left == 1) {
          if (demo_length > 21) {
            sprintf(demo_notice,
                    "              This EXTENDED "
                    "Demonstration expires "
                    "TOMORROW!\n");
          } else {
            sprintf(demo_notice,
                    "               This "
                    "Demonstration Version "
                    "expires TOMORROW!\n");
          }
        } else {
          if (demo_length > 21) {
            sprintf(demo_notice,
                    "                "
                    "This EXTENDED "
                    "Demonstration "
                    "expires in %d "
                    "days\n",
                    demo_days_left);
          } else {
            sprintf(demo_notice,
                    "               "
                    "This "
                    "Demonstration "
                    "Version "
                    "expires in %d "
                    "days\n",
                    demo_days_left);
          }
        }
        if (demo_days_left < 11) {
          strcat(demo_notice,
                 "        If you enjoy the game, "
                 "urge your sysop to register it "
                 "soon.\n");
        }
        if (abs(demo_days_left) > demo_length) {
          ok = 0; /* refused                           */
        }

        if (!ok) {
          /* refused                                             */
          setmbk(option_msgs);
          need_key = stgopt(KEYREQRD);
          rstmbk();
          if (strcmp(need_key, "ANY") != 0 && !haskey(need_key)) {
            /* they have no key to play the demo            */
            prf("Sorry, you do not have sufficient access to "
                "play Excalibur!.\n");
          } else {
            /* a data integrity error                       */
            prf("\nThere is a data integrity error.  Please "
                "reload all files or download a\n");
            prf("new copy of the Excalibur! Demo for The Major "
                "BBS from The Party Line BBS\n");
            prf("(707) 542-3193.\n");
          }
          prf("Press <Enter>...");
          outprf(usrnum);
          clrprf();
          galfree(need_key);
          skip_save = 1;
          return (0);
        }

        if (date_text_to_day_number(vda->plr2.taunt) > result) {
          /* the demonstration time has run out                  */
          prf("\nThe time allotted to run the demo version has "
              "elapsed.\n");
          prf("To register the game, please contact The Party "
              "Line BBS\n");
          prf("(707) 542-3193 by modem, or call voice at (707) "
              "542-3292.\n");
          prf("Press <Enter>...");
          outprf(usrnum);
          clrprf();
          skip_save = 1;
          return (0);
        }
        vda->plr2.taunt[0] = 0;
        vda->plr2.status_bits |= 0x200;
        save_player_record(&vda->plr2);
      }

      /* Common to the demo and the full game: today's date for the    */
      /* day check, a refresh of the shared files, and the start.      */
      getdate(&work_date);
      bgncnc();
      cncall();
      endcnc();
      find_county_by_code("M5");        /* the county of Camelot, M5     */
      dragon_hoard = vda->town.coffers; /* the city's coffers */
      /* the travel hint: a random letter A-Z and a digit 0-9 as text  */
      warlock_place[0] = rand() * 26L / 32768L + 'A';
      warlock_place[1] = rand() * 10L / 32768L + '0';
      warlock_place[2] = 0;
      typed_char = ' ';
      usrptr->substt = 100;           /* on to the Camelot menu entry    */
      vda->plr.status_bits |= 0x8000; /* flag bit 0x8000 of status_bits  */
      prf("X to Exit, <Enter> to continue...");
      outprf(usrnum);
      clrprf();
      break;
    case 10:
      /*
      State 10: the help screen of one command of the Camelot menu.
      The letter that was typed (cmd_char) after the help prompt
      picks the text, a ? gets the expert help, an X nothing; then the
      player is sent back to the Camelot menu (state 110).
      */
      if (uacoff(usrnum)->ansifl & 1) { /* ANSI: clear the screen     */
        prfmsg(ACLRSCR);
      } else {
        prf("\n\n\n\n\n\n\n\n");
      }
      outprf(usrnum);
      clrprf();
      switch (cmd_char) { /* the command letter typed        */
        case 'S':
          prfmsg(STATHELP);
          break;
        case 'G':
          prfmsg(GRIEHELP);
          break;
        case 'H':
          prfmsg(HIREHELP);
          break;
        case 'Q':
          prfmsg(QUESHELP);
          break;
        case 'I':
          prfmsg(INFOHELP);
          break;
        case 'V':
          prfmsg(VAULHELP);
          break;
        case 'P':
          prfmsg(POTIHELP);
          break;
        case 'D':
          prfmsg(DISPHELP);
          break;
        case 'O':
          prfmsg(OPENHELP);
          break;
        case 'F':
          prfmsg(FINEHELP);
          break;
        case 'C':
          prfmsg(COURHELP);
          break;
        case 'R':
          prfmsg(ROYAHELP);
          break;
        case 'M':
          prfmsg(MAPHELP);
          break;
        case 'K':
          prfmsg(KNIGHELP);
          break;
        case 'J':
          prfmsg(JOUSHELP);
          break;
        case 'W':
          prfmsg(WARHELP);
          break;
        case 'A':
          prfmsg(ASKHELP);
          break;
        case '?':
          prfmsg(XPRTHELP);
          break;
        case 'X': /* X: no help, back to the menu    */
          btuinj(usrnum, 240);
          break;
        default:
          prf("\n\n         Sorry, m'%s, but there is no help for the "
              "command %c",
              vda->plr.key3, cmd_char);
      }
      if (cmd_char != 'X') {
        prf("\n\nPress <Enter> to return to the main menu...  ");
        outprf(usrnum);
        clrprf();
        usrptr->substt = 110; /* back to the Camelot menu        */
        break;
      }
      usrptr->substt = 110; /* X: straight back                */
      break;
    case 25:
      /*
      State 25: asks the player for the name of the character.  The
      prompt comes when the answer to the question before was Y (or on
      the cycle poll, status 240); any other answer goes to the
      status screen and the wages.
      */
      if (cmd_char == 'Y' || status == 240) {
        prf("\n\nPlease enter thy name as thou wouldst have it known "
            "to thy peers.  Prithee,\n");
        prf("do not include thy title, as that is already assigned to "
            "thee.  Forsooth, if\n");
        prf("thou wast to enter thy name as \"Lord Byron\", then thy "
            "peers would see thy\n");
        prf("name as Lord Lord Byron, or possibly someday as King "
            "Lord Byron, which might\n");
        prf("subject thee to unjust ridicule.  Thy alias must be from "
            "4 to 29 characters.\n\n");
        prf("Please enter thy new name now, or strike <Enter> to use "
            "thy current identity.\n\n");
        outprf(usrnum);
        clrprf();
        usrptr->substt = 26; /* on to the typed name            */
      } else {
        usrptr->substt = show_status_and_pay_wages(0);
      }
      break;
    case 26:
      /*
      State 26: the name that was typed.  Under 4 characters the
      player keeps the old name; a name over 29 characters is cut; a
      name another character (key 4 of the players' file) or a user
      account (key 0 of the accounts) already has is refused.  A good
      name goes into the player record (plr.key4) and the rating is
      marked for recomputing; the player is asked to confirm it.
      */
      rstrin();                /* the line is in input            */
      if (strlen(input) < 4) { /* too short: keep the old name    */
        prf("Very well, your grace.\n");
      } else {
        if (strlen(input) > 29) { /* longer than the 29 allowed */
          prf("Your Grace, thine alias is too cumbersome.  It must "
              "be truncated\n");
          prf("to nine and twenty characters.\n");
          outprf(usrnum);
          clrprf();
          input[29] = 0; /* cut it short                    */
        }
        setbtv(player_file);    /* the players' file (DATAFILE)    */
        if (qeqbtv(input, 4)) { /* key 4: a character has that name */
          prf("Sorry, that name is already in use.  Please choose "
              "another.\n");
          outprf(usrnum);
          clrprf();
          rstbtv();
          usrptr->substt = 25; /* ask again                       */
          btuinj(usrnum, 240);
          break;
        }
        rstbtv();
        if (stricmp(input, vda->plr.key4) != 0) { /* a new name    */
          setbtv(accbb); /* the accounts: not a user-ID     */
          if (qeqbtv(input, 0)) {
            rstbtv();
            prf("Sorry, that name is already in use.  Please "
                "choose another.\n");
            outprf(usrnum);
            clrprf();
            usrptr->substt = 25;
            btuinj(usrnum, 240);
            break;
          }
          rstbtv();
        }
        strcpy(vda->plr.key4, input);  /* the character's new name  */
        vda->plr.status_bits |= 0x200; /* recompute the rating      */
      }
      prf("\n\n");
      outprf(usrnum);
      sprintf(text,
              "Henceforward, within the kingdom of Excalibur!, thou "
              "shalt be known as");
      print_centred_line(text);
      sprintf(text, "%s %s", vda->plr.key3, vda->plr.key4);
      print_centred_line(text);
      prf("\nDoes this meet with thy approval, m'%s? (Y/n)  ", vda->plr.key3);
      outprf(usrnum);
      clrprf();
      usrptr->substt = 27; /* ask whether the name will do    */
      break;
    case 27:
      /*
      State 27: the answer to "does this meet with thy approval".  Anything
      but Y puts the user-ID back as the name and asks again.
      */
      if (cmd_char != 'Y') { /* no: the user-ID is the name     */
        strcpy(vda->plr.key4, vda->plr.key0);
        vda->plr.status_bits |= 0x200;
        usrptr->substt = 25;
        btuinj(usrnum, 240);
      } else {
        prf("\nIt is so recorded!  If it shouldst become necessary to "
            "make a change\n");
        prf("for good and proper reason, contact thy sysop for "
            "assistance.\n\n");
        outprf(usrnum);
        clrprf();
        usrptr->substt = show_status_and_pay_wages(0);
      }
      break;
    case 30:
      /*
      State 30: the King's court.  The line typed is the name of the
      player to accuse (up to 37 characters; under 3 characters or an
      X gives it up and goes back to the Camelot menu), and
      file_court_charge looks the player up.
      */
      rstrin();
      if (strlen(input) > 37) {
        prf("\nName too long.  Enter the name again or X to abort.\n"
            "\n");
        outprf(usrnum);
        clrprf();
        break;
      }
      if (strlen(input) < 3 || strcmp(typed_word, "X") == 0) {
        usrptr->substt = 110; /* nothing to file: the menu       */
        btuinj(usrnum, 240);
      } else {
        file_court_charge();
      }
      break;
    case 31:
      file_court_charge();
      break;
    case 33:
      /*
      State 33: the editor for the text of a court case (up to 400
      characters, in the message record's body, vda->msg.body); when
      the player leaves it, finish_court_deposition (2:6EBC) decides
      what to do.  Then the King goes on to state 35 and any other
      player to the state the second record keeps in its word
      unk_0x103.
      */
      result = 401; /* room for 400 characters         */
      number = 0;
      vda->msg.body[0] = 0;
      bgnedt(result, vda->msg.body, number, NULL, finish_court_deposition, 8);
      if (vda->plr.status_bits & 1) { /* the King: on to the verdict     */
        usrptr->substt = 35;
      } else if (vda->plr2.unk_0x103 != 0) { /* a state to return to */
        usrptr->substt = vda->plr2.unk_0x103;
      }
      break;
    case 34:
    case 35:
      kings_court_session();
      break;
    case 36:
      /*
      State 36: the King's judgement.  The line typed is the percentage
      of the fine (the word unk_0xFF of the accused's record) that goes
      to the plaintiff.  The fine is taken from the accused's vault
      (plr2.vault) and then from the purse (plr2.gold) and goes to the
      King; what cannot be paid is entered as a penalty, and the
      court's mail tells the accused.  Then the King pays the
      plaintiff's share from the vault and then the purse, and the case
      is closed.  A player who has left the game meanwhile is told so.
      */
      number = atol(typed_word);
      if (number > 100 || number < 0) {
        scold_jester();
        prf("Please select the percentage to be paid to the "
            "plaintiff, from 0 to 100:  ");
        outprf(usrnum);
        clrprf();
        break;
      }
      fine = vda->plr2.unk_0xFF; /* the fine, unk_0xFF of plr2      */
      scaled = fine * number;
      result = scaled / 100; /* the plaintiff's share           */
      prf("Very well, your Majesty.  The rogue %s shalt be\n", vda->plr2.key4);
      prf("notified to pay the Crown %d pieces of gold.  To demonstrate "
          "your\n",
          fine);
      prf("generosity, you advance %d gold pieces of thine own to the "
          "account\n",
          result);
      prf("of %s.\n\n", vda->plr2.other_party);
      outprf(usrnum);
      clrprf();
      /* the plaintiff's name (plr2.other_party) goes into the King's */
      /* record too, as the accused's record is read again below      */
      strcpy(vda->plr.other_party, vda->plr2.other_party);
      ok = load_other_player(vda->plr2.key4, 4);
      if (!ok) { /* the accused has left the game   */
        prf("The defendant hast deserted Excalibur!   There is no "
            "longer such a person\n");
        prf("in the kingdom.  The fine is forfeit; thou keepest thy "
            "%d GPs for thyself.\n",
            result);
        outprf(usrnum);
        clrprf();
        vda->plr.other_party[0] = 0;
        vda->plr2.unk_0xFF = 0;
        vda->unk_0x268 = 0;
        vda->sentence_kind = 0;
        usrptr->substt = 35;
        break;
      }
      from_purse = from_vault = 0;  /* what the fine took              */
      if (fine > vda->plr2.vault) { /* plr2.vault: the vault */
        from_vault = vda->plr2.vault;
      } else {
        from_vault = fine;
      }
      vda->plr2.vault -= from_vault;
      if (from_vault < fine) { /* plr2.gold: the purse pays on */
        from_purse = (fine - from_vault > vda->plr2.gold) ? vda->plr2.gold
                                                          : fine - from_vault;
        vda->plr2.gold -= from_purse;
      }
      number = fine - (from_vault + from_purse); /* what is still owed    */
      if (number) {
        record_penalty(vda->plr2.key4, &number, 70);
      }
      strcpy(vda->msg.key0, vda->plr2.key4); /* the court's message   */
      strcpy(vda->msg.sent_date, vda->plr.last_played);
      strcpy(vda->msg.title, king_rec.key3);
      strcpy(vda->msg.key1, king_rec.key4);
      sprintf(vda->msg.body,
              "Thou art found guilty of crimes in "
              "Excalibur!  On this day, the %s\n",
              king_rec.key3);
      sprintf(text,
              "levied a fine of %d gold pieces upon thee, %d of "
              "which are awarded to\n",
              fine, result);
      strcat(vda->msg.body, text);
      sprintf(text, "thy accuser, %s.", vda->plr.other_party);
      strcat(vda->msg.body, text);
      if (number) {
        strcat(vda->msg.body,
               "  After emptying thy purse and "
               "thy\n");
        sprintf(text,
                "account in the vaults, thou still owest %d GPs "
                "to the %s,\n",
                number, king_rec.key3);
        strcat(vda->msg.body, text);
        strcat(vda->msg.body,
               "which shall be collected at another "
               "time.\n");
      } else {
        if (from_purse) {
          if (from_purse > 1) {
            sprintf(text, "  Thy purse yielded %d GPs.\n", from_purse);
          } else {
            sprintf(text, "  Thy purse contained one GP.\n");
          }
          strcat(vda->msg.body, text);
        } else {
          strcat(vda->msg.body, "\n");
        }
        if (from_vault) {
          if (from_vault > 1) {
            sprintf(text,
                    "%d GPs were confiscated from thy "
                    "account in the %s's vault.\n",
                    from_vault, king_rec.key3);
          } else {
            sprintf(text,
                    "One Gold Piece was confiscated from "
                    "thy account in the %s's vault.\n",
                    king_rec.key3);
          }
          strcat(vda->msg.body, text);
        }
        strcat(vda->msg.body,
               "The Crown thanks thee.  Happy "
               "Questing!\n");
      }
      store_mail_message(); /* post the court's message        */
      if (from_vault + from_purse) {
        vda->plr2.status_bits |= 0x200;
      }
      save_player_record(&vda->plr2);
      vda->plr.vault += from_vault;
      vda->plr.gold += from_purse;
      strcpy(text, vda->plr2.key4); /* keep the accused's name         */
      ok = load_other_player(vda->plr.other_party, 4);
      if (!ok) { /* the accuser has left the game   */
        prf("The plaintiff hast deserted Excalibur!   There is no "
            "longer such a person\n");
        prf("in the kingdom.  The fine stands, but thou keepest it "
            "all for thyself.\n");
        outprf(usrnum);
        clrprf();
        vda->plr.other_party[0] = 0;
        vda->plr2.unk_0xFF = 0;
        vda->unk_0x268 = 0;
        vda->sentence_kind = 0;
        usrptr->substt = 35;
        btuinj(usrnum, 240);
        break;
      }
      strcpy(vda->plr.other_party, text);
      from_vault = from_purse = 0;
      from_vault = (result > vda->plr.vault) ? vda->plr.vault : result;
      if (from_vault) {
        prf("%d GPs from thy vault hath been paid to %s %s\n", from_vault,
            vda->plr2.key3, vda->plr2.key4);
      }
      vda->plr.vault -= from_vault;
      vda->plr2.vault += from_vault;
      if (result > from_vault) {
        from_purse = (result - from_vault > vda->plr.gold)
                         ? vda->plr.gold
                         : result - from_vault;
      }
      if (from_vault && from_purse) {
        /* (sic) the %d has no argument */
        prf("%d GPs have also been paid from thy purse to make up the "
            "defecit.\n");
      } else if (from_purse) {
        /* (sic) the %d %s %s have no arguments */
        prf("%d GPs from thy purse hath been paid to %s %s\n");
      }
      vda->plr2.vault += from_purse;
      vda->plr2.status_bits |= 0x200;
      save_player_record(&vda->plr2);
      if (result - (from_vault + from_purse)) {
        prf("Thou hast not enough cash to pay the full %d GPs to the "
            "plaintiff,\n",
            result);
        prf("so the %d thou hast available must suffice!\n",
            from_vault + from_purse);
        outprf(usrnum);
        clrprf();
      }
      sprintf(text,
              "Defendant was fined %d GPs, %d of which were paid to "
              "the plaintiff.",
              fine, from_vault + from_purse);
      close_court_case(vda->plr.other_party, text, 1);
      vda->plr.other_party[0] = 0;
      vda->plr2.unk_0xFF = 0;
      vda->unk_0x268 = 0;
      vda->sentence_kind = 0;
      usrptr->substt = 35;
      btuinj(usrnum, 240);
      break;
    case 37:
      /*
      State 37: the King rules on a court case (the line typed is one
      letter): F fines the accuser 500 gold pieces for a case the King
      finds without ground, D dismisses the case with a warning, and I
      sends the King to the investigating state (33) to write the
      verdict out.  Both F and D tell the accuser by mail, close the
      case in the court's record and send the King back to the court
      (state 35).  Any other letter is scolded.
      */
      switch (cmd_char) {
        case 'F':
          fine = 500; /* the fine for a rejected case    */
          /* the accuser (named in plr2.other_party) is looked up;    */
          /* their name is kept in the vda text saved_name            */
          strcpy(vda->saved_name, vda->plr2.key4);
          ok = load_other_player(vda->plr2.other_party, 4);
          if (!ok) { /* the accuser has left the game   */
            prf("The accuser hast deserted Excalibur!   There is no "
                "longer such a person\n");
            /* (sic) the format has no %d; result is pushed anyway */
            prf("in the kingdom.  The fine is forfeit.\n", result);
            outprf(usrnum);
            clrprf();
            vda->plr.other_party[0] = 0;
            vda->plr2.unk_0xFF = 0;
            vda->unk_0x268 = 0;
            vda->sentence_kind = 0;
            usrptr->substt = 35;
            break;
          }
          from_purse = from_vault = 0;  /* what the fine took         */
          if (fine > vda->plr2.vault) { /* plr2.vault: the vault */
            from_vault = vda->plr2.vault;
          } else {
            from_vault = fine;
          }
          vda->plr2.vault -= from_vault;
          if (from_vault < fine) { /* plr2.gold: the purse pays on */
            from_purse = (fine - from_vault > vda->plr2.gold)
                             ? vda->plr2.gold
                             : fine - from_vault;
            vda->plr2.gold -= from_purse;
          }
          number = fine - (from_vault + from_purse); /* what is still owed */
          strcpy(vda->msg.key0, vda->plr2.key4);     /* the court mail */
          strcpy(vda->msg.sent_date, vda->plr.last_played);
          strcpy(vda->msg.key1, king_rec.key4);
          strcpy(vda->msg.title, king_rec.key3);
          if (number) {
            record_penalty(vda->plr2.key4, &number, 70);
            strcat(vda->msg.body,
                   "  After emptying thy purse and "
                   "thy account in the vaults, "
                   "thou still\n");
            sprintf(text,
                    "owest %d GPs to the %s, which shall be "
                    "collected at another time.\n",
                    number, king_rec.key3);
            strcat(vda->msg.body, text);
          } else {
            if (from_purse) {
              if (from_purse > 1) {
                sprintf(text, "  Thy purse yielded %d GPs.\n", from_purse);
              } else {
                sprintf(text, "  Thy purse contained one GP.\n");
              }
              strcat(vda->msg.body, text);
            } else {
              strcat(vda->msg.body, "\n");
            }
            if (from_vault) {
              if (from_vault > 1) {
                sprintf(text,
                        "%d GPs were confiscated thy "
                        "account in the %s's vault.\n",
                        from_vault, king_rec.key3);
              } else {
                sprintf(text,
                        "One Gold Piece was confiscated "
                        "from thy account in the %s's "
                        "vault.\n",
                        king_rec.key3);
              }
              strcat(vda->msg.body, text);
            }
            strcat(vda->msg.body,
                   "The Crown thanks thee.  Happy "
                   "Questing!\n");
          }
          store_mail_message(); /* post the court's message   */
          vda->plr2.key2 -= from_vault + from_purse; /* key2, the rating */
          if (from_vault + from_purse) {
            vda->plr2.status_bits |= 0x200;
          }
          save_player_record(&vda->plr2);
          vda->plr.vault += from_vault; /* the King takes it    */
          vda->plr.gold += from_purse;
          prf("The scurrilous rogue %s shalt be apprised\n", vda->plr2.key4);
          prf("of thy decision upon next arriving in thy kingdom, my "
              "Liege.\n");
          outprf(usrnum);
          clrprf();
          sprintf(text,
                  "This case wast rejected by the %s, the Accuser "
                  "hast been fined 500 GPs.",
                  king_rec.key3);
          close_court_case(vda->plr2.key4, text, 0);
          strcpy(vda->plr2.other_party, vda->plr2.key4);
          strcpy(vda->plr2.key4, vda->saved_name);
          vda->saved_name[0] = 0;
          usrptr->substt = 35;
          btuinj(usrnum, 240);
          break;
        case 'D':
          /* dismissed: the accuser is told by mail */
          strcpy(vda->msg.key0, vda->plr2.other_party);
          strcpy(vda->msg.sent_date, vda->plr.last_played);
          strcpy(vda->msg.body,
                 "We dismissed the charges thou hast "
                 "made");
          sprintf(text, " against %s\n", vda->plr2.key4);
          strcat(vda->msg.body, text);
          strcat(vda->msg.body,
                 "We shall not fine thee this time, "
                 "but beware lest we loseth the royal "
                 "temper!\n");
          strcpy(vda->msg.title, king_rec.key3);
          strcpy(vda->msg.key1, king_rec.key4);
          store_mail_message();
          sprintf(text, "Case dismissed by the %s.", king_rec.key3);
          close_court_case(vda->plr2.key4, text, 1);
          usrptr->substt = 35;
          btuinj(usrnum, 240);
          break;
        case 'I':
          prfmsg(KINGSAYS);
          outprf(usrnum);
          clrprf();
          strcpy(vda->plr2.typed_text, "King");
          usrptr->substt = 33;
          btuinj(usrnum, 240);
          break;
        default:
          prf("Your Majesty, your subjects INSIST that you make a "
              "ruling (D, F, or I).\n");
          prfmsg(DISPOSIT);
          outprf(usrnum);
          clrprf();
      }
      break;
    case 38:
      /*
      State 38: the King sets the penalty of a guilty verdict.  The
      number of guilty votes is plr2.unk_0xFF (the percentage) and the
      number of voters plr2.voters: a verdict needs 80% guilty with at
      least ten voting.  Then the letter typed picks the penalty: 1 a
      fine (state 39 asks for the amount), 2-4 days of sentence (state
      39 too, the number is kept in unk_0xFF) and 5 the death penalty.
      */
      if (cmd_char == '5' &&
          (vda->plr2.unk_0xFF < 80 || vda->plr2.voters < 10)) {
        prf("Not enough guilty votes were cast to justify this "
            "verdict.\n");
        prf("It requires a minimum of 80%% guilty votes, with a "
            "minimum of\n");
        prf("ten players voting.  There was a %d%% guilty vote in "
            "this case\n",
            vda->plr2.unk_0xFF);
        prf("with %d voting.  Try again, and this time be more "
            "humane!\n",
            vda->plr2.voters);
        prfmsg(GUILTY);
        prf("Please select a number from one to four, Your Highness. "
            " ");
        outprf(usrnum);
        clrprf();
        return (usrptr->substt);
      }
      switch (cmd_char) {
        case '1':
          prf("\nPlease input the amount of the fine, Your Majesty "
              "(0-5000) : ");
          outprf(usrnum);
          clrprf();
          usrptr->substt = 39;
          vda->plr2.unk_0xFF = 1;
          break;
        case '2':
        case '3':
        case '4':
          prf("How long is the sentence in days (including today) ? ");
          outprf(usrnum);
          clrprf();
          vda->plr2.unk_0xFF = cmd_char - '0';
          usrptr->substt = 39;
          break;
        case '5':
          prf("Thy wrath is terrible, Highness.  May God have mercy for "
              "the poor wretch!\n");
          outprf(usrnum);
          clrprf();
          vda->plr2.unk_0xFF = 5;
          usrptr->substt = 39;
          break;
        default:
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FLGREEN);
          }
          prf("Prithee make thy selection, Highness.  1,2,3,4, or 5? ");
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FWHITE);
          }
          outprf(usrnum);
          clrprf();
      }
      break;
    case 39:
      /*
      State 39: the sentence the King passes.  What kind of sentence it
      is was kept by state 38 in the word unk_0xFF of the accused's
      record (1 a fine, 2 banishment from Camelot, 3 confinement to
      Camelot, 4 exile from the game for up to 3 days, 5 the death
      penalty); the line typed is the number: gold pieces for a fine
      (up to 5000), days otherwise (up to 10, exile up to 3).  A fine
      is not passed at once but sets the sum (the word takes the number
      instead of the kind) and goes on to state 36 for the plaintiff's
      share; the others are carried out here: the accused is told by
      the court's mail, a penalty record keeps the days, and the case
      is closed.
      */
      fine = atol(typed_word); /* the number typed                */
      if (fine < 0) {
        scold_jester();
        if (vda->plr2.unk_0xFF == 1) {
          prf("Please enter a fine from 0 to 5000 Gold Pieces.  ");
        } else if (vda->plr2.unk_0xFF < 4) {
          prf("Please enter a sentence from 0 to 10 days.  ");
        } else if (vda->plr2.unk_0xFF == 4) {
          prf("Please enter a sentence of 0 to 3 days.  ");
        }
        outprf(usrnum);
        clrprf();
        break;
      }
      if (vda->plr2.unk_0xFF == 1) {
        if (fine > 5000) {
          prf("Thou canst not fine a subject more than 5000 GPs, "
              "Your Majesty.\n");
          prf("Please enter a fine from 0 to 5000 Gold Pieces.  ");
          outprf(usrnum);
          clrprf();
          break;
        }
        if (fine) {
          vda->plr2.unk_0xFF = fine; /* the sum of the fine     */
          prf("What percentage will be paid to the plaintiff? "
              "(0-100) : ");
          outprf(usrnum);
          clrprf();
          usrptr->substt = 36;
          break;
        }
      } else if (vda->plr2.unk_0xFF < 4) { /* banished or confined    */
        if (vda->plr2.unk_0xFF == 2) {
          sprintf(text, "banished");
        }
        if (vda->plr2.unk_0xFF == 3) {
          sprintf(text, "confined");
        }
        if (fine > 10) {
          prf("A subject cannot be %s more than 10 days, Your "
              "Majesty.\n",
              text);
          prf("Please enter a sentence from 0 to 10 Days.  ");
          outprf(usrnum);
          clrprf();
          break;
        }
        if (vda->plr2.unk_0xFF == 2) {
          sprintf(text,
                  "The %s hast banished the defendant from "
                  "Camelot for %d days.",
                  king_rec.key3, fine);
        }
        if (vda->plr2.unk_0xFF == 3) {
          sprintf(text,
                  "The %s hast confined the defendant to "
                  "Camelot for %d days.",
                  king_rec.key3, fine);
        }
        close_court_case(vda->plr2.key4, text, 1);
        vda->sentence_kind = vda->plr2.unk_0xFF; /* keep the kind     */
        load_other_player(vda->plr2.key4, 4);
        if (vda->sentence_kind == 2) {
          vda->plr2.status_bits |= 0x100; /* banished            */
        } else {
          vda->plr2.status_bits |= 0x80; /* confined            */
        }
        vda->plr2.status_bits |= 0x200; /* recompute rating    */
        save_player_record(&vda->plr2);
        vda->plr2.unk_0xFF = vda->sentence_kind;
        /* the court's mail to the accused                          */
        strcpy(vda->msg.key0, vda->plr2.key4);
        strcpy(vda->msg.sent_date, vda->plr.last_played);
        strcpy(vda->msg.title, king_rec.key3);
        strcpy(vda->msg.key1, king_rec.key4);
        sprintf(vda->msg.body,
                "Thou hast been found guilty of "
                "crimes in Excalibur!  On this day, "
                "the %s\n",
                king_rec.key3);
        if (vda->plr2.unk_0xFF == 2) {
          sprintf(text,
                  "hast banished thee from entering Camelot "
                  "for a period of %d days!\n",
                  fine);
        }
        if (vda->plr2.unk_0xFF == 3) {
          sprintf(text,
                  "hast confined thee to Camelot for a period "
                  "of %d days!\n",
                  fine);
        }
        strcat(vda->msg.body, text);
        store_mail_message();
        /* the penalty record: the accused, the date, B or C, days  */
        strcpy(pen.key0, vda->plr2.key4);
        strcpy(pen.set_date, vda->plr.last_played);
        if (vda->plr2.unk_0xFF == 2) {
          pen.kind = 'B';
        } else if (vda->plr2.unk_0xFF == 3) {
          pen.kind = 'C';
        }
        pen.days = fine;
        setbtv(penalty_file);
        ok = dinsbtv(&pen);
        if (!ok) {
          shocst("Excalibur! Error: ", "Error attempting to enter a penalty");
          prf("\n");
          vda->plr.unk_0xFF = 9;
          print_centred_line(
              "               ***   PENALTY ERROR "
              "  ***");
          print_centred_line(
              "*** An error occurred trying to enter "
              "the penalty. ***");
          print_centred_line(
              "Thy sysop will correct the error as "
              "soon as possible.");
          prf("\n\n");
          outprf(usrnum);
          clrprf();
        }
        rstbtv();
        usrptr->substt = 35;
        btuinj(usrnum, 240);
        break;
      }
      if (vda->plr2.unk_0xFF == 4) { /* exile, up to 3 days     */
        if (fine > 3) {
          prf("A subject cannot be exiled for more than 3 days, "
              "Your Majesty.\n");
          prf("Please enter a sentence from 0 to 3 days.  ");
          outprf(usrnum);
          clrprf();
          break;
        }
        ok = load_other_player(vda->plr2.key4, 4);
        if (!ok) { /* the accused has left the game   */
          prf("The defendant hast fled Excalibur!   There is no "
              "longer such a person\n");
          prf("in the kingdom.\n");
          outprf(usrnum);
          clrprf();
          vda->plr2.key4[0] = 0;
          vda->plr2.unk_0xFF = 0;
          vda->unk_0x268 = 0;
          vda->sentence_kind = 0;
          usrptr->substt = 35;
          btuinj(usrnum, 240);
          break;
        }
        vda->plr2.status_bits |= 0x180; /* exiled: both bits       */
        vda->plr2.status_bits |= 0x200;
        save_player_record(&vda->plr2);
        sprintf(text,
                "The %s hast exiled the defendant from "
                "Excalibur! for %d days.",
                king_rec.key3, fine);
        close_court_case(vda->plr2.key4, text, 1);
        strcpy(vda->msg.key0, vda->plr2.key4);
        strcpy(vda->msg.sent_date, vda->plr.last_played);
        strcpy(vda->msg.title, king_rec.key3);
        strcpy(vda->msg.key1, king_rec.key4);
        sprintf(vda->msg.body,
                "Thou hast been found guilty of "
                "crimes in Excalibur!  On this day, "
                "the %s\n",
                king_rec.key3);
        sprintf(text,
                "hast exiled thee from entering Excalibur! for a "
                "period of %d days!\n",
                fine);
        strcat(vda->msg.body, text);
        store_mail_message();
        strcpy(pen.key0, vda->plr2.key4);
        strcpy(pen.set_date, vda->plr.last_played);
        pen.kind = 'E';
        pen.days = fine;
        setbtv(penalty_file);
        insbtv(&pen);
        rstbtv();
        usrptr->substt = 35;
        btuinj(usrnum, 240);
      } else if (vda->plr2.unk_0xFF == 5) { /* the death penalty       */
        ok = load_other_player(vda->plr2.key4, 4);
        if (!ok) { /* the accused has left the game   */
          prf("The defendant hast fled Excalibur!   There is no "
              "longer such a person\n");
          prf("in the kingdom.\n");
          outprf(usrnum);
          clrprf();
          vda->plr2.key4[0] = 0;
          vda->plr2.unk_0xFF = 0;
          vda->unk_0x268 = 0;
          vda->sentence_kind = 0;
          usrptr->substt = 35;
          btuinj(usrnum, 240);
          break;
        }
        vda->plr2.status_bits |= 0x180;
        vda->plr2.status_bits |= 0x200;
        save_player_record(&vda->plr2);
        sprintf(text,
                "The %s hast exiled the defendant from "
                "Excalibur! for %d days.",
                king_rec.key3, fine);
        close_court_case(vda->plr2.key4, text, 1);
        strcpy(vda->msg.key0, vda->plr2.key4);
        strcpy(vda->msg.sent_date, vda->plr.last_played);
        strcpy(vda->msg.title, king_rec.key3);
        strcpy(vda->msg.key1, king_rec.key4);
        sprintf(vda->msg.body,
                "Thou hast been found guilty of "
                "crimes in Excalibur!  On this day, "
                "the %s\n",
                king_rec.key3);
        sprintf(text,
                "hast exiled thee from entering Excalibur! for a "
                "period of %d days!\n",
                fine);
        strcat(vda->msg.body, text);
        store_mail_message();
        usrptr->substt = 35;
        btuinj(usrnum, 240);
      }
      break;
    case 40:
      /*
      State 40: the King sets the tax rate (a percentage typed; 5 to 50
      is taken, over 50 or under 5 is refused with the reason and the
      old rate kept).  The rate is the city's daily tax (daily_taxes of
      the city record); the typed number is kept in the player record's
      word unk_0xFF meanwhile and cleared at the end.
      */
      vda->plr.unk_0xFF = atol(typed_word);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      if (vda->plr.unk_0xFF > 4 && vda->plr.unk_0xFF < 51) {
        vda->town.daily_taxes = vda->plr.unk_0xFF; /* the new rate    */
        save_city_record(&vda->town.key1);
        prf("Your Majesty, it is done!  Thy tax rate hast been set at "
            "%d%%!\n\n",
            vda->plr.unk_0xFF);
      }
      if (vda->plr.unk_0xFF > 50) {
        prf("Your Highness, we cannot charge a tax of %d%%!  We would "
            "be tarred and\n",
            vda->plr.unk_0xFF);
        prf("feathered and run out of the city upon a rail!  "
            "Therefore we will\n");
        prf("continue to collect the old tax rate of %d%%.\n\n",
            vda->town.daily_taxes);
      }
      if (vda->plr.unk_0xFF < 5) {
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("Your Majesty, if we collect a tax of %d%%, thou wouldst "
            "not have sufficient\n",
            vda->plr.unk_0xFF);
        prf("income to support thy tax collectors!  We will therefore "
            "continue to collect\n");
        prf("taxes at the existing rate of %d%%.\n\n", vda->town.daily_taxes);
      }
      outprf(usrnum);
      clrprf();
      usrptr->substt = 110;
      btuinj(usrnum, 240);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
      vda->plr.unk_0xFF = 0;
      break;
    case 43:
      show_next_court_case();
      break;
    case 45:
      /*
      State 45: a citizen is asked to vote on a court case.  The court
      book is searched for the cases that are at the voting stage (key
      3 of the book, code 2); the word unk_0x103 of the player's
      record counts the cases the player has been through in this
      sitting, so that many are stepped over.  If one is left, it is
      shown to the player (the plaintiff's statement, the accused's
      defence, the court's statement) and the player is asked whether
      the accused is innocent or guilty; the plaintiff's name is put
      into the second player record's key4 for state 47, which reads
      the case again and records the vote.  If there is no case left
      the player goes back to the menu.
      */
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(ACLRSCR);
        prfmsg(XCLBLINK);
        prfmsg(FLRED);
      }
      setbtv(book_file); /* the court book                  */
      court_stage = 2;   /* key 3: the stage "voting"       */
      result = 0;
      ok = obtbtv(&c, &court_stage, 3, 5);
      /* plr.unk_0x103: the cases dealt with so far                    */
      while (vda->plr.unk_0x103 > result) { /* step over the cases   */
        ok = anpbtv(&c, 6);                 /* already voted on      */
        if (ok) {
          result++;
        } else {
          break;
        }
      }
      rstbtv();
      if (ok) {
        prf("There is a case in the court of the %s which requires "
            "your vote!\n",
            king_rec.key3);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(XCLNORM);
          prfmsg(FLYELLOW);
        }
        outprf(usrnum);
        clrprf();
        sprintf(text, "CASE of %s %s vs. %s", c.title, c.key0, c.key1);
        print_centred_line(text);
        prf("\n\n");
        prf("%s %s, sayest:  ", c.title, c.key0);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLGREEN);
        }
        prf("%s\n", c.complaint); /* what the plaintiff said        */
        outprf(usrnum);
        clrprf();
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("\nIn defense, the accused stated the following:  ");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLGREEN);
        }
        prf("%s\n", c.defence); /* the accused's defence          */
        outprf(usrnum);
        clrprf();
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("\nThe %s had the following to say about this matter:  ",
            king_rec.key3);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLGREEN);
        }
        prf("%s\n", c.statement); /* the court's statement          */
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("\nIs %s Innocent or Guilty? (I/g) ", c.key1);
        outprf(usrnum);
        clrprf();
        strcpy(vda->plr2.key4, c.key0); /* the key for state 47     */
        usrptr->substt = 47;
      } else {
        usrptr->substt = (strcmp(vda->plr.key1, "M5") != 0) ? 200 : 110;
      }
      break;
    case 47:
      /*
      State 47: the vote.  The case is read again by the plaintiff's
      name (kept in the second record's key by state 45); a G counts
      one more guilty vote (guilty_votes of the case), any other
      answer one more innocent vote (innocent_votes), an answer that
      is neither I nor G being told so.  The case is written back,
      and the player goes on to the next case, or back to the menu
      when the player has been through as many as the game keeps (the
      word court_cases).
      */
      setbtv(book_file);
      getbtv(&c, vda->plr2.key4, 0, 5);
      if (cmd_char == 'G') {
        c.guilty_votes++; /* one more vote of guilty         */
        updbtv(&c);
        prf("As you wish, m'%s.  Thy vote of guilty hast been "
            "recorded.",
            vda->plr.key3);
      } else {
        c.innocent_votes++; /* one more vote of innocent       */
        updbtv(&c);
        if (cmd_char == 'I') {
          prf("As you wish, m'%s.  Thy vote of innocent hast been "
              "recorded.\n",
              vda->plr.key3);
        } else {
          prf("Thou didst enter an invalid choice.  It shall count "
              "as a vote of innocent.\n");
        }
      }
      rstbtv();
      outprf(usrnum);
      clrprf();
      vda->plr.unk_0x103++; /* one more case dealt with        */
      if (vda->plr.unk_0x103 >= court_cases) {
        if (vda->plr2.unk_0x103 != 0) {
          usrptr->substt = vda->plr2.unk_0x103; /* a state to go */
        } /* back to       */
        else if (strcmp(vda->plr.key1, "M5") != 0) {
          usrptr->substt = 200;
        } else {
          usrptr->substt = 110;
        }
      } else {
        usrptr->substt = 45; /* the next case                   */
      }
      btuinj(usrnum, 240);
      break;
    case 50:
      /*
      State 50: the mapmaker's menu, entered from the Camelot menu
      (the question is asked by ask_information_choice): L asks for
      information on a lord or lady, M for a map location, Q leaves;
      any other letter asks again.  Information on a lord or lady
      costs 500 gold pieces, paid in state 55 and not charged to the
      King (bit 1 of status_bits).
      */
      switch (cmd_char) {
        case 'Q':
          usrptr->substt = 110;
          btuinj(usrnum, 240);
          break;
        case 'L':
          strcpy(text, "mother");
          if (!(vda->plr.status_bits & 0x800)) {
            strcpy(text, "little brother");
          }
          prfmsg(DENOTHVS, text, vda->plr.key3);
          if (vda->plr.status_bits & 1) { /* bit 1: the King          */
            prf("No charge for you, your Majesty\n");
          }
          prf("\n");
          outprf(usrnum);
          clrprf();
          if (!(vda->plr.status_bits & 1)) {
            prf("Art thou still interested?  (Y/N) ");
            outprf(usrnum);
            clrprf();
            usrptr->substt = 55;
            break;
          }
          usrptr->substt = 60;
          break;
        case 'M':
          prfmsg(MAPMAKER);
          outprf(usrnum);
          clrprf();
          vda->plr.typed_text[0] = 0; /* typed_text emptied       */
          usrptr->substt = 70;
          break;
        default:
          ask_information_choice();
          break;
      }
      break;
    case 55:
      /*
      State 55: "Art thou still interested?"  Anything but Y goes back
      to the menu.  A Y costs 500 gold pieces (the purse is the long
      gold of the record; a player who cannot pay is scolded and sent
      on), the flag 0x200 is set in status_bits, and the player goes
      on to ask for the name (state 60, which this state runs into).
      */
      if (cmd_char != 'Y') {
        usrptr->substt = 110;
        btuinj(usrnum, 240);
        break;
      }
      if (vda->plr.gold < 500) {
        scold_penniless_player();
        usrptr->substt = 110;
        show_hit_enter_prompt();
        break;
      }
      vda->plr.gold -= 500; /* the fee                         */
      vda->plr.status_bits |= 0x200;
    case 60:
      /* State 60: the name of the lord or lady is asked for.          */
      prf("\nEnter the name exactly as it appears in the rankings.\n");
      prf("Do not include the person's title.\n");
      prf("Name : ");
      outprf(usrnum);
      clrprf();
      usrptr->substt = 65;
      break;
    case 65:
      /*
      State 65: the name is typed.  The record of that player is read
      (key 4, the character name); what is told is where the player
      is and how many knights are with them, the gold in the
      purse and in the vaults, whether the place is protected, and a
      hint for a player of the other sex.  A name that is not known
      costs the fee all the same (500 gold pieces were taken in
      state 55).  Then the player is sent back through the hit-enter
      prompt.
      */
      rstrin();
      if (strlen(input) > 37) {
        prf("\nName too long.  Enter the name again or X to abort."
            "\n\n");
        outprf(usrnum);
        clrprf();
        break;
      }
      if (load_other_player(input, 4)) {
        if (vda->plr2.status_bits & 0x800) {
          strcpy(text, "him");
        } else {
          strcpy(text, "her");
        }
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLGREEN);
        }
        /* plr2: the knights (knights), the purse (gold),           */
        /* the vaults (vault), status_bits bit 0x800 ("him")       */
        prf("%s %s is at %s with %u knights in retinue.\n", vda->plr2.key3,
            vda->plr2.key4, vda->plr2.key1, vda->plr2.knights);
        prf("There are %s gold coins upon %s,\n", l2as(vda->plr2.gold), text);
        prf("and %s stashed in the vaults of the %s at Camelot.\n",
            l2as(vda->plr2.vault), king_rec.key3);
        outprf(usrnum);
        clrprf();
        if (!vda->plr2.status_bits & 1 && strcmp(vda->plr2.key1, "M5") == 0) {
          /* in Camelot and not on the road: protected          */
          prf("In Camelot that %s is under the protection of "
              "the %s\n",
              vda->plr2.key3, king_rec.key3);
        } else if (!(vda->plr.status_bits & 1)) {
          prf("All of it can be thine if thou canst prevail!\n");
          if ((vda->plr.status_bits & 0x800) !=
              (vda->plr2.status_bits & 0x800)) {
            prf("Or mayhap thou hast a better notion of\n");
            prf("what thou wouldst like to do with %s. "
                "<nudge>\n",
                text);
          }
          outprf(usrnum);
          clrprf();
        }
      } else {
        prf("Sorry, m'%s, there is no person named %s.\n", vda->plr.key3,
            input);
        if (!(vda->plr.status_bits & 1)) {
          prf("  But I thank thee for the 500 coins.\n");
        }
      }
      prf("\n");
      goto done70;
    case 70:
      /*
      State 70: the mapmaker is asked about a place.  A Q leaves.  The
      fee is 200 gold pieces (free for the King, and not charged for
      the fief the player stands in).  The line is a county name (more
      than two characters, looked up by its first letter and name in
      the county file) or a map code of a letter and a digit (two
      characters).  The county found is told about: its kind (city,
      desert, swamp, forest, plain or mountain), the knights there, and
      for a city who owns it and what its tax coffers hold.  The place
      is marked as seen on the player's map, the digit picking the
      word and the letter the bit (the longs map_seen of the record).
      */
      rstrin();
      strncpy(text, input, 21);
      if (strcmp("Q", strupr(text)) == 0) {
        usrptr->substt = 110;
        btuinj(usrnum, 240);
        break;
      }
      if (vda->plr.gold <= 200) {
        prf("My %s, thy purse doth not contain enough gold to "
            "entice the mapmaker.",
            vda->plr.key3);
      } else {
        setbtv(county_file); /* the county file       */
        ok = 0;
        if (strlen(input) > 2) { /* a county name         */
          strncpy(text, input, 21);
          first_letter[0] = toupper(text[0]);
          first_letter[1] = 0;
          if (qrybtv(first_letter, 2, 59)) {
            if (stricmp(county_file->key, text) == 0) {
              gabbtv(&vda->cnty, absbtv(), 2);
              ok = 1;
            } else {
              while (*county_file->key == first_letter[0]) {
                qnpbtv(56);
                if (stricmp(county_file->key, text) == 0) {
                  gabbtv(&vda->cnty, absbtv(), 2);
                  ok = 1;
                  break;
                }
              }
            }
          }
          rstbtv();
          if (!ok) {
            prf("Sorry, m'%s, but there is no county in this "
                "land named %s!\n",
                vda->plr.key3, input);
            prf("The mapmaker insists upon keeping thy fee, "
                "however, for his research.\n");
            outprf(usrnum);
            clrprf();
            usrptr->substt = 110;
            show_hit_enter_prompt();
            return (usrptr->substt);
          }
        } else if (strlen(input) == 2) { /* a map code     */
          text[0] = toupper(input[0]);
          if (input[1] >= '0' && input[1] <= '9') {
            text[1] = input[1];
            text[2] = 0;
            ok = obtbtv(&vda->cnty, text, 0, 5);
          }
          rstbtv();
          if (!ok) {
            prf("Sorry, my %s, but there is no location in this "
                "land such as %s!\n",
                vda->plr.key3, input);
            prf("The mapmaker insists upon keeping thy fee, "
                "however, for his research.\n");
            outprf(usrnum);
            clrprf();
            vda->plr.gold -= 200; /* fee is kept  */
            vda->plr.status_bits |= 0x200;
            save_player_record(&vda->plr);
            usrptr->substt = 110;
            show_hit_enter_prompt();
            return (usrptr->substt);
          }
        }
        /* the county record: kind (0 city, 1 desert, 2 swamp,      */
        /* 3 forest, 4 plain, 5 mountain), knights camped there,     */
        /* key1 the number of its city                              */
        switch (vda->cnty.kind) { /* the kind of county */
          case 0:
            strcpy(text, "city");
            break;
          case 1:
            strcpy(text, "desert");
            break;
          case 2:
            strcpy(text, "swamp");
            break;
          case 3:
            strcpy(text, "forest");
            break;
          case 4:
            strcpy(text, "plain");
            break;
          case 5:
            strcpy(text, "mountain");
            break;
        }
        prfmsg(CNTYINFO, text, vda->cnty.key2, vda->cnty.key0);
        /* the place is now known: bit (letter - 'A') of the long   */
        /* (digit - '0') of map_seen                                 */
        vda->plr.map_seen[vda->cnty.key0[1] - '0'] |=
            1L << (vda->cnty.key0[0] - 'A');
        vda->plr.status_bits |= 0x200;
        outprf(usrnum);
        clrprf();
        if (vda->cnty.knights != 0) { /* knights are there   */
          if (vda->cnty.kind != 0) {
            prf("There are %u knights camped there with no "
                "apparent leader.\n",
                vda->cnty.knights);
          } else {
            prf("There are %u knights standing in defence of the "
                "city,\n",
                vda->cnty.knights);
            load_city_record(vda->cnty.key1);
            prf("Which is owned by %s.\n",
                (strcmp(vda->town.key0, vda->plr.key4) != 0) ? vda->town.key0
                                                             : "Thee");
            /* (sic) the original gives no argument for %d */
            prf("The city's tax coffers contain %d gold "
                "pieces.\n");
          }
        }
        if (strcmp(vda->plr.key1, vda->cnty.key0) == 0 ||
            vda->cnty.kind == 0 && strcmp(vda->town.key0, vda->plr.key1) == 0) {
          prf("There is no charge for information on a fief which "
              "thou presently occupy.\n");
        } else if (vda->plr.status_bits & 1) {
          prf("There is no charge for this information to thee, my "
              "%s.\n",
              vda->plr.key3);
        } else {
          vda->plr.gold -= 200; /* the fee             */
          if (vda->cnty.kind == 0 && strlen(vda->town.key0) != 0 &&
              vda->cnty.knights != 0 &&
              (vda->town.flag_bits & 2)) { /* city flag, bit 2 */
            prf("M'%s, the seditious peasant leaders required "
                "very little persuasion to\n",
                vda->plr.key3);
            prf("spill their guts.  Information on this city "
                "cost thee but 100 Gold Pieces.\n");
            vda->plr.gold += 100; /* 100 comes back */
            vda->plr.status_bits |= 0x200;
          } else {
            prf("Thy purse hast been lightened by 200 Gold "
                "Pieces.\n");
            prf("The mapmaker bids thee to fare well and return "
                "soon.\n");
          }
        }
      }
    done70:
      outprf(usrnum);
      clrprf();
      usrptr->substt = 110;
      show_hit_enter_prompt();
      break;
    case 100:
      /*
      State 100: the entry to the Camelot menu.  The first time in (the
      word knights of the player record, which state 0 cleared, is used
      as the mark "the charges have been announced") the player is told
      what the game costs in credits: the flat rate of the option
      FLATRATE (flat_rate) is charged for the day, with a warning that
      it is not charged twice, and a player without the credits is sent
      away; the rate per minute of the option CRDTRATE (credit_rate) is
      announced when the player's own rate (usrptr->crdrat) is lower.
      When either of the two options asks the player to agree, the
      question "Is this okay (y/N)?" is put and the answer comes back
      into this state with the mark in knights set; any answer but Y
      sends the player away.  Then the new day's work is looked after,
      and a player in Camelot goes on to the menu (110).
      */
      if (vda->plr.knights == 0) {
        if (flat_rate != 0) {
          if (tstcrd(flat_rate)) {
            if (tell_flat_rate) {
              prf("\nYou will be charged %d credits for "
                  "playing Excalibur!\n",
                  flat_rate);
              prf("If you have already been charged for "
                  "playing today, these\n");
              prf("credits will be restored to your "
                  "account.\n");
            }
          } else {
            prf("Sorry, you do not have enough credits "
                "remaining to play Excalibur!\n");
            outprf(usrnum);
            clrprf();
            usrptr->substt = 400;
            btuinj(usrnum, 240);
            break;
          }
        }
        if (usrptr->crdrat < credit_rate && tell_credit_rate) {
          prf("\nYou will be charged %d credits per minute "
              "while playing Excalibur!\n",
              credit_rate);
        }
        if ((flat_rate != 0 && tell_flat_rate != 0) ||
            (usrptr->crdrat < credit_rate && tell_credit_rate)) {
          prf("Is this okay (y/N)?  ");
          outprf(usrnum);
          clrprf();
          vda->plr.knights = 1; /* the question is asked   */
          break;
        }
        vda->plr.knights = 1;
      }
      if ((flat_rate != 0 && tell_flat_rate != 0) ||
          (usrptr->crdrat < credit_rate && tell_credit_rate)) {
        if (cmd_char != 'Y') { /* not agreed: leave       */
          usrptr->substt = 400;
          skip_save = 1;
          btuinj(usrnum, 240);
          break;
        }
        usrptr->crdrat = credit_rate; /* the player's rate       */
        dedcrd(flat_rate, 1);         /* the flat rate           */
      }
      check_new_day_on_logon();
      if (strcmp(vda->plr.key1, "M5") != 0) {
        break; /* not in Camelot          */
      }
      if (game_error) {
        break; /* the game has an error   */
      }
      /* falls into the menu, state 110 */
    case 110:
      camelot_menu_command(); /* the Camelot menu                */
      break;
    case 112:
      show_status_and_pay_wages(0);
      break;
    case 113:
      /*
      State 113: the knights.  H hires knights and S sells knights
      loyal to the player (the King has none to sell).  Any other
      answer goes back to the menu, or to the other menu when the
      player is not in a city of the kingdom.
      */
      switch (cmd_char) {
        case 'H':
          hire_knights();
          break;
        case 'S':
          if (!(vda->plr.status_bits & 1)) { /* not the King          */
            sell_knights();
          } else {
            prf("Thou hast no buyers of knights loyal to thee, "
                "Your Majesty.\n");
            outprf(usrnum);
            clrprf();
            usrptr->substt = (strcmp(vda->plr.key1, "A0") == 0 ||
                              strcmp(vda->plr.key1, "Z9") == 0)
                                 ? 200
                                 : 110;
          }
          break;
        default:
          usrptr->substt = (strcmp(vda->plr.key1, "A0") == 0 ||
                            strcmp(vda->plr.key1, "Z9") == 0)
                               ? 200
                               : 110;
          btuinj(usrnum, 240);
          break;
      }
      break;
    case 114:
      hire_knights();
      break;
    case 115:
      sell_knights();
      break;
    case 120:
      royal_vault_deposit(); /* the V command: the vaults      */
      break;
    case 130:
      usrptr->substt = 131;
      sorceress_potion_shop();
      break;
    case 132:
      usrptr->substt = 133;
      sorceress_potion_shop();
      break;
    case 140:
      beggar_encounter();
      vda->plr.status_bits |= 0x8000; /* the beggar has been met       */
      break;
    case 150:
      road_fork_choice();
      break;
    case 153:
      /*
      State 153: the alley, where a cutpurse offers to seek out a noble
      for the price of the option CUTPRIC (gold pieces).  N backs away;
      Y with too little gold is scolded and sent back.  Otherwise the
      price is taken from the purse (gold) and the name of the noble is
      asked for (state 158).  (sic) An answer that is neither N nor Y
      skips the check for enough gold, so the purse can go below zero.
      */
      if (cmd_char == 'N') {
        prf("\nYou back carefully toward the exit of the alley, "
            "wary of the bandits\n");
        prf("who are annoyed at having been disturbed "
            "unnecessarily.\n");
        outprf(usrnum);
        clrprf();
        if (strcmp(vda->plr.key1, "M5") != 0) {
          usrptr->substt = 200;
        } else {
          usrptr->substt = 110;
        }
        btuinj(usrnum, 240);
        break;
      }
      setmbk(option_msgs);
      need_key = stgopt(CUTPRIC);
      rstmbk();
      fine = atol(need_key); /* the price                      */
      if (cmd_char == 'Y' && fine > vda->plr.gold) {
        scold_penniless_player();
        if (strcmp(vda->plr.key1, "M5") != 0) {
          usrptr->substt = 200;
        } else {
          usrptr->substt = 110;
        }
        btuinj(usrnum, 240);
        break;
      }
      vda->plr.gold -= fine; /* the price is paid              */
      vda->plr.status_bits |= 0x200;
      print_centred_line(
          "Who is this nobleperson thou wouldst have me "
          "seek out?  Tell me their");
      print_centred_line(
          "name as it appears in the Royal Pecking "
          "Order, but do not include");
      print_centred_line(
          "their title, lest I think too much upon the "
          "deed and lose my nerve.");
      prf("\n");
      outprf(usrnum);
      clrprf();
      usrptr->substt = 158;
      break;
    case 154:
      /*
      State 154: how many highwaymen (1 to 15; the number is kept in
      unk_0xFF of the player) are to be hired, at the price of the
      option THUGPRIC each.  Any other number is scolded.  With too
      little gold the player is scolded and the number cleared.  Then
      the name of the victim is asked for (state 156).
      */
      vda->plr.unk_0xFF = atol(typed_word);
      if (vda->plr.unk_0xFF <= 0 || vda->plr.unk_0xFF > 15) {
        scold_jester();
        if (strcmp(vda->plr.key1, "M5") != 0) {
          usrptr->substt = 200;
        } else {
          usrptr->substt = 110;
        }
        btuinj(usrnum, 240);
        break;
      }
      setmbk(option_msgs);
      need_key = stgopt(THUGPRIC);
      rstmbk();
      fine = atol(need_key); /* the price of one highwayman    */
      if (fine * vda->plr.unk_0xFF > vda->plr.gold) {
        scold_penniless_player();
        vda->plr.unk_0xFF = 0;
        if (strcmp(vda->plr.key1, "M5") != 0) {
          usrptr->substt = 200;
        } else {
          usrptr->substt = 110;
        }
        return (usrptr->substt);
      }
      vda->plr.gold -= fine * vda->plr.unk_0xFF;
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLCYAN);
      }
      prf("The biggest, ugliest ruffian counts the money carefully, "
          "then turns to you.\n");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      prf("\"Whom doesest thou wisht done in, me %s?  ", vda->plr.key3);
      prf("Don't give me their title, we SPIT on titles!\", he "
          "snarls.   ");
      outprf(usrnum);
      clrprf();
      usrptr->substt = 156;
      break;
    case 156:
    case 158:
      /*
      States 156 and 158: the name of the victim (a character name, up
      to 37 letters) is read.  Nothing typed backs out; a name that is
      not in the kingdom, or that is the King's (bit 1 of status_bits
      of the loaded record, "Attack the King?"), is refused; a victim
      who already has a contract on them is told so (the message
      HONRTHVS).  Otherwise the contract is written into the victim's
      record (the second one): thugs the number of highwaymen (-1 for
      state 158, the cutpurse), other_party the name of the player who
      hired them, taunt (cleared for now); flag 0x200 of status_bits
      makes the record be saved and the rating recomputed.  Then the
      taunt is asked for (state 159).
      */
      rstrin();
      if (strlen(input) == 0) {
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLCYAN);
        }
        prf("You back carefully toward the exit of the alley, "
            "wary of the bandits who\n");
        prf("are quite annoyed for having been disturbed "
            "unnecessarily.\n");
        if (strcmp(vda->plr.key1, "M5") != 0) {
          usrptr->substt = 200;
        } else {
          usrptr->substt = 110;
        }
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FWHITE);
        }
        btuinj(usrnum, 240);
        break;
      }
      if (strlen(input) > 37) {
        prf("\nName too long.  Enter the name again or X to "
            "abort.\n\n");
        outprf(usrnum);
        clrprf();
        break;
      }
      result = load_other_player(input, 4); /* by the character name */
      if (!result || (vda->plr2.status_bits & 1)) {
        if (!result) {
          prf("M'%s, there is no such person in the kingdom of "
              "Excalibur!\n\n",
              vda->plr.key3);
        } else {
          prf("Attack the %s?  Hath thy wits left thee behind?  "
              "Begone!\n\n",
              vda->plr2.key3);
        }
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLCYAN);
        }
        prf("You back carefully toward the exit of the alley, "
            "wary of the bandits who\n");
        prf("are quite annoyed for having been disturbed "
            "unnecessarily.\n");
        outprf(usrnum);
        clrprf();
        if (strcmp(vda->plr.key1, "M5") != 0) {
          usrptr->substt = 200;
        } else {
          usrptr->substt = 110;
        }
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FWHITE);
        }
        btuinj(usrnum, 240);
        break;
      }
      if (vda->plr2.thugs != 0) { /* already a target        */
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FGREEN);
        }
        prfmsg(HONRTHVS);
        prfmsg(FWHITE);
        outprf(usrnum);
        clrprf();
        if (strcmp(vda->plr.key1, "M5") != 0) {
          usrptr->substt = 200;
        } else {
          usrptr->substt = 110;
        }
        btuinj(usrnum, 240);
        break;
      }
      if (usrptr->substt == 158) {
        vda->plr2.thugs = -1; /* the cutpurse            */
      } else {
        vda->plr2.thugs = vda->plr.unk_0xFF; /* the thugs      */
      }
      strcpy(vda->plr2.other_party, vda->plr.key4); /* who hired them */
      vda->plr2.status_bits |= 0x200;
      vda->plr2.taunt[0] = 0; /* no taunt yet            */
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLBLUE);
      }
      prfmsg(THGTAUNT);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLGREEN);
      }
      outprf(usrnum);
      clrprf();
      usrptr->substt = 159;
      break;
    case 159:
      /*
      State 159: the taunt (up to 75 characters) that the victim is to
      see.  Under 5 characters means silence; a longer one than 75 is
      asked for again; otherwise the taunt (the first word typed, as
      kept in typed_word) goes into the victim's record (taunt) and
      the record is saved.
      */
      rstrin();
      if (strlen(input) < 5) {
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLBLUE);
        }
        prf("\nThe attack shall be carried out in silence, "
            "then.\n\n");
        vda->plr2.status_bits |= 0x200;
        save_player_record(&vda->plr2);
        outprf(usrnum);
        clrprf();
        if (strcmp(vda->plr.key1, "M5") != 0) {
          usrptr->substt = 200;
        } else {
          usrptr->substt = 110;
        }
        btuinj(usrnum, 240);
        break;
      }
      if (strlen(input) > 75) {
        prf("Thy taunt is too lengthy.  Shorten it or forget it!  "
            "I repeat:\n\n");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLBLUE);
        }
        prfmsg(THGTAUNT);
        prfmsg(FLGREEN);
        outprf(usrnum);
        clrprf();
        break;
      }
      prf("This taunt shall be a victory cry as thy opponent is "
          "vanquished!\n\n");
      outprf(usrnum);
      clrprf();
      strcpy(vda->plr2.taunt, typed_word);
      vda->plr2.status_bits |= 0x200;
      save_player_record(&vda->plr2);
      if (strcmp(vda->plr.key1, "M5") != 0) {
        usrptr->substt = 200;
      } else {
        usrptr->substt = 110;
      }
      btuinj(usrnum, 240);
      break;
    case 165:
      /*
      State 165: N goes back to the state kept in the word unk_0x266
      of the volatile area (the word that cases 113, 280 and 284 also
      use); any other answer lists the pecking order of the kingdom
      (list_royal_pecking_order, 2:E81A).
      */
      if (cmd_char == 'N') {
        usrptr->substt = vda->unk_0x266; /* the state kept there  */
        btuinj(usrnum, 240);
      } else {
        list_royal_pecking_order();
      }
      break;
    case 170:
      cmd_char = vda->plr.unk_0xFF; /* the choice, unk_0xFF    */
    case 175:
      /*
      State 175 (state 170 falls into it): the typed letter is the
      word unk_0xFF of the player record.  A digit 1 to 9 or a
      question mark goes on to the tiltyard (tiltyard_joust, 2:91D5);
      anything else goes back to the Camelot menu (110).
      */
      if (strchr("123456789?", cmd_char)) {
        tiltyard_joust();
      } else {
        usrptr->substt = 110;
        btuinj(usrnum, 240);
      }
      break;
    case 200:
      show_questing_menu();
      break;
    case 250:
      questing_menu_command();
      break;
    case 260:
      /*
      State 260: the player is asked which way to move.  Unless bit 2
      of the word status_bits of the player record is set (no compass
      shown), the compass screen (COMPASS) comes first.  The answer is
      taken in state 262/265 (move_on_the_map).
      */
      if (!(vda->plr.status_bits & 2)) {
        prf("\n");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLGREEN);
        }
        prfmsg(COMPASS);
        outprf(usrnum);
        clrprf();
      }
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLBLUE);
      }
      prf("Direction? (+ to remain)  ");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
      outprf(usrnum);
      clrprf();
      usrptr->substt = 262;
      break;
    case 262:
      /*
      State 262: the direction is answered.  Nothing is done here: the
      original has an empty switch on the typed letter (its cases are
      gone), whose end flows into state 265, where move_on_the_map
      reads the direction.  The empty switch is kept because it gives
      the jump to the next instruction that the original's code has.
      */
      switch (cmd_char) {
        default:
          break;
      }
    case 265:
      move_on_the_map();
      break;
    case 270:
      meet_named_player();
      break;
    case 275:
      /*
      State 275: the answer Y to a decree that costs 100 knights "in
      the interest of crime prevention".  The knights are the count in
      knights of the player record; with fewer than 100 the player is
      told so and stays.  Otherwise 100 are taken and the knights word
      of the county record of the place (the knights there) is set to
      -1.  Any other answer just goes on.  Either way the player ends
      in state 200.
      */
      clrprf();
      if (cmd_char == 'Y') {
        if (vda->plr.knights < 100) {
          prf("Thou hast insufficient knights for thy decree!\n");
          outprf(usrnum);
          clrprf();
          break;
        }
        vda->plr.knights -= 100;
        vda->cnty.knights = -1;
        prf("\nThy vassals thank thee for thy gallant sacrifices in "
            "the interest of crime\n");
        prf("prevention.  Thou hast %u knights remaining with thee.\n",
            vda->plr.knights);
      }
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
      outprf(usrnum);
      clrprf();
      usrptr->substt = 200;
      btuinj(usrnum, 240);
      break;
    case 280:
      /*
      State 280: a city battle.  The knights ask the player how many
      of them are to attack when the typed number is 0 and the member
      unk_0x266 of the volatile area is not set; otherwise a round of
      the battle is fought.  Original defect kept (sic): the test is
      on the ADDRESS of that member, not on its value, so the second
      condition is always false and the knights are never asked here.
      */
      if (!atoi(typed_word) && !&vda->unk_0x266) {
        prf("Thy knights murmur disbelievingly, and one of thy "
            "bravest approachest\n");
        prf("thee saying \"My %s, we demand the honour of battle.  "
            "Select\n",
            vda->plr.key3);
        prf("a number of us to attack thine enemy!\"\n");
        outprf(usrnum);
        clrprf();
        ask_knights_to_risk();
      } else {
        resolve_city_battle_round();
      }
      break;
    case 284:
      /*
      State 284: the answer to "run or fight".  R (run) before a
      knight is lost is scolded and turned into F (sic: the test is on
      the ADDRESS of the member unk_0x266, so this never happens).  F
      has the knights asked how many will fight.  R loses a random
      share of a quarter of the knights (twice that when the message
      record is addressed to the King), counts them into the word
      unk_0x266, tells the player (RETREAT), mails the defender when
      the place is a plain county, and puts a line in the news file
      when the defender is the King or more than 100 knights were lost
      on both sides (unk_0x264 plus unk_0x266).
      */
      if (cmd_char == 'R' && !&vda->unk_0x266) {
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("What?  Hast not lost a knight and wouldst run away?  "
            "For SHAME!\n");
        prf("Thy knights pretend not to hear thee, and prepare for "
            "battle.");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLWHITE);
        }
        outprf(usrnum);
        clrprf();
        cmd_char = 'F';
      }
      switch (cmd_char) {
        case 'R':
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(ACLRSCR);
          }
          prfmsg(ROUNDUP);
          /* a random share of a quarter is lost */
          result = rand() * (long)((vda->plr.knights + 1) / 4) / 32768L;
          if (!strcmp(vda->msg.key0, king_rec.key4)) {
            /* twice that when addressed to the King */
            result *= 2;
          }
          vda->plr.knights -= result;
          vda->plr.status_bits |= 0x200;
          /* the knights lost are counted into unk_0x266 */
          vda->unk_0x266 += result;
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FLCYAN);
          }
          prfmsg(RETREAT, result);
          outprf(usrnum);
          clrprf();
          if (vda->cnty.kind == 0) {
            sprintf(vda->msg.body, "Your Grace, %s at %s hast been attacked!\n",
                    vda->cnty.key2, vda->plr.key1);
            sprintf(text,
                    "%u of thy knights were slain!  Thine own "
                    "knights slew\n",
                    vda->unk_0x264);
            strcat(vda->msg.body, text);
            sprintf(text,
                    "%d of the vile enemy, and the scurvy "
                    "coward ran away!\n",
                    vda->unk_0x266);
            strcat(vda->msg.body, text);
            sprintf(text, "It was %s %s!\n", vda->plr.key3, vda->plr.key4);
            strcat(vda->msg.body, text);
            /* the defender is mailed */
            store_mail_message();
          }
          if (!strcmp(vda->msg.key0, king_rec.key4)) {
            item.key0 = time(NULL);
            sprintf(item.line,
                    "%s %s's knights waged war upon "
                    "the %s.\nThe %s lost %u knights, the %s lost "
                    "%u.",
                    vda->plr.key3, vda->plr.key4, king_rec.key3, king_rec.key3,
                    vda->unk_0x264, vda->plr.key3, vda->unk_0x266);
            setbtv(news_file);
            attempts = 0;
            do {
              ok = dinsbtv(&item);
              item.key0++;
              attempts++;
            } while (!ok && attempts < 10);
            rstbtv();
          } else if (vda->unk_0x264 + vda->unk_0x266 > 100) {
            /* more than 100 knights lost on both sides: a news line */
            item.key0 = time(NULL);
            sprintf(item.line,
                    "There was a terrible battle at "
                    "%s. %s %s lost\n%u knights, and %s %s lost %u.",
                    vda->plr.key1, vda->plr.key3, vda->plr.key4, vda->unk_0x266,
                    vda->plr2.key3, vda->plr2.key4, vda->unk_0x264);
            setbtv(news_file);
            /* (sic) the count of tries is not set to 0 here: it */
            /* holds what the earlier code left in it            */
            do {
              ok = dinsbtv(&item);
              item.key0++;
              attempts++;
            } while (!ok && attempts < 10);
            rstbtv();
          }
          usrptr->substt = 200;
          show_hit_enter_prompt();
          break;
        case 'F':
          print_centred_line("Thy knights rally, eager for battle!");
          ask_knights_to_risk();
          break;
        default:
          prf("Unacceptable response, try again.\n");
          outprf(usrnum);
          clrprf();
          show_run_or_fight_prompt();
          break;
      }
      break;
    case 285:
      ask_kill_or_spare();
      break;
    case 286:
    case 287:
    case 288:
      post_city_guards();
      break;
    case 290:
      /*
      State 290: the player is answering where to send a scout.  The
      first two letters typed are kept in the typed-text field of the
      player record (typed_text) in capitals; only a compass direction
      (N, NW, NE, W, E, SW, SE, S) or + is taken, anything else gets
      the prompt again.
      */
      ok = 0;
      strncpy(vda->plr.typed_text, typed_word, 2);
      vda->plr.typed_text[2] = 0;
      strupr(vda->plr.typed_text);
      if (!strcmp(vda->plr.typed_text, "N") ||
          !strcmp(vda->plr.typed_text, "NW") ||
          !strcmp(vda->plr.typed_text, "NE") ||
          !strcmp(vda->plr.typed_text, "W") ||
          !strcmp(vda->plr.typed_text, "E") ||
          !strcmp(vda->plr.typed_text, "SW") ||
          !strcmp(vda->plr.typed_text, "SE") ||
          !strcmp(vda->plr.typed_text, "S") ||
          !strcmp(vda->plr.typed_text, "+")) {
        ok = 1;
      }
      if (!ok) {
        if (!(vda->plr.status_bits & 2)) {
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FLYELLOW);
          }
          prfmsg(COMPASS);
        }
        prf("Direction? (+ to quit)  ");
        outprf(usrnum);
        clrprf();
      } else {
        send_out_scout();
      }
      break;
    case 300:
      /*
      State 300: the help screen of one command of the Questing menu
      (the same pattern as state 10).  The letter typed picks the text
      (a ? the expert help, an X none), an unknown letter is said to
      be unknown; then the player is sent back to the Questing menu
      (state 200).
      */
      if (uacoff(usrnum)->ansifl & 1) { /* ANSI: clear the screen     */
        prfmsg(ACLRSCR);
      } else {
        prf("\n\n\n\n\n\n\n\n");
      }
      outprf(usrnum);
      clrprf();
      switch (cmd_char) { /* the command letter typed        */
        case '+':
          prfmsg(POSTHELP);
          break;
        case 'G':
          prfmsg(GUARHELP);
          break;
        case 'E':
          prfmsg(ENTEHELP);
          break;
        case 'K':
          prfmsg(KILLHELP);
          break;
        case 'S':
          prfmsg(SCOUHELP);
          break;
        case 'P':
          prfmsg(POTIHELP);
          break;
        case 'O':
          prfmsg(OPENHELP);
          break;
        case 'F':
          prfmsg(FLINHELP);
          break;
        case 'C':
          prfmsg(CAPTHELP);
          break;
        case 'D':
          prfmsg(DISPHELP);
          break;
        case 'M':
          prfmsg(MAPHELP);
          break;
        case 'T':
          prfmsg(TRAVHELP);
          break;
        case 'B':
          prfmsg(BLACHELP);
          break;
        case 'A':
          prfmsg(ASKHELP);
          break;
        case '?':
          prfmsg(XPRTHELP);
          break;
        case 'X': /* X: no help, back to the menu    */
          btuinj(usrnum, 240);
          break;
        default:
          prf("\n\n   I crave pardon, m'%s, but I know nothing of such a "
              "selection as %c",
              vda->plr.key3, cmd_char);
      }
      if (cmd_char != 'X') {
        prf("\n\nPress <Enter> to return to the Questing menu...  ");
        outprf(usrnum);
        clrprf();
      }
      usrptr->substt = 200;
      break;
    case 310:
      /*
      State 310: the King has been asked to pardon the court cases of
      their predecessor.  K keeps the cases (the book is left alone);
      anything else pardons them: every case that is not yet closed
      (key 3 not 8) gets the date and a news line saying who granted the
      pardon, and is closed (key 3 = 8).  Then the second question is
      asked (state 312).
      */
      if (cmd_char == 'K') {
        prf("\nAs you wish, my %s.  The court cases remain on the "
            "books.\n",
            king_rec.key3);
      } else {
        prf("Thou hast won the hearts of the criminal element "
            "throughout the kingdom.\n");
        outprf(usrnum);
        clrprf();
        setbtv(book_file); /* the court book                 */
        for (ok = obtbtv(&c, NULL, 1, 12); ok; ok = obtbtv(&c, c.key1, 1, 8)) {
          if (c.key3 != 8) {
            /* the date     */
            strcpy(c.key2, vda->plr.last_played);
            sprintf(text, "A pardon was granted by %s %s.\n", king_rec.key3,
                    king_rec.key4);
            strcpy(c.verdict, text);
            c.key3 = 8; /* the case is closed         */
            updbtv(&c);
          }
        }
        rstbtv();
      }
      prf("\nWilt thou pardon the sentences handed out by the "
          "predecessor? (Y/n)\n");
      outprf(usrnum);
      clrprf();
      usrptr->substt = 312;
      break;
    case 312:
      /*
      State 312: the second question, whether the sentences of the
      predecessor (the penalties) are pardoned too.  N leaves them;
      anything else deletes every record of the penalty file.  Then
      back to the Camelot menu (state 110).
      */
      if (cmd_char == 'N') {
        prf("\nVery well.  The sentences remain until the debts to "
            "society have been paid.\n");
      } else {
        prf("The convicted parties bless thee, Your Grace, for their "
            "pardons.\n");
        outprf(usrnum);
        clrprf();
        setbtv(penalty_file); /* the penalty file               */
        do {
          ok = obtbtv(&pen, NULL, 0, 12);
          if (ok) {
            delbtv();
          }
        } while (ok);
        rstbtv();
      }
      usrptr->substt = 110;
      break;
    case 320:
      /*
      State 320: the answer in the Questing menu's shops and roads: H
      the fork in the road, K the Knight Shoppe, P the sorceress's
      potion shop, R back to the menu, ? switches the "no compass"
      bit (bit 2 of status_bits) and shows the black market.
      */
      switch (cmd_char) {
        case 'H':
          road_fork_choice();
          break;
        case 'K':
          show_knight_shoppe();
          break;
        case 'P':
          sorceress_potion_shop();
          break;
        case 'R':
          usrptr->substt = 200;
          break;
        case '?':
          vda->plr.status_bits ^= 2;
          show_black_market_menu();
          break;
      }
      break;
    case 340:
      /*
      State 340: the warlock's offer.  Y goes on to the riddles;
      anything else sends the player back to the place they stand in
      (status_bits gets 0x40 and 0x200).
      */
      if (cmd_char != 'Y') {
        prf("Thou art whisked away from the caverns and find thyself "
            "back at %s\n",
            vda->plr.key1);
        outprf(usrnum);
        clrprf();
        vda->plr.status_bits |= 0x40;
        vda->plr.status_bits |= 0x200;
        usrptr->substt = 200;
      } else {
        warlock_riddle_encounter();
      }
      break;
    case 342:
      /*
      State 342: the answer to the warlock's test is compared with the
      answer typed (typed_word).  A wrong one costs the charms against
      cutpurses and highwaymen (bits 0x20 and 0x10 of status_bits) and
      all the potions, and the player is sent back to the place they
      stand in; a right one goes on to the riddles.
      */
      if (stricmp(typed_word, vda->plr.typed_text) != 0) {
        prf("\"Thou hast FAILED the TEST!\" booms the warlock's "
            "voice.\n");
        if (vda->plr.status_bits & 0x20) {
          prf("Thy charm against cutpurses is forfeit!\n");
        }
        if (vda->plr.status_bits & 0x10) {
          prf("Thy charm against highwaymen is forfeit!\n");
        }
        if (vda->plr.potions != 0) {
          if (vda->plr.potions > 1) {
            prf("Thy %d potions hath been confiscated!\n", vda->plr.potions);
          } else {
            prf("Thine only potion hast been confiscated!\n");
          }
        }
        prf("Thou art whisked away from the caverns and find thyself "
            "back at %s\n",
            vda->plr.key1);
        outprf(usrnum);
        clrprf();
        vda->plr.potions = 0;
        usrptr->substt = 200;
        vda->plr.status_bits &= 0xffcf;
        vda->plr.status_bits |= 0x200;
      } else {
        warlock_riddle_encounter();
      }
      break;
    case 343:
      prf("For successfully answering the questions, the warlock pulls "
          "an amulet\n");
      prf("from the folds of his robe and tosses it carelessly to "
          "you.\n");
      outprf(usrnum);
      clrprf();
      warlock_riddle_encounter();
      break;
    case 346:
      warlock_riddle_encounter();
      break;
    case 347:
      /*
      State 347: a step in the warlock's maze.  The maze is the four
      letters of a path (U, D, L, R) kept in the typed-text field of
      the player record (typed_text); unk_0xFF is how many steps are
      right so far and unk_0x103 how many moves have been used (10 are
      allowed).  Anything but U, D, L or R is refused.
      */
      if (!strchr("UDLR", cmd_char)) {
        prfmsg(MAZBADMV);
        outprf(usrnum);
        clrprf();
        break;
      }
      if (vda->plr.typed_text[vda->plr.unk_0xFF] != cmd_char) {
        /* a wrong step: a move is used up */
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLGREEN);
        }
        vda->plr.unk_0x103++;
        prfmsg(MAZWRONG, 10 - vda->plr.unk_0x103, 4 - vda->plr.unk_0xFF);
        if (vda->plr.unk_0x103 == 10) {
          /* all ten moves used: lost in the maze */
          prfmsg(MAZLOST);
          usrptr->substt = 200;
          btuinj(usrnum, 240);
          outprf(usrnum);
          clrprf();
          break;
        }
        outprf(usrnum);
        clrprf();
        break;
      } else {
        /* the right step */
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        vda->plr.unk_0x103++;
        vda->plr.unk_0xFF++;
        if (vda->plr.unk_0xFF < 4) {
          prfmsg(MAZEGOOD, 10 - vda->plr.unk_0x103, 4 - vda->plr.unk_0xFF);
          if (vda->plr.unk_0x103 == 10) {
            prfmsg(MAZLOST);
            usrptr->substt = 200;
            btuinj(usrnum, 240);
            outprf(usrnum);
            clrprf();
            break;
          }
        } else {
          /* all four steps right: out of the maze */
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FLCYAN);
          }
          prfmsg(MAZEOUT);
          vda->plr.typed_text[0] = 0;
          vda->plr.unk_0xFF = 0;
          vda->plr.unk_0x103 = 0;
          usrptr->substt = 200;
          outprf(usrnum);
          clrprf();
          break;
        }
      }
      outprf(usrnum);
      clrprf();
      break;
    case 350:
      /*
      State 350: the number of knights to take along on a trip by
      potion, as typed, goes into the word unk_0xFF of the player
      record; the trip itself is travel_by_potion.
      */
      vda->plr.unk_0xFF = atoi(typed_word);
      travel_by_potion();
      break;
    case 360:
      /*
      State 360: the place to travel to by potion, typed as a letter
      and a digit (A0-Z9).  XX goes back to the menu without leaving;
      a good place goes on to travel_by_potion (the typed place is in
      the typed_text field); anything else is asked again.
      */
      for (result = 0; result < 2; result++) {
        vda->plr.typed_text[result] = toupper(typed_word[result]);
      }
      vda->plr.typed_text[2] = 0;
      strupr(vda->plr.typed_text);
      if (!strcmp(vda->plr.typed_text, "XX")) {
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("\nThe potions are returned to your packs.\n");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FWHITE);
          outprf(usrnum);
          clrprf();
          usrptr->substt = 200;
          break;
        } else {
          outprf(usrnum);
          clrprf();
          usrptr->substt = 200;
          break;
        }
      }
      if (vda->plr.typed_text[0] >= 'A' && vda->plr.typed_text[0] <= 'Z' &&
          vda->plr.typed_text[1] >= '0' && vda->plr.typed_text[1] <= '9') {
        travel_by_potion();
        break;
      }
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(XCLBLINK);
        prfmsg(FLYELLOW);
      }
      prf("\n   Invalid location, please try again.\n\n");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(XCLNORM);
        prfmsg(FLBLUE);
      }
      print_centred_line("Where dost thou wish to go?");
      print_centred_line("Enter coordinate, A0-Z9");
      print_centred_line("(XX for menu, M5 for Camelot)");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
        outprf(usrnum);
        clrprf();
        break;
      } else {
        outprf(usrnum);
        clrprf();
        break;
      }
      break;
    case 370:
      /*
      State 370: the last question of a trip by potion, asked after the
      place was chosen: Y to go, N to stay (the trip is dropped), Q to
      go back to the menu.  Going uses up the potions (the knights
      taken along, unk_0xFF, plus one); the knights not taken (knights
      less unk_0xFF) stay as the defenders of the county the player was
      in (knights of the county record).  If the gold carried (the long
      gold, divided by 100) is more than a dice roll of 5 to 30, the
      potions go BAD: the party lands at a random place A0-Z9 and some
      knights are lost on the way (a county there gets them as
      defenders).  Then the arrival is handled by arrive_at_map_place.
      */
      switch (cmd_char) {
        case 'Y':
          if (vda->plr.unk_0xFF < vda->plr.knights) {
            /* fewer knights taken than the player has: the rest */
            /* stay as defenders of the county the player is in  */
            find_county_by_code(vda->plr.key1);
            vda->cnty.knights += vda->plr.knights - vda->plr.unk_0xFF;
            save_county_record(vda->plr.key1);
          }
          vda->plr.potions -= vda->plr.unk_0xFF + 1;
          vda->plr.status_bits |= 0x200;
          vda->plr.knights = vda->plr.unk_0xFF;
          result = rand() * 26L / 32768L + 5;
          number = vda->plr.gold / 100;
          if (result < number) {
            /* the potions went bad: a random place, A0-Z9 */
            result = rand() * 26L / 32768L + 'A';
            number = rand() * 10L / 32768L + '0';
            place_code[0] = result;
            place_code[1] = number;
            place_code[2] = 0;
            if (vda->plr.knights != 0) {
              sprintf(text, "My %s, the potions hath gone BAD!", vda->plr.key3);
            } else {
              sprintf(text, "My %s, the potion hast gone BAD!", vda->plr.key3);
            }
            print_centred_line(text);
            sprintf(text, "Thou hast arrived at %s", place_code);
            print_centred_line(text);
            cmd_char = rand() * 8L / 32768L + 3;
            result = vda->plr.knights / cmd_char;
            find_county_by_code(vda->plr.typed_text);
            if (vda->cnty.kind && vda->cnty.knights == -1) {
            }
            vda->cnty.knights += result;
            save_county_record(vda->plr.typed_text);
            if (result != 0) {
              vda->plr.knights -= result;
              vda->plr.status_bits |= 0x200;
              sprintf(text,
                      "%u of thy knights went where they "
                      "should have",
                      result);
              print_centred_line(text);
              sprintf(text, "and only %u came with thee!", vda->plr.knights);
              print_centred_line(text);
            }
            if (uacoff(usrnum)->ansifl & 1) {
              prfmsg(FWHITE);
            }
            strcpy(vda->plr.typed_text, place_code);
          }
          strcpy(vda->plr.key1, vda->plr.typed_text);
          arrive_at_map_place(0);
          vda->plr.status_bits |= 0x200;
          if (usrptr->substt != 270 && usrptr->substt != 265) {
            usrptr->substt = 200;
          }
          if (!strcmp(vda->plr.key1, "M5")) {
            break;
          } else {
            prfmsg(HITENTER);
            outprf(usrnum);
            clrprf();
          }
          break;
        case 'N':
          usrptr->substt = 200;
          travel_by_potion();
          break;
        case 'Q':
          usrptr->substt = 200;
          break;
        default:
          prf("\n     Sorry, I did not understand that.  Please enter "
              "Y, N, or Q.\n\n");
          outprf(usrnum);
          clrprf();
          break;
      }
      break;
    case 400:
      /*
      State 400: leave the game.  The message ENDMSG (46) is kept in
      msg_to_show and said to the player; unless the flag skip_save is
      set (the exit was asked for from the Camelot menu entry, or the
      game had an error) the player's record is first cleaned up (flag
      word status_bits: the low twelve bits kept, bit 0x200 set) and
      saved.  Then the shared files are refreshed (cncall), the state
      goes to 0 and the routine returns at once, not through the
      common end of the switch.
      */
      msg_to_show = ENDMSG;
      if (skip_save == 0) {
        vda->plr.status_bits &= 0xfff;
        vda->plr.status_bits |= 0x200;
        save_player_record(&vda->plr);
      }
      prfmsg(msg_to_show);
      outprf(usrnum);
      clrprf();
      cncall();
      usrptr->substt = 0;
      return (usrptr->substt);
    case 500:
      /*
      State 500: write a letter in the Royal Mailroom (the player was
      told "your message may be up to 400 characters" and pressed
      Enter).  The editor is started for 400 characters (a buffer of
      401) in the text of the message record (vda->msg.body); it
      calls finish_mail_message (2:679E) when the player is done.
      */
      result = 401; /* room for 400 characters         */
      number = 0;
      vda->msg.body[0] = 0;
      bgnedt(result, vda->msg.body, number, NULL, finish_mail_message, 8);
      break;
    case 510:
      /*
      State 510: choose the addressee of a letter, by the number in the
      list or by name.  The list walks the players' file by key 4 (the
      character name), LISTSIZE names a page (a number from 5 to 30,
      from the option of that name); the word unk_0xFF of the second
      record keeps the number the list has reached.  An entry of under
      four characters is X (leave: back to the menu the player came
      from), a number of the list (the player chosen) or anything else
      that is not a negative number or past the end of the list (N, or
      just Enter), which shows the next page.  A longer entry is the
      name of the player.  The addressee is read into the second player
      record and the writing of the letter goes on in state 520.
      */
      rstrin();
      if (strlen(input) < 4) {
        if (toupper(input[0]) == 'X') {
          if (strcmp(vda->plr.key1, "M5") != 0) {
            usrptr->substt = 200;
          } else {
            usrptr->substt = 110;
          }
          vda->plr2.unk_0xFF = 0;
          btuinj(usrnum, 240);
          break;
        }
        result = atoi(input);
        if (result > 0 && vda->plr2.unk_0xFF >= result) {
          /* a number of the list: walk to that entry */
          setbtv(player_file);
          qrybtv(NULL, 4, 62);
          for (number = 1; number < result; number++) {
            ok = qnpbtv(56);
          }
          if (ok) {
            gabbtv(&vda->plr2, absbtv(), 4);
          }
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FLYELLOW);
          }
          sprintf(text, "Sending a Dispatch to %s %s.", vda->plr2.key3,
                  vda->plr2.key4);
          print_centred_line(text);
          usrptr->substt = 520;
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FLGREEN);
          }
          btuinj(usrnum, 240);
          rstbtv();
          break;
        }
        if (result < 0 || vda->plr2.unk_0xFF < result) {
          prf("Invalid input, try again.   ");
          outprf(usrnum);
          clrprf();
          break;
        }
        /* the next page of the list */
        setbtv(player_file);
        if (strlen(vda->plr2.key4) == 0) {
          ok = qrybtv(NULL, 4, 62);
        } else {
          ok = qrybtv(vda->plr2.key4, 4, 55);
          if (ok) {
            ok = qnpbtv(56);
          }
        }
        number = numopt(LISTSIZE, 5, 30);
        if (strlen(vda->plr2.key4) == 0) {
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(ACLRSCR);
          } else {
            prf("\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n");
          }
          outprf(usrnum);
          clrprf();
        }
        result = vda->plr2.unk_0xFF;
        for (from_purse = 1; ok && from_purse % number;
             from_purse = result - 1) {
          gabbtv(&vda->plr2, absbtv(), 4);
          if (strcmp(vda->plr.key4, vda->plr2.key4) != 0) {
            prf("  %d  %s\n", result++, vda->plr2.key4);
          } else {
            prf("  %d  %s\n", result++, "Thine own self");
          }
          outprf(usrnum);
          clrprf();
          ok = qnpbtv(56);
        }
        rstbtv();
        vda->plr2.unk_0xFF = result;
        prf("\nSelect addressee by entering the number or the name "
            "(without title).\n");
        if (ok) {
          prf("Type N <Enter> for the next list, or X <Enter> to "
              "exit.  ");
        } else {
          prf("Type X <Enter> to exit.  ");
        }
        outprf(usrnum);
        clrprf();
      } else {
        if (strlen(input) > 37) {
          prf("\nName too long.  Enter the name again or X to "
              "abort.\n\n");
          outprf(usrnum);
          clrprf();
          break;
        }
        setbtv(player_file);
        ok = qrybtv(input, 4, 55);
        if (ok) {
          gabbtv(&vda->plr2, absbtv(), 4);
          usrptr->substt = 520;
        } else {
          prf("There is no such person in the kingdom!  Begone "
              "from the Royal Mailroom!\n\n");
          outprf(usrnum);
          clrprf();
          vda->plr2.unk_0xFF = 0;
          if (strcmp(vda->plr.key1, "M5") != 0) {
            usrptr->substt = 200;
          } else {
            usrptr->substt = 110;
          }
        }
        rstbtv();
        btuinj(usrnum, 240);
      }
      break;
    case 520:
      /*
      State 520: the addressee is chosen.  The text typed (a number)
      is kept in the word unk_0xFF of the player record and the mail
      prompt is shown (prompt_for_mail_message, 2:A6F5).
      */
      vda->plr.unk_0xFF = atoi(typed_word);
      prompt_for_mail_message();
      break;
    case 550:
    case 560:
      read_mail();
      break;
    case 600:
      /*
      State 600: the duel on the plains (plains_duel_for_stakes,
      3:2FA7) asks for the weapons: the list ARMS and the question
      CHOOSE.  The answer is read in state 610.
      */
      prfmsg(ARMS);
      prfmsg(CHOOSE);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      outprf(usrnum);
      clrprf();
      usrptr->substt = 610;
      break;
    case 610:
      /*
      State 610: the answer to the weapons list.  X withdraws (back
      to state 200, the other menu); 1, 2 and 3 go on with the duel
      (the duel routine reads the answer).  Original defect kept
      (sic): a wrong answer prints the character code with %s, the
      word cmd_char is passed where a text is wanted.
      */
      if (cmd_char == 'X') {
        usrptr->substt = 200;
        prf("You skulk away, leaving your opponent rocking with "
            "laughter.\n\n");
        outprf(usrnum);
        clrprf();
        btuinj(usrnum, 240);
        break;
      }
      if (cmd_char < '1' || cmd_char > '3') {
        prf("\n%s is not a valid selection, prithee try again.\n\n", cmd_char);
        prfmsg(CHOOSE);
        outprf(usrnum);
        clrprf();
        break;
      }
      plains_duel_for_stakes();
      break;
    case 620:
      /*
      State 620: the answer to the stakes offered by the opponent (the
      duel routine asks, with OKTERMS, whether the terms please the
      player).  The worth of a side is its count in potions (a potion,
      25 gold) times 25 plus its gold.  When the worth of the second
      record is at least the player's own, or the answer is Y, the
      duel routine goes on.  An opponent with neither gold nor potions
      leaves the player where they are.  Otherwise the player is called a
      greedy knave and dismissed to state 200.
      */
      if (vda->plr2.potions * 25 + vda->plr2.gold >=
          vda->plr.potions * 25 + vda->plr.gold) {
        plains_duel_for_stakes();
        break;
      }
      if (cmd_char == 'Y') {
        plains_duel_for_stakes();
        break;
      }
      if (vda->plr2.gold == 0 && vda->plr2.potions == 0) {
        break;
      } else {
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("\"'Tis as I suspected, thou art a greedy knave without "
            "honor!\"\n");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLCYAN);
        }
        prf("saith thy adversary, dismissing you.\n");
        outprf(usrnum);
        clrprf();
        usrptr->substt = 200;
        btuinj(usrnum, 240);
        break;
      }
      break;
    case 630:
      /*
      State 630: the answer to the choice of the duel's kind.  J
      (joust) and H (hand-to-hand) go on with the duel routine, X
      withdraws to state 200 and anything else is asked again.
      */
      if (cmd_char != 'J' && cmd_char != 'H') {
        if (cmd_char == 'X') {
          usrptr->substt = 200;
        } else {
          prf("Invalid selection, m'%s.  Choose J for joust, H for "
              "hand-to-hand combat,\n",
              vda->plr.key3);
          prf("or X if you wish to withdraw in disgrace.  Enter thy "
              "selection:   ");
          outprf(usrnum);
          clrprf();
        }
      } else {
        plains_duel_for_stakes();
      }
      break;
    case 640:
      plains_duel_for_stakes(); /* the duel goes on (3:2FA7)       */
      break;
    default:
      if (strcmp(vda->plr.key1, "M5") != 0) {
        usrptr->substt = 200; /* not in Camelot: the other menu   */
      } else {
        usrptr->substt = 110; /* the Camelot menu                 */
      }
      btuinj(usrnum, 240); /* cycle: the new state's prompt    */
  }
  if (strcmp(vda->plr.key0, king_rec.key0) == 0) {
    king_rec = vda->plr; /* keep the shared copy current     */
  }
  return (usrptr->substt);
}

/*
Compiler options from here to the end of the file.  Dead-code elimination
(-Ob) and the global register allocation (-Oe) are switched off from the
first function after the input routine (2:02ED) on.  Borland C++ gives
both up silently for the rest of a file once a function is as large as the
input routine, so the original was compiled this way; the line states it
and changes no byte of the build.
*/
#pragma option -O-e -O-b

/*
Finish the mail the player has just written (or cancel it).  Called by the
input routine when the message input (state 500) ends.  With the cancel
flag clear, the carriage returns of the text are turned into line feeds,
the message record is filled in (recipient, date, the sender's title and
name, the text), and the routine at 3:71E0 stores it; the player is told
the letter is sent, unless the mail counter of the player's record
(unk_0xFF) says it was an answer (9).  Cancelled, the player is told the
mailing is cancelled.  Either way the player is asked to press Enter, the
mail counter is cleared, and the state goes back to the Camelot menu
(110), or to the other menu (200) when the player is not in Camelot (M5).
*/
#ifdef GCWINNT
STATIC VOID xclibur_status(VOID) {
  (VOID)xclibur_input();
}

STATIC SHORT finish_mail_message(SHORT cancel) {
#else
STATIC int finish_mail_message(int cancel) {
#endif
  char* p; /* walks the text of the message         */

  usrptr->state = module_num;
  setmbk(game_msgs);
  if (!cancel) {
    for (p = vda->msg.body; *p; p++) {
      if (*p == '\r') {
        *p = '\n'; /* the editor ends lines with CR       */
      }
    }
    strcpy(vda->msg.key0, vda->plr2.key4);            /* recipient           */
    strcpy(vda->msg.sent_date, vda->plr.last_played); /* the date      */
    strcpy(vda->msg.title, vda->plr.key3);            /* sender's title */
    strcpy(vda->msg.key1, vda->plr.key4);             /* sender's name */
    store_mail_message(); /* store the message record            */
    if (vda->plr.unk_0xFF != 9) {
      prf("\nThy message hast been sent, m'%s.\n\n", vda->plr.key3);
    }
    vda->plr.unk_0xFF = 0;
  } else {
    prf("\nAs thou hast requested, thy mailing hast been "
        "cancelled.\n\n");
  }
  prf("    Press <Enter> to continue...");
  outprf(usrnum);
  clrprf();
  vda->plr.unk_0xFF = 0;
  if (strcmp(vda->plr.key1, "M5") != 0) {
    usrptr->substt = 200; /* not in Camelot: the other menu      */
  } else {
    usrptr->substt = 110; /* in Camelot: its menu                */
  }
  return (1);
}

/*
Build the prompt of the Questing menu (the menu of the map outside the
Camelot menu) and the string of the letters that are accepted at it. The
prompt always offers M, X, D, A and O; the other choices are added by where
the player is and what the player is: E in Camelot (M5), then, while the
word moves_used (a limit of 30 for the King, 20 for everyone else) has not
been reached, T and, for a player who is not the King, P (when there is a
count in potions), S (when there is a count in knights) and K (in a county
whose knights word is -100 and below 19); B in the two end counties (A0 and
Z9) when that word is not negative; F in a county of kind 4 when a name is
set; in a county of kind 0, G where the city bears the player's name (or
for the King in Camelot) and C otherwise; in a county of kind 3 or 5, + for
a King with more than 99 of the knights count; W at the secret place named
by the text at 5:01A4; and ? always. With the show flag set the prompt is
printed.
*/
STATIC void build_questing_prompt(
    int show,      /* 1: print the prompt as well           */
    char* choices) /* receives the accepted letters         */
{
  int limit;       /* highest moves_used that may do T       */
  char prompt[50]; /* the prompt text                       */

  if (vda->plr.status_bits & 1) {
    limit = 30; /* the King's limit                      */
  } else {
    limit = 20;
  }
  strcpy(prompt, "Enter Choice : M,X,D,A,O,"); /* the fixed choices   */
  strcpy(choices, "MXDAO");
  if (!strcmp(vda->plr.key1, "M5")) {
    strcat(prompt, "E,");
    strcat(choices, "E");
  }
  if (vda->plr.moves_used < limit) { /* choices below the limit   */
    strcat(prompt, "T,");
    strcat(choices, "T");
    if (!(vda->plr.status_bits & 1) && vda->plr.potions) {
      strcat(prompt, "P,");
      strcat(choices, "P");
    }
    if (vda->plr.knights) {
      strcat(prompt, "S,");
      strcat(choices, "S");
    }
    if (!(vda->plr.status_bits & 1) && vda->cnty.knights == -100 &&
        vda->plr.moves_used < 19) {
      strcat(prompt, "K,");
      strcat(choices, "K");
    }
  }
  /* B: in the two end counties, when the county word is not negative    */
  if (!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) {
    if (vda->cnty.knights > -1) {
      strcat(prompt, "B,");
      strcat(choices, "B");
    }
  }
  if (vda->cnty.kind == 4 && strlen(vda->plr2.key4)) {
    strcat(prompt, "F,");
    strcat(choices, "F");
  }
  /* G or C in a county of kind 0, + in a county of kind 3 or 5          */
  if (vda->cnty.kind == 0) {
    if (!strcmp(vda->plr.key4, vda->town.key0) ||
        ((vda->plr.status_bits & 1) && !strcmp(vda->plr.key1, "M5"))) {
      strcat(prompt, "G,");
      strcat(choices, "G");
    } else if (strcmp(vda->plr.key1, "M5") && vda->plr.moves_used < limit) {
      strcat(prompt, "C,");
      strcat(choices, "C");
    }
  } else if ((vda->plr.status_bits & 1) &&
             (vda->cnty.kind == 3 || vda->cnty.kind == 5) &&
             vda->plr.knights > 99 && vda->cnty.knights > -1) {
    strcat(prompt, "+,");
    strcat(choices, "+");
  }
  if (!strcmp(vda->plr.key1, warlock_place)) {
    strcat(choices, "W");
  }
  strcat(prompt, "?"); /* help is always offered            */
  strcat(choices, "?");
  if (show) {
    prf(prompt);
  }
  prf("\r\n");
  outprf(usrnum);
  clrprf();
}

/*
Turn a date text of the form "mm/dd/yy" into a day number (days since
1 January 1970).  The year is the last two characters of the text, read as
a number and put in the century of 1900, or 2000 for years before 1970;
the month is the number at the start, the day the number behind the first
slash.  The conversion is the library's dostounix at midnight.  The
routine is called from many places, among them the demo-period check.
*/
int date_text_to_day_number(char* date) {
  struct time t;   /* the time of day: always midnight      */
  long seconds;    /* the date as Unix time                 */
  char first[4];   /* the first characters of the text (sic:
                      copied, never used)                  */
  unsigned char i; /* index into the copy                   */
  int days;        /* the day number                        */

  t.ti_min = t.ti_hour = t.ti_hund = t.ti_sec = 0;
  work_date.da_year = atol(date + strlen(date) - 2) + 1900;
  if (work_date.da_year < 1970) {
    work_date.da_year += 100;
  }
  for (i = 0; date[i] != '/' && i < 2; i++) {
    first[i] = date[i];
  }
  first[i] = 0;
  work_date.da_mon = atol(date);
  work_date.da_day = atol(strstr(date, "/") + 1);
  seconds = dostounix(&work_date, &t);
  days = seconds / 86400L;
  return (days);
}

/*
Finish a deposition in the King's court (or cancel it).  Called by the
input routine when the text input of the court (state 500 and its
relatives) ends.  The second record's typed_text says who the player is
in the case: "Accuser", "Defendant" or "King".  With the cancel flag
clear, the carriage returns of the text are turned into line feeds, then:
an accuser opens a new case in the court book (the accuser's title and
name, the accused's name from the key4 of the second record, the text and
today's date, the later statements and the vote counts empty), puts a
news line "... hast filed suit in the court of ... against ..." into the
news file (the key is the time, moved on by one when it is taken, up to
ten tries), and is escorted out of the court with a bow or a curtsy; any
other player has the case read from the book (a case that is gone is
reported to the sysop with a short speech and the player is sent back to
the menu), the date set, the text put in the defendant's defence or the
court's words, and the record updated.  Cancelled, an accuser is simply
sent away (state 31); a defendant or the King has "no comment" written
into the case instead.  The ordinary end of the routine asks for Enter
and goes back to the Camelot menu (110), or to 200 away from Camelot
(M5).  Always returns 1.
*/
#ifdef GCWINNT
STATIC SHORT finish_court_deposition(SHORT cancel) {
#else
STATIC int finish_court_deposition(int cancel) {
#endif
  char* p;        /* walks the text of the message         */
  char found;     /* result of the last Btrieve call       */
  char who[7];    /* "bow" or "curtsy"                     */
  int inserted;   /* result of the last insert of the news */
  struct court c; /* the court case                        */
  struct news n;  /* the line for the news file            */
  int tries;      /* inserts of the news line so far       */

  found = 0; /* (sic) a store the code never needs    */
  usrptr->state = module_num;
  setmbk(game_msgs);
  if (!cancel) {
    for (p = vda->msg.body; *p; p++) {
      if (*p == '\r') {
        *p = '\n'; /* the editor ends lines with CR       */
      }
    }
    setbtv(book_file);
    if (strcmp(vda->plr2.typed_text, "Accuser") != 0) {
      found = obtbtv(&c, vda->plr2.key4, 1, 5); /* by the accused    */
      if (!found) {
        prf("Sorry, the court records for this case have been "
            "misplaced.  The sysop\n");
        prf("will be notified of the difficulty.  Thank you for "
            "your patience.\n");
        outprf(usrnum);
        clrprf();
        rstbtv();
        vda->plr2.typed_text[0] = 0;
        vda->plr2.key4[0] = 0;
        if (strcmp(vda->plr.key1, "M5") != 0) {
          usrptr->substt = 200;
        } else {
          usrptr->substt = 110;
        }
        btuinj(usrnum, 240);
        return (1);
      }
    } else {
      strcpy(c.key1, vda->plr2.key4);       /* the accused          */
      strcpy(c.title, vda->plr.key3);       /* accuser's title      */
      strcpy(c.key0, vda->plr.key4);        /* accuser's name       */
      strcpy(c.complaint, vda->msg.body);   /* the charge      */
      strcpy(c.key2, vda->plr.last_played); /* today's date         */
      c.defence[0] = 0;                     /* no defence yet       */
      c.statement[0] = 0;                   /* no words of the court */
      c.guilty_votes = 0;                   /* no votes             */
      c.innocent_votes = 0;
      c.verdict[0] = 0; /* no verdict           */
      c.key3 = 0;       /* stage 0              */
      insbtv(&c);
      rstbtv();
      tries = 0;
      n.key0 = time(NULL);
      sprintf(n.line,
              "%s %s hast filed suit in the court of %s\n%s "
              "against %s.",
              vda->plr.key3, vda->plr.key4, king_rec.key3, king_rec.key4,
              c.key1);
      setbtv(news_file);
      do {
        inserted = dinsbtv(&n);
        n.key0++; /* the next key, if this one was taken */
        tries++;
      } while (inserted == 0 && tries < 10);
      rstbtv();
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLMAGENT);
      }
      print_centred_line(
          "I will consider thy grievance during my "
          "next visit!  Now away with thee!");
      prf("\n");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
      if (vda->plr.status_bits & 0x800) {
        strcpy(who, "bow"); /* the King's side: a man  */
      } else {
        strcpy(who, "curtsy");
      }
      prfmsg(MUTTERIN, who);
      outprf(usrnum);
      clrprf();
      usrptr->substt = 110;
      btuinj(usrnum, 240);
      return (1);
    }
    strcpy(c.key2, vda->plr.last_played); /* date of the statement */
    if (!strcmp(vda->plr2.typed_text, "Defendant")) {
      strcpy(c.defence, vda->msg.body); /* the defence    */
      c.key3 = 1;                       /* stage 1              */
    }
    if (!strcmp(vda->plr2.typed_text, "King")) {
      strcpy(c.statement, vda->msg.body); /* court's words  */
    }
    updbtv(&c);
    rstbtv();
    prf("\nThy deposition has been recorded, m'%s.\n\n", vda->plr.key3);
  } else {
    prf("\nAs thou hast requested, thy deposition hast been "
        "cancelled.\n");
    if (strcmp(vda->plr2.typed_text, "Accuser") != 0) {
      prf("An entry of \"No Comment\" hast been made in thy "
          "name.\n\n");
      setbtv(book_file);
      found = obtbtv(&c, vda->plr2.key4, 1, 5);
      if (!found) {
        prf("Sorry, the court records for this case have been "
            "misplaced.  The sysop\n");
        prf("will be notified of the difficulty.  Thank you for "
            "your patience.\n");
        outprf(usrnum);
        clrprf();
        rstbtv();
        vda->plr2.typed_text[0] = 0;
        vda->plr2.key4[0] = 0;
        usrptr->substt = 110;
        btuinj(usrnum, 240);
        return (1);
      }
      if (!strcmp(vda->plr2.typed_text, "Defendant")) {
        strcpy(c.defence,
               "The accused hast naught to say in "
               "defense of the charges.");
      }
      if (!strcmp(vda->plr2.typed_text, "King")) {
        sprintf(c.statement,
                "The %s hast no comments to make "
                "concerning this matter",
                king_rec.key3);
      }
      c.key3 = 1;
      updbtv(&c);
      rstbtv();
    } else {
      usrptr->substt = 31;
      btuinj(usrnum, 240);
      return (1);
    }
  }
  prf("    Press <Enter> to continue...");
  outprf(usrnum);
  clrprf();
  vda->plr2.typed_text[0] = 0;
  vda->plr2.key4[0] = 0;
  if (strcmp(vda->plr.key1, "M5") != 0) {
    usrptr->substt = 200;
  } else {
    usrptr->substt = 110;
  }
  return (1);
}

/*
Close the module's files when the system shuts down (the module block's
finish routine): the two message files and the seven Btrieve files, the
last opened first.
*/
STATIC void xclibur_shutdown(void) {
  clsmsg(game_msgs);
  clsmsg(option_msgs);
  clsbtv(player_file);
  clsbtv(town_file);
  clsbtv(county_file);
  clsbtv(msg_file);
  clsbtv(book_file);
  clsbtv(penalty_file);
  clsbtv(news_file);
}

/*
Command X of the Camelot menu, "Exit the Game (for now)": work the King's
rating out again and store the King's record. The rating is the count in
knights times 20 plus the long gold and the long vault plus the count in
potions times 25 (the formula of 4:263C). The King's record is looked up
in the player file by its key, read in full, written back, and the flag
that asks for a new rating (0x200) is cleared; with no such record the
error is reported. The state is then set to 0, which leaves the game.
*/
STATIC int exit_game_save_king(void) {
  char found;        /* result of the Btrieve lookup          */
  struct player old; /* the record as it stands in the file   */

  king_rec.key2 = (long)king_rec.knights * 20 + king_rec.gold + king_rec.vault +
                  (long)king_rec.potions * 25;
  setbtv(player_file);
  found = qrybtv(&king_rec, 0, 55);
  if (found) {
    gabbtv(&old, absbtv(), 0);
    updbtv(&king_rec);
    king_rec.status_bits &= 0xFDFF; /* the rating is up to date  */
  } else {
    rstbtv();
    report_game_error("King not found in DB!");
  }
  rstbtv();
  usrptr->substt = 0;
  return (0);
}

/*
Look up a city by its number and leave the record in the volatile data
area (vda->town).  A city that is not on file is reported as a game
error.  The routine leaves three marks in the substate word of the user
while it works (990, 991 and 993: where a crash would have been), and
gives the word back as it was.
*/
void load_city_record(int city) {
  int saved;    /* the substate on entry                 */
  char found;   /* result of the Btrieve lookup          */
  char msg[65]; /* the error report (64 characters)     */

  saved = usrptr->substt;
  usrptr->substt = 990;
  setbtv(town_file);
  usrptr->substt = 991;
#ifdef GCWINNT
  {
    xcl_i16 city_key = (xcl_i16)city;
    found = obtbtv(&vda->town, &city_key, 1, 5);
  }
#else
  found = obtbtv(&vda->town, &city, 1, 5);
#endif
  rstbtv();
  if (!found) {
    sprintf(msg, "City # %d not found!", city);
    report_game_error(msg);
  }
  usrptr->substt = 993;
  usrptr->substt = saved;
}

/*
The player asks the King for an audience (input states 110, 30 and 31),
the place where a citizen files a charge in the King's court.  Called by
the input routine for those three states; returns the new state.

State 110 (the Camelot menu): the player is shown "You attend the court of
<title> <name>, clad in finery" and is told what the audience is about.
If a charge of this player is already filed in the court book (BOOKFILE,
key 0 = the player's character name) the guard sends the player away and
the state stays 110; otherwise the hall is described and the state goes on
to 30, which asks for the name of the person to accuse.

State 30 (the accusation target has been typed, text in "input"): the
second player record is pre-set to the player's own name and date, and the
pronouns "him"/"his" or "her"/"her" are chosen by a flag bit taken to be
the sex (0x800 of the flag word status_bits).  The name may be one word or
two (the first space of the input is looked for).
  - The player accuses themselves: the guards throw the player out, the
    player's purse (gold) goes to the King's, a line about it is added
    to the news file (NEWSFILE, key 0 = the time, tried up to ten times
    for a free key), the day is lost (moves_used = 20, jousts_used =
    12), the state is cleared to 0 and the player is ejected.
  - The player accuses the King: the same, but the guards also take the
    gold in the player's account (vault) for the King.
  - Anyone else: the name is looked up in the player file (DATAFILE key
    4, first with the whole text, then with the text from the space on)
    and its spelling is copied into the second record (key4).  Not
    found: the guards drag the player out (state 110).  The accused
    already has a charge in the court book (BOOKFILE key 1), or the
    player has one (key 0): the player is turned away (state 110).
    Otherwise the second record is made the "Accuser" (typed_text) and
    the state goes to 33, to take the text of the grievance.
State 31: the player is told to be ashamed and goes back to state 110.

*/
STATIC int file_court_charge(void) {
  int found;     /* result of the last Btrieve query      */
  int tries;     /* keys tried for the news record        */
  char his[4];   /* "his" or "her"                        */
  char him[4];   /* "him" or "her"                        */
  char* p;       /* the space in the typed name, if any   */
  char inserted; /* result of the news insert             */
  char text[80]; /* a line to be centred                  */
  struct news n; /* the news record being written         */

  if (usrptr->substt == 110) {
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR);
    }
    prf("\n");
    sprintf(text, "You attend the court of %s %s clad in finery", king_rec.key3,
            king_rec.key4);
    print_centred_line(text);
    sprintf(text,
            "and looking quite resplendent!  You demand an "
            "audience with the %s.",
            king_rec.key3);
    print_centred_line(text);
    prf("\n\n");
    outprf(usrnum);
    clrprf();
    setbtv(book_file);
    found = qeqbtv(vda->plr.key4, 0); /* a charge of this player? */
    rstbtv();
    if (found) {
      prfmsg(OLDGUARD);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      prf("\n");
      prfmsg(WHINER);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
      outprf(usrnum);
      clrprf();
      usrptr->substt = 110;
      btuinj(usrnum, 240);
      return (usrptr->substt);
    } else {
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLGREEN);
      }
      prfmsg(HALL);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLMAGENT);
      }
      prfmsg(GRIPE);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
      outprf(usrnum);
      clrprf();
      usrptr->substt = 30;
      return (30);
    }
  }
  if (usrptr->substt == 30) {
    strcpy(vda->plr2.key4, vda->plr.key4); /* accused: self  */
    /* date text      */
    strcpy(vda->plr2.last_played, vda->plr.last_played);
    if (vda->plr.status_bits & 0x800) {
      strcpy(him, "him");
      strcpy(his, "his");
    } else {
      strcpy(him, "her");
      strcpy(his, "her");
    }
    p = strchr(input, ' ');
    if (stricmp(vda->plr.key4, input) == 0 ||
        (p != NULL && stricmp(vda->plr.key4, p + 1) == 0)) {
      /* the player accuses themselves */
      prf("\n\n\n");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLMAGENT);
      }
      print_centred_line(
          "WHAT!!!  Thou accuseth THYSELF of a "
          "CRIME?  GUARDS!  Remove this");
      sprintf(text,
              "imbecile from the court and relieve %s of %s "
              "purse!",
              him, his);
      print_centred_line(text);
      sprintf(text,
              "Then remove %s from my kingdom for the rest of "
              "the day!",
              him);
      print_centred_line(text);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
      prf("\n");
      vda->plr.moves_used = 20; /* a day's turns used up          */
      vda->plr.jousts_used = 12;
      n.key0 = time(NULL);
      sprintf(n.line,
              "%s %s accused %sself of a crime in the "
              "%s's\ncourt and was relieved of %s purse of %s GPs.",
              vda->plr.key3, vda->plr.key4, him, king_rec.key3, his,
              l2as(vda->plr.gold));
      setbtv(news_file);
      tries = 0;
      do {
        inserted = dinsbtv(&n);
        n.key0++; /* the next key, if this one is used */
        tries++;
      } while (!inserted && tries < 10);
      rstbtv();
      king_rec.gold += vda->plr.gold; /* purse to King */
      vda->plr.gold = 0;
      vda->plr.moves_used = 20;
      vda->plr.jousts_used = 12;
      prf("Thy purse is emptied and thou art dumped ignominiously "
          "into the street.\n\n");
      prf("The %s's guard casts thee out of Excalibur!\n\n", king_rec.key3);
      prfmsg(ALLGONE);
      outprf(usrnum);
      clrprf();
      vda->plr.status_bits |= 0x200; /* rating to be recomputed   */
      save_player_record(&vda->plr);
      usrptr->substt = 0;
      btuinj(usrnum, 240);
      return (usrptr->substt);
    } else if (stricmp(king_rec.key4, input) == 0 ||
               (p != NULL && stricmp(king_rec.key4, p + 1) == 0)) {
      /* the player accuses the King */
      prf("\n\n\n");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLMAGENT);
      }
      print_centred_line(
          "WHAT!!!  Thou hast the temerity to accuse "
          "ME of a crime?  GUARDS!");
      print_centred_line(
          "Remove this ill begotten blemish from my "
          "sight!  And take away any gold");
      sprintf(text,
              "that this worm may have in %s purse or in my "
              "vaults!",
              his);
      print_centred_line(text);
      sprintf(text,
              "Then remove %s from my kingdom for the rest of "
              "the day!",
              him);
      print_centred_line(text);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
      prf("\n");
      vda->plr.moves_used = 20;
      vda->plr.jousts_used = 12;
      n.key0 = time(NULL);
      sprintf(n.line,
              "%s %s accused the %s of a crime in the "
              "%s's\nown court!  The %s was relieved of %s GPs and "
              "lost %s turns for today.",
              vda->plr.key3, vda->plr.key4, king_rec.key3, king_rec.key3,
              vda->plr.key3, l2as(vda->plr.gold), his);
      setbtv(news_file);
      /* (sic) tries is not cleared here, as it is above */
      do {
        inserted = dinsbtv(&n);
        n.key0++;
        tries++;
      } while (!inserted && tries < 10);
      rstbtv();
      king_rec.gold += vda->plr.gold;
      king_rec.vault += vda->plr.vault; /* the account  */
      vda->plr.vault = 0;
      vda->plr.gold = 0;
      prf("Thy purse is emptied and thou art dumped ignominiously "
          "into the street.\n\n");
      prf("Thy account in the %s's vault hast been confiscated.\n",
          king_rec.key3);
      prf("The %s's guard casts thee out of Excalibur! for the "
          "day.\n\n",
          king_rec.key3);
      prfmsg(ALLGONE);
      outprf(usrnum);
      clrprf();
      vda->plr.status_bits |= 0x200;
      save_player_record(&vda->plr);
      usrptr->substt = 0;
      btuinj(usrnum, 240);
      return (usrptr->substt);
    } else {
      /* anyone else: find the accused in the player file */
      setbtv(player_file);
      found = qeqbtv(input, 4);
      if (p - 1 && !found) {
        found = qeqbtv(p, 4);
      }
      rstbtv();
      if (found) {
        strcpy(vda->plr2.key4, player_file->key);
      } else {
        prfmsg(NOSUCH);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FWHITE);
        }
        print_centred_line(
            "THou art dragged from the hall, thy "
            "fine cloak becoming soiled and badly "
            "used.\n");
        usrptr->substt = 110;
        btuinj(usrnum, 240);
        return (usrptr->substt);
      }
      setbtv(book_file);
      found = qeqbtv(vda->plr2.key4, 1); /* charged already?     */
      if (found) {
        rstbtv();
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLMAGENT);
        }
        prf("\nThere are already charges against this person "
            "which must be resolved\n");
        prf("before thy charges can be considered.  Good "
            "citizen, please be patient.\n");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FWHITE);
        }
        outprf(usrnum);
        clrprf();
        usrptr->substt = 110;
        btuinj(usrnum, 240);
        return (usrptr->substt);
      } else {
        found = qeqbtv(vda->plr.key4, 0); /* the player's own?   */
        if (found) {
          rstbtv();
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FLMAGENT);
          }
          prf("\nThy previously filed charges hath not yet "
              "been resolved.\n");
          prf("Art thou an habitual complainer?  Begone lest I "
              "lost my royal temper!\n");
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FWHITE);
          }
          outprf(usrnum);
          clrprf();
          usrptr->substt = 110;
          btuinj(usrnum, 240);
          return (usrptr->substt);
        } else {
          rstbtv();
          strcpy(vda->plr2.typed_text, "Accuser");
          print_centred_line(
              "Now state thy grievance using "
              "not more than 5 lines of text!");
          usrptr->substt = 33;
          btuinj(usrnum, 240);
          return (usrptr->substt);
        }
      }
    }
  }
  if (usrptr->substt == 31) {
    prf("\n\n");
    prfmsg(SHAMED);
    usrptr->substt = 110;
    btuinj(usrnum, 240);
    return (usrptr->substt);
  }
  return (usrptr->substt);
}

/*
The hang-up routine of the module (huprou of the module block, 5:002D).
When the user who has hung up was in this module, the "recompute the
rating" bit (0x200) is set in the flag word status_bits of the player's
record (the top four bits are cleared first), the record is saved with
the routine at 4:263C, the hang-up call is passed on, and the input state
is set to 400, the state of a user who is gone.
*/
STATIC void xclibur_hangup(void) {
  if (usrptr->state == module_num) {
    vda->plr.status_bits &= 0xFFF;
    vda->plr.status_bits |= 0x200;
    save_player_record(&vda->plr);
    cncall();
    usrptr->substt = 400;
  }
  return;
}

/*
The road choice of the Questing road (input states 110, 200 and 150).
From the Camelot menu (110) or the other menu (200) the player is shown
the fork in the road and asked "(L)eft, (R)ight, or (E)xit?"; the state
becomes 150.  At state 150 the key the player typed is in the word at 5:0252: L
meets highwaymen and asks how many to hire at the price the sysop set
(option THUGPRIC, state 154); R meets a thief who wants an advance (option
CUTPRIC) and asks the player to accept it (state 153); anything else
sends the player back to the main streets (state 200, or 110 in Camelot,
"M5") with the Camelot menu to be shown again.  Returns the new state.
*/
STATIC int road_fork_choice(void) {
  char* price; /* the price from the option file        */

  if (usrptr->substt == 110 || usrptr->substt == 200) {
    /* show the fork in the road and ask which way to go */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR); /* ANSI: clear the screen            */
    } else {
      prf("\n\n\n\n\n\n\n"); /* no ANSI: blank lines        */
    }
    outprf(usrnum);
    clrprf();
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
    }
    prfmsg(THUGS);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    prf("\nWhich way dost thou choose?  (L)eft, (R)ight, or (E)xit? : ");
    outprf(usrnum);
    clrprf();
    usrptr->substt = 150;
    return (150);
  } else if (usrptr->substt == 150) {
    /* the player has answered: act on the key */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLBLUE);
    }
    switch (cmd_char) { /* the key the player typed         */
      case 'L':         /* left: highwaymen for hire         */
        prfmsg(RUFFIANS);
        outprf(usrnum);
        clrprf();
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prfmsg(HIRETHGS);
        setmbk(option_msgs);
        price = stgopt(THUGPRIC);
        rstmbk();
        prf("How many highwaymen wouldst thou hire at %s coins "
            "apiece?  ",
            price);
        outprf(usrnum);
        clrprf();
        usrptr->substt = 154;
        break;
      case 'R': /* right: a thief wants an advance   */
        prfmsg(HIRTHIEF);
        prfmsg(THFACEPT);
        setmbk(option_msgs);
        price = stgopt(CUTPRIC);
        rstmbk();
        prf("The advance required is %s gold coins.\n", price);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("Dost thou accept, m'%s?  ", vda->plr.key3);
        usrptr->substt = 153;
        outprf(usrnum);
        clrprf();
        break;
      default: /* anything else: lost, back home    */
        prf("You blunder aimlessly, and find yourself back in the "
            "main streets.\n\n");
        outprf(usrnum);
        clrprf();
        if (strcmp(vda->plr.key1, "M5") != 0) {
          usrptr->substt = 200;
        } else {
          usrptr->substt = 110;
        }
        btuinj(usrnum, 240);
        break;
    }
  }
  return (usrptr->substt);
}

/*
The player has arrived in a city (the map position is not Camelot, "M5")
and sees the city screen.  The city record is read for the county the
player stands in, and its description is printed centred: the county, the
daily taxes the city yields, its owner ("nobody" when the owner's name
is empty) and the number of knights that guard it.

Then the visit itself depends on who the player is and on the flag word of
the city record (flag_bits of the city: 1 = the owner has been told of a
visit since their last arrival, 4 = the city refuses to pay tribute, 8 = the
tithe of the day has been taken):
  - The owner of the city (their name equals the player's): the sheriff
    reports the coffers and hands the gold over to the purse (gold), and
    if the city has had a visit since the owner's last arrival the
    captain of the guard reports it.  Any other player who is not the
    King is simply made welcome at the inn (message INN).
  - The King (bit 1 of status_bits of the player's record) with no
    knights of their own is refused entrance.  Otherwise, if the tithe has
    not been taken, a visit is entered in the city's mail message
    (written to the owner by "The Sheriff") and the King takes a quarter
    of the coffers as taxes; with empty coffers the King conscripts a quarter
    (a tenth when there are more than 45) of the city's knights; a city
    with neither gold nor knights has no leader: the King gives a
    quarter of their purse to its poor and the owner's name is cleared.  A
    city that refuses to pay tribute shows its captain's defiance.

*/
void visit_city(void) {
  int tax;       /* taxes or conscripts taken            */
  char text[80]; /* a line of text being built            */
  char pron[4];  /* "his" or "her"                        */

  load_city_record(vda->cnty.key1); /* the city of this county (key1) */
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLYELLOW);
  }
  prf("\n");
  sprintf(text, "This is the city of %s,", vda->cnty.key2);
  print_centred_line(text);
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLBLUE);
  }
  print_centred_line("A Modern Medieval Community which provides up to");
  sprintf(text, "%d GPs in daily taxes for its owner, who is",
          vda->town.daily_taxes); /* daily_taxes of the city      */
  print_centred_line(text);
  if (strlen(vda->town.key0) < 2) { /* owner's name, key0 of city   */
    print_centred_line("nobody");
  } else {
    print_centred_line(vda->town.key0);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(XCLBLINK);
      prfmsg(FLRED);
      outprf(usrnum);
      clrprf();
    }
    prf("\n");
    sprintf(text, "It is defended by %d bold knight",
            vda->cnty.knights); /* knights of the county */
    if (vda->cnty.knights != 1) {
      strcat(text, "s!");
    } else {
      strcat(text, "!");
    }
    print_centred_line(text);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(XCLNORM);
    }
    outprf(usrnum);
    clrprf();
  }
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLCYAN);
  }
  if (!(vda->plr.status_bits & 1)) { /* not the King                 */
    if (strcmp(vda->town.key0, vda->plr.key4) != 0) {
      prfmsg(INN); /* a stranger: the inn          */
      return;
    }
    /* the owner visits their own city: the sheriff hands over gold */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
    }
    prf("Thy sheriff reports that the coffers containeth %u gold "
        "coins.\n",
        vda->town.coffers); /* the city's coffers   */
    if (vda->town.coffers != 0) {
      prf("He offers them to you, and you place them in your "
          "purse.\n");
      outprf(usrnum);
      clrprf();
      vda->plr.gold += vda->town.coffers; /* the purse    */
      vda->plr.status_bits |= 0x200;      /* rating to be recomputed  */
      vda->town.coffers = 0;
      save_city_record(&vda->town.key1); /* save the city       */
      prf("Thy purse now containest %s gold coins.\n", l2as(vda->plr.gold));
      prf("Good luck getting back to Camelot with it!\n");
    }
    if (vda->town.flag_bits & 1) { /* the King has been here       */
      if (king_rec.status_bits & 0x800) {
        strcpy(pron, "his"); /* the King is a man            */
      } else {
        strcpy(pron, "her");
      }
      prf("\nThe captain of the guard reports that the %s hast "
          "visited thy city\n",
          king_rec.key3);
      prf("since thy last arrival, and hast collected %s "
          "tribute.\n\n",
          pron);
      vda->town.flag_bits &= 0xFFFE;
      save_city_record(&vda->town.key1);
      outprf(usrnum);
      clrprf();
    } else {
      outprf(usrnum);
      clrprf();
    }
  } else {                       /* the King                     */
    if (king_rec.knights == 0) { /* no knights with them  */
      prf("Thou ridest up alone, proclaiming thyself to be the "
          "%s.  The citizens\n",
          king_rec.key3);
      prf("ridicule you, scoffing at the concept of a %s going "
          "abroad without a\n",
          king_rec.key3);
      prf("retinue.  They refuse to allow you entrance into the "
          "city.");
      outprf(usrnum);
      clrprf();
    } else {
      if (!(vda->town.flag_bits & 8) && !(vda->town.flag_bits & 4)) {
        /* the tithe is due: write the visit to the owner */
        if (strlen(vda->town.key0) != 0) {
          strcpy(vda->msg.key0, vda->town.key0); /* to   */
          strcpy(vda->msg.sent_date, vda->plr.last_played);
          strcpy(vda->msg.key1, "The Sheriff"); /* from */
          strcpy(vda->msg.title, "");
          sprintf(text, "%s %s visited %s at %s.\n", king_rec.key3,
                  king_rec.key4, vda->cnty.key2, vda->plr.key1);
          strcpy(vda->msg.body, text); /* the text   */
        }
        if (strlen(vda->town.key0) != 0) {
          if (!(vda->town.flag_bits & 4)) {
            if (vda->plr.knights != 0) {
              if (vda->town.coffers != 0) {
                /* a quarter of the coffers */
                if (uacoff(usrnum)->ansifl & 1) {
                  prfmsg(FLCYAN);
                }
                prf("\n\nUpon thy arrival, thou art "
                    "greeted with a fanfare, and "
                    "multi-hued petals\n");
                prf("are strewn in thy path.  The "
                    "mayor presents you the key to "
                    "the city, saying,\n");
                outprf(usrnum);
                clrprf();
                if (uacoff(usrnum)->ansifl & 1) {
                  prfmsg(FLYELLOW);
                }
                prf("\"The city treasury containest "
                    "%u gold coins, Your Highness."
                    "\n",
                    vda->town.coffers);
                tax = (vda->town.coffers + 2) / 4;
                prf("And of course, %d of them "
                    "belong to thee, as thy just "
                    "taxes for allowing\n",
                    tax);
                prf("your loyal subjects the "
                    "blessing of living within thy "
                    "kingdom.\"\n");
                if (uacoff(usrnum)->ansifl & 1) {
                  prfmsg(FLCYAN);
                }
                prf("You accept the meager offering "
                    "from this disagreeable toady, "
                    "and shrug off\n");
                prf("his invitation to dinner, "
                    "pleading urgent business of "
                    "state.\n\n");
                outprf(usrnum);
                clrprf();
                vda->town.coffers -= tax;
                vda->plr.gold += tax; /* purse */
                vda->plr.status_bits |= 0x200;
                vda->town.flag_bits |= 1;
                vda->town.flag_bits |= 8;
                save_city_record(&vda->town.key1);
                sprintf(text,
                        "%d gold pieces were "
                        "taken in tribute.\n",
                        tax);
                strcat(vda->msg.body, text);
                store_mail_message(); /* send it   */
              } else {
                /* no gold: conscript knights */
                if (vda->cnty.knights != 0) {
                  if (vda->cnty.knights > 45) {
                    prfmsg(MNYKNTS);
                    outprf(usrnum);
                    clrprf();
                    tax = (vda->cnty.knights + 5) / 10;
                    vda->plr.knights += tax;
                    vda->plr.status_bits |= 0x200;
                    sprintf(text,
                            "%d knights "
                            "were taken in "
                            "tribute.\n",
                            tax);
                  } else {
                    prfmsg(CITYKEY);
                    outprf(usrnum);
                    clrprf();
                    tax = (vda->cnty.knights + 2) / 4;
                    vda->plr.knights += tax;
                    vda->plr.status_bits |= 0x200;
                    sprintf(text,
                            "%d knights "
                            "were taken in "
                            "tribute.",
                            tax);
                  }
                  strcat(vda->msg.body, text);
                  store_mail_message();
                  vda->cnty.knights -= tax;
                  vda->town.flag_bits |= 1;
                  vda->town.flag_bits |= 8;
                  save_city_record(&vda->town.key1);
                  save_county_record(vda->plr.key1);
                }
              }
            }
          }
        }
      } else if (!(vda->town.flag_bits & 4)) {
        /* the tithe was taken today: only hospitality */
        prf("Upon thy arrival, thou art greeted with dignity "
            "and respect, but since thou\n");
        prf("hast already collected thy tithe here today, only "
            "the hospitality of the\n");
        prf("citizenry is offered thee.\n\n");
        outprf(usrnum);
        clrprf();
      }
      /* no gold, no knights and not taxed today: no leader */
      if (vda->town.coffers == 0 && vda->cnty.knights == 0 &&
          !(vda->town.flag_bits & 8)) {
        prfmsg(NOLEADRS);
        outprf(usrnum);
        clrprf();
        vda->plr.gold -= vda->plr.gold / 4; /* charity */
        vda->plr.status_bits |= 0x200;
        if (strlen(vda->town.key0) != 0) {
          vda->town.key0[0] = 0; /* the owner is gone */
        }
        vda->town.flag_bits |= 8;
        save_city_record(&vda->town.key1);
      }
      /* a city that refuses to pay tribute (flag 4) */
      if (vda->town.flag_bits & 4) {
        if (strlen(vda->town.key0) != 0) {
          if (vda->cnty.knights != 0) {
            prf("The city coffers contain %u gold pieces, "
                "and there are %d guards present.\n",
                vda->town.coffers, vda->cnty.knights);
            if (uacoff(usrnum)->ansifl & 1) {
              prfmsg(FLGREEN);
            }
            prf("The captain of the guard rides boldly "
                "up, and informs you that his master,\n");
            prf("%s, refuses to pay even a single sou in "
                "tribute\n",
                vda->town.key0);
            prf("to thee.  ");
            if (uacoff(usrnum)->ansifl & 1) {
              prfmsg(FLWHITE);
            }
            prf("\"My knights stand prepared for battle "
                "if necessary!\"\n\n");
            if (uacoff(usrnum)->ansifl & 1) {
              prfmsg(FLYELLOW);
            }
            prf("His fiery eyes and battle-scarred face "
                "assure you that he means business.\n\n");
            outprf(usrnum);
            clrprf();
          }
        }
      }
    }
  }
}

/*
The information menu: the player asked for information (a map location or
a lord or lady) and is shown the question.  The screen is cleared first
(or seven blank lines are printed when the terminal has no ANSI), then
"Of what dost thou seek information, m'<title>" and the choices are
printed centred.  The input state becomes 50, which takes the answer, and
is returned.

*/
STATIC int ask_information_choice(void) {
  char text[80]; /* the question being built              */

  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(ACLRSCR);
  } else {
    prf("\n\n\n\n\n\n\n");
  }
  if (uacoff(usrnum)->ansifl & 1) {
    prf("\n\n\n");
  }
  outprf(usrnum);
  clrprf();
  sprintf(text, "Of what dost thou seek information, m'%s",
          vda->plr.key3); /* the player's title, key3      */
  print_centred_line(text);
  print_centred_line(" a (M)ap location ");
  print_centred_line(" a (L)ord or Lady ");
  print_centred_line("or (Q)uit to menu?");
  usrptr->substt = 50; /* input state 50: take the answer */
  return (50);
}

/*
The tilt-yard: the player jousts against a knight of the court (input
states 110, 175 and 170).

State 110 shows the welcome screen and the warning; a player who has used
up the twelve jousts of the day (jousts_used of the player's record) or
has lost five times in a row (joust_losses) is turned away at once.
Otherwise the screen of the tilt-yard is shown (the player's purse and
the day's jousts when the player has already chosen, otherwise the menu
of the nine opponents) and the state moves on to 175, where the player's
choice arrives in cmd_char: '1' to '9' for an opponent of rising rank,
'?' to see the menu again, '0' to leave.

Each opponent has a name, a skill (the tougher the knight the higher the
number, 25 for the strongest knight down to 10 for the weakest) and a prize
in gold (1000 down to 75).  A player who is not the King pays 25 gold for
the joust and is scolded when too poor.  The joust is decided by a roll of
0 to skill-1: 0 to 2 is a win and the prize is paid into the purse (gold),
3 to 7 is a draw that goes to state 170 and is shown again, 8 and more is a
defeat.  A win clears the defeats, a defeat counts them, five in a row end
the day's jousts (jousts_used is set to 12).  Every joust that ends counts
one more joust today.  Bits of the flag word status_bits used here: 1 the
King, 0x200 recompute the rating, 0x400 the player has already seen the
menu; the top four bits (0xF000) are cleared when a joust is over.

*/
STATIC int tiltyard_joust(void) {
  unsigned int prize;  /* the gold for beating the opponent      */
  unsigned char skill; /* the opponent's skill                   */
  unsigned char roll;  /* the result of the joust                */
  char name[14];       /* the opponent's name                    */

  if (usrptr->substt == 110) {
    cmd_char = 0;
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR);
      prfmsg(FLRED);
    } else {
      prf("\r\n\n\n");
    }
    prfmsg(JWELCOME);
    outprf(usrnum);
    clrprf();
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLGREEN);
    }
    prfmsg(TILTING);
    outprf(usrnum);
    clrprf();
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(XCLBLINK);
      prfmsg(FLRED);
    }
    prf("                             !WARNING!\n");
    outprf(usrnum);
    clrprf();
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(XCLNORM);
      prfmsg(FLYELLOW);
      outprf(usrnum);
      clrprf();
    }
    prfmsg(AGWARN);
    outprf(usrnum);
    clrprf();
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
      outprf(usrnum);
      clrprf();
    }
    if (vda->plr.jousts_used > 11) { /* all twelve jousts used  */
      prfmsg(USEDALL);
      outprf(usrnum);
      clrprf();
      return (0);
    }
    if (vda->plr.joust_losses > 4) { /* five defeats in a row   */
      prfmsg(DEFEATS5);
      outprf(usrnum);
      clrprf();
      return (0);
    }
  }
  if (cmd_char == '?') { /* '?' asks for the menu again    */
    vda->plr.status_bits &= 0xFBFF;
    vda->plr.status_bits |= 0x200;
    cmd_char = 0;
  }
  if (cmd_char == 0) { /* the tilt-yard screen           */
    if (vda->plr.jousts_used < 12) {
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(ACLRSCR);
        prfmsg(FLYELLOW);
      }
      prfmsg(TILTWELC);
      outprf(usrnum);
      clrprf();
      if (!(vda->plr.status_bits & 0x400)) { /* menu not yet seen    */
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLCYAN);
        }
        prfmsg(HEROES);
        if (vda->plr.status_bits & 1) { /* the King jousts free */
          prfmsg(NOCHARGE);
        }
        outprf(usrnum);
        clrprf();
      }
      usrptr->substt = 175;
      if (vda->plr.status_bits & 0x400) {
        prf("Your Purse : %s   Jousts Today : %d   "
            "Consecutive Defeats : %d\n\n",
            l2as(vda->plr.gold), vda->plr.jousts_used, vda->plr.joust_losses);
      } else {
        prf("Thou hast in thine own purse %s gold coins "
            "at present.\n\n",
            l2as(vda->plr.gold));
      }
      outprf(usrnum);
      clrprf();
      if (vda->plr.status_bits & 0x400) {
        prfmsg(JCHOOSE);
      } else {
        for (roll = 0; roll < 9; roll++) {
          prfmsg(JOUSTER1 + roll); /* the nine opponents */
        }
      }
      outprf(usrnum);
      clrprf();
      prfmsg(JOUSTWHO);
      outprf(usrnum);
      clrprf();
      return (0);
    }
    usrptr->substt = 110;
  }
  if (usrptr->substt != 175 && usrptr->substt != 170) {
    return (0);
  }
  vda->plr.unk_0xFF = 0;
  switch (cmd_char) {
    case '0':
      break;
    case '1':
      skill = 25;
      strcpy(name, "Sir Galahad");
      prize = 1000;
      break;
    case '2':
      skill = 23;
      strcpy(name, "Sir Launcelot");
      prize = 900;
      break;
    case '3':
      skill = 20;
      strcpy(name, "Sir Gawain");
      prize = 750;
      break;
    case '4':
      skill = 18;
      strcpy(name, "Sir Richard");
      prize = 500;
      break;
    case '5':
      skill = 16;
      strcpy(name, "Sir Pellinore");
      prize = 350;
      break;
    case '6':
      skill = 14;
      strcpy(name, "Sir Tristan");
      prize = 225;
      break;
    case '7':
      skill = 13;
      strcpy(name, "Sir Mordred");
      prize = 150;
      break;
    case '8':
      skill = 11;
      strcpy(name, "Don Quixote");
      prize = 100;
      break;
    case '9':
      skill = 10;
      strcpy(name, "Sir Rodney");
      prize = 75;
      break;
    case '?':
      vda->plr.status_bits &= 0xFBFF;
      break;
    default:
      usrptr->substt = 110;
      return (0);
  }
  if (cmd_char != '?') {
    vda->plr.status_bits |= 0x400; /* the menu has been seen        */
  }
  if (cmd_char - '0') {                  /* '0': the player leaves        */
    if (usrptr->substt != 170) {         /* a new joust, not a draw again */
      if (!(vda->plr.status_bits & 1)) { /* only the King jousts free */
        if (vda->plr.gold < 25) {
          scold_penniless_player();
          usrptr->substt = 110;
          return (0);
        }
        vda->plr.gold -= 25; /* the fee, 25 gold */
        vda->plr.status_bits |= 0x200;
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(ACLRSCR);
        }
        prfmsg(LTPURSE, vda->plr.key3, vda->plr.key4);
        prf("\n");
        outprf(usrnum);
        clrprf();
      }
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
        outprf(usrnum);
        clrprf();
      }
      prfmsg(GAUNTLET, name);
      outprf(usrnum);
      clrprf();
    }
    roll = ((long)rand() * skill) / 32768L; /* 0 to skill-1 */
    prfmsg(OUTCOM0 + roll);
    outprf(usrnum);
    clrprf();
    if (roll > 2 && roll < 8) { /* a draw: the joust goes on */
      usrptr->substt = 170;
      vda->plr.unk_0xFF = cmd_char; /* the opponent chosen */
    } else if (roll < 3) {          /* a win */
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLGREEN);
      }
      vda->plr.joust_losses = 0; /* the defeats are cleared */
      prfmsg(JOUSTWIN, name, prize);
      outprf(usrnum);
      clrprf();
      vda->plr.gold += prize;
      vda->plr.status_bits |= 0x200;
      vda->plr.status_bits &= 0xFFF;
      usrptr->substt = 175;
    } else { /* a defeat */
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLBLUE);
      }
      vda->plr.joust_losses++;
      vda->plr.status_bits &= 0xFFF;
      usrptr->substt = 175;
      prfmsg(YOULOST, vda->plr.key3, vda->plr.key4);
      outprf(usrnum);
      clrprf();
    }
    if (usrptr->substt != 170) {
      if (vda->plr.joust_losses > 1) {
        prfmsg(JLOSSES, vda->plr.joust_losses);
        outprf(usrnum);
        clrprf();
      }
      /* five defeats: no more today */
      if (vda->plr.joust_losses > 4) {
        prfmsg(JBYEBYE, vda->plr.key3, vda->plr.key4);
        vda->plr.jousts_used = 12;
        vda->plr.status_bits &= 0xFFF;
        outprf(usrnum);
        clrprf();
        usrptr->substt = 110;
        return (0);
      }
      vda->plr.jousts_used++; /* one more joust today */
      vda->plr.status_bits |= 0x200;
    }
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FWHITE);
    }
    if (vda->plr.jousts_used > 11 && usrptr->substt != 170) {
      prfmsg(USEDALL);
      vda->plr.status_bits &= 0xFFF;
      usrptr->substt = 110;
      outprf(usrnum);
      clrprf();
      return (0);
    } else {
      outprf(usrnum);
      clrprf();
      return (0);
    }
  }
  vda->plr.status_bits &= 0xFFF; /* '0': leave the tilt-yard      */
  return (0);
}

/*
The Knight Shoppe (input state 113): the player may hire knights, sell
knights back, or leave.  The screen shows how many knights the player
has with them (knights of the player's record) and the purse (gold), and
the prices from the options file: the King is offered Royal Guards (the
option KKNTPRIC), anyone else Knights at KNTPRIC up front and 10 gold a
day, and a player in the places A0 or Z9 (the map positions at the two
far corners, the black market towns) pays BMKTPRIC instead; for the
knights sold back the price is KNTBUY (BMKNTBUY in A0 and Z9 when the
player has knights to sell).  The prices are read from the options file
by stgopt, which returns allocated text that is freed at the end.

*/
STATIC void show_knight_shoppe(void) {
  char text[80];          /* a line of text being built            */
  char* price;            /* the price of hiring                   */
  char* sellprice = NULL; /* the price of knights bought back      */

  usrptr->substt = 113;             /* the Knight Shoppe state        */
  if (uacoff(usrnum)->ansifl & 1) { /* clear the screen               */
    prfmsg(ACLRSCR);
    prfmsg(FLRED);
  } else {
    prf("\r\n\n\n");
  }
  outprf(usrnum);
  clrprf();
  print_centred_line("This is the Knight Shoppe");
  print_centred_line("Thy Royal Discount Mall for");
  print_centred_line("Loyal and Proven Heroes!");
  prf("\n");
  outprf(usrnum);
  clrprf();
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLBLUE);
  }
  sprintf(text, "Thou hast %u of thy knights with thee,\n",
          vda->plr.knights); /* the knights with the player   */
  prf(text);
  prf("and I see from the bulge in thy purse that\n");
  sprintf(text, "thou art carrying %ld pieces of gold.\n\n",
          vda->plr.gold); /* the purse                     */
  prf(text);
  outprf(usrnum);
  clrprf();
  /* the hiring price comes from the options file (the module's own   */
  /* option block is made current for the stgopt call)                */
  if (vda->plr.status_bits & 1) { /* the King                      */
    setmbk(option_msgs);
    price = stgopt(KKNTPRIC);
    rstmbk();
    prf("Royal Guards may be hired for %s gold pieces, "
        "Your Majesty.\n\n",
        price);
  } else {
    setmbk(option_msgs);
    if (!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) {
      price = stgopt(BMKTPRIC);
    } else {
      price = stgopt(KNTPRIC);
    }
    rstmbk();
    /* the black market towns A0 and Z9 have their own price        */
    prf("Knights may be hired for %s gold pieces up front\n", price);
    prf("and 10 gold pieces apiece per day.\n");
    if ((!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) &&
        vda->plr.knights != 0) {
      setmbk(option_msgs);
      sellprice = stgopt(BMKNTBUY);
      rstmbk();
      prf("Or we will purchase knights of thy retinue for %s\n", sellprice);
      prf("gold pieces each.  What wouldst thou do today?\n");
    } else {
      setmbk(option_msgs);
      sellprice = stgopt(KNTBUY);
      rstmbk();
      prf("Thy rejects may be sold into thy ruler's service\n");
      prf("for %s gold pieces.  What wouldst thou do today?\n", sellprice);
    }
    outprf(usrnum);
    clrprf();
  }
  /* the choices: (H)ire Knights, (S)ell Knights, e(X)it the Shoppe  */
  prf("     (");
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLYELLOW);
  }
  prf("H");
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLBLUE);
  }
  prf(")ire Knights\n");
  outprf(usrnum);
  clrprf();
  if (!(vda->plr.status_bits & 1)) {
    prf("     (");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    prf("S");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLBLUE);
    }
    prf(")ell Knights\n");
    outprf(usrnum);
    clrprf();
  }
  prf(" or e(");
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLYELLOW);
  }
  prf("X");
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLBLUE);
  }
  prf(")it the Shoppe?  ");
  outprf(usrnum);
  clrprf();
  galfree(price); /* the price texts were allocated  */
  if (sellprice) {
    galfree(sellprice);
  }
}

/*
The next court case, for the player who typed the court command (C).  The
first call of the case list (state 110) starts at the first case of the
court book; each further call goes one case on.  The routine counts the
cases forward from the lowest record of key 1 and reads the one it stops
at (the count is kept in the word unk_0xFF of the second player record,
the case number shown to the player).  The case is shown in full: the
case number and the date of its last activity, the plaintiff and the
defendant, what the plaintiff said, the defendant's defence, the
statement of the court, and then what stands in the book for the stage
the case is at (waiting for the defendant, awaiting the court, the
citizens being polled, the vote tally, or the verdict).  With no case
left, the list ends and the player is sent back to the Camelot menu
(state 110).
*/
STATIC int show_next_court_case(void) {
  char found;         /* result of the last Btrieve call       */
  unsigned char skip; /* cases passed over so far              */
  unsigned total;     /* all votes cast on the case            */
  int innocent;       /* percent of the votes for innocent     */
  int guilty;         /* percent of the votes for guilty       */
  struct court c;     /* the court case being shown            */
  char text[82];      /* a line to be centred                  */

  setbtv(book_file);
  if (usrptr->substt == 110) {
    vda->plr2.unk_0xFF = 0; /* first call: the first case       */
  } else {
    vda->plr2.unk_0xFF++; /* next call: one case further on   */
  }
  found = qlobtv(1); /* lowest record of key 1            */
  skip = 0;
  while (found && skip < vda->plr2.unk_0xFF) {
    found = qnpbtv(56);
    skip++;
  }
  if (found) {
    gabbtv(&c, absbtv(), 1); /* read the case found               */
    rstbtv();
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR); /* ANSI: clear the screen            */
    } else {
      prf("\n\n\n\n\n\n\n\n"); /* no ANSI: blank lines         */
    }
    sprintf(text, "Case Number %d, Last Court Activity %s",
            vda->plr2.unk_0xFF + 1, c.key2);
    print_centred_line(text);
    sprintf(text, "The case of %s %s vs. %s\n", c.title, c.key0, c.key1);
    print_centred_line(text);
    prf("\n%s %s, the plaintiff, spake thusly:  ", c.title, c.key0);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLGREEN);
    }
    prf("%s\n", c.complaint); /* complaint of the plaintiff        */
    outprf(usrnum);
    clrprf();
    if (strlen(c.defence) != 0) {
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      prf("\n%s, when allowed to speak in defense, saith:  ", c.key1);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLCYAN);
      }
      prf("%s\n", c.defence); /* defendant's defence    */
      outprf(usrnum);
      clrprf();
    }
    if (strlen(c.statement) != 0) {
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      prf("\nThe %s hast issued the following statement in this "
          "matter:  ",
          king_rec.key3);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLMAGENT);
      }
      prf("%s\n", c.statement); /* statement of the court */
      outprf(usrnum);
      clrprf();
    }
    switch (c.key3) { /* the stage of the case, key3:      */
                      /* 0 waits for the defendant, 1 for  */
                      /* the court, 2 poll, 4 vote, 8 done */
      case 0:
        prf("\nThis case is awaiting the statement of the "
            "defendant.\n\n");
        outprf(usrnum);
        clrprf();
        break;
      case 1:
        if (strlen(c.statement) == 0) {
          prf("\nThis case is awaiting the disposition of the "
              "%s.\n",
              king_rec.key3);
        } else {
          prf("Upon the morrow, the citizens of Excalibur! will "
              "decide their verdict.\n");
        }
        outprf(usrnum);
        clrprf();
        break;
      case 2:
        prf("\nThe citizens of the realm are being polled this very "
            "day.\n");
        prf("Their verdict will be ready upon the morrow.\n\n");
        break;
      case 4:
        prf("\n      Here is the will of thy people on this case:\n");
        /* votes innocent_votes, guilty_votes */
        total = c.innocent_votes + c.guilty_votes;
        if (total == 0) {
          prf("Nobody voted either innocent or guilty upon this "
              "case.\n");
        } else {
          innocent = c.innocent_votes * 100 / total;
          guilty = c.guilty_votes * 100 / total;
          prf("                    Innocent: %3d%%\n", innocent);
          prf("                    Guilty  : %3d%%\n", guilty);
          prf("                Total Votes : %3u\n", total);
        }
        outprf(usrnum);
        clrprf();
        if (innocent < guilty) { /* (sic) unset when nobody voted   */
          prf("The %s hast not yet passed sentence upon the "
              "defendant.",
              king_rec.key3);
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FWHITE);
          }
          outprf(usrnum);
          clrprf();
        } else {
          prf("The defendant hast not been declared guilty by a "
              "majority of the nobility.\n");
          prf("Therefore all charges are dismissed.\n");
          outprf(usrnum);
          clrprf();
        }
        break;
      case 8:
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLMAGENT);
        }
        prf("\nThe Verdict of record is as follows:\n");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLBLUE);
        }
        prf("%s\n", c.verdict); /* verdict text           */
        outprf(usrnum);
        clrprf();
        break;
      default:
        prf("\nThe records on this case are garbled.  The sysop "
            "will be notified.\n");
        outprf(usrnum);
        clrprf();
        break;
    }
    usrptr->substt = 43;
    show_hit_enter_prompt();
  } else {
    rstbtv();
    usrptr->substt = 110;
    if (vda->plr2.unk_0xFF == 0) {
      prf("There are no cases currently in the records, my %s.\n\n",
          vda->plr.key3);
    } else {
      prf("That was the last of the current court records, "
          "my %s.\n\n",
          vda->plr.key3);
    }
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLWHITE);
    }
    outprf(usrnum);
    clrprf();
    btuinj(usrnum, 240);
    vda->plr2.unk_0xFF = 0;
  }
  return (usrptr->substt);
}

/*
The log-off message (module block, lofrou): the game's farewell text
with the user-ID of the player who is leaving.
*/
STATIC int xclibur_logoff(void) {
  setmbk(game_msgs);
  prfmsg(LOGOFF, uacoff(usrnum)->userid);
  outprf(usrnum);
  clrprf();
  rstmbk();
  return (0);
}

/*
The log-on message (module block, lonrou): the game's welcome text.
*/
STATIC int xclibur_logon(void) {
  setmbk(game_msgs);
  prfmsg(LOGONMSG);
  outprf(usrnum);
  clrprf();
  rstmbk();
  return (0);
}

/*
The mail room's prompts (command D).  The first call asks for the name of
the player the letter is for (state 520 is the name already given): the
name field of the second record is cleared and its counter of mail
started at 1, and the state moves on to the name input (510).  When the
name has been accepted the routine is called again and explains the
message (up to 400 characters, signed automatically) and moves to the
message input (500).
*/
STATIC int prompt_for_mail_message(void) {
  if (usrptr->substt != 520) {
    vda->plr2.key4[0] = 0;  /* the name wanted: none yet        */
    vda->plr2.unk_0xFF = 1; /* mail counter of the second record */
    prf("\n\n\n\nEnter the name of the player to whom you wish to "
        "send mail.\n");
    prf("Please do not include their title (King, Lady, etc.) as "
        "that could change.\n");
    prf("If not certain, press <Enter> for a list, or X to exit the "
        "mail room.\n");
    prf("Enter name:     ");
    outprf(usrnum);
    clrprf();
    usrptr->substt = 510;
    return (510);
  }
  prf("\n\n\n\n\n      Your message may be up to 400 characters (5 lines) "
      "in length.\n");
  prf("        Your name will automatically be appended as the "
      "sender.\n");
  prf("\n\n           Press <ENTER> to begin input for your message.");
  outprf(usrnum);
  clrprf();
  usrptr->substt = 500;
  return (500);
}

/*
The Camelot command dispatcher: one letter of the Camelot menu (kept in
cmd_char) is turned into the routine that does it, then the menu is shown
again.  The commands: ? toggles the long menu (bit 2 of the flag word
status_bits), A to X the places and deeds of the realm.  G (file a
grievance) is refused while the stand-in King sits on the throne and for
the King.  Q (leave Camelot) is refused with a speech by the
guards when bit 0x80 of the flag word says the player is confined; the
King (bit 1) is sent on at once.  The menu text is chosen by the long-menu
bit and the King bit, and carries the demo notice while the demo flag is
set (the demo flag test is kept exactly as the original).
*/
STATIC int camelot_menu_command(void) {
  int roll; /* chance of an event in Camelot         */

  if (usrptr->substt > 100) {
    switch (cmd_char) { /* the command letter                */
      case 'S':         /* a command of the menu             */
        show_status_and_pay_wages(0);
        break;
      case 'N':
        read_town_crier_news();
        break;
      case 'G': /* file a grievance (a suit)         */
        if (!(vda->plr.status_bits & 1)) { /* not the King       */
          if (strcmp(king_rec.key4, "Arthur the Impotent") != 0) {
            file_court_charge();
          } else {
            prf("Thou canst not file a grievance with King "
                "Arthur the Impotent.\n");
            prf("Thou must wait until there is a true King or "
                "Queen upon the throne.\n\n");
            outprf(usrnum);
            clrprf();
          }
        } else {
          prf("Your Majesty, thou art not permitted to file suit "
              "in thine own court,\n");
          prf("but thou canst request one of thy subjects to "
              "file a grievance for thee.\n\n");
          outprf(usrnum);
          clrprf();
        }
        break;
      case 'C': /* the court cases                   */
        show_next_court_case();
        break;
      case 'O': /* reset unk_0xFF and leave at once  */
        vda->plr.unk_0xFF = 0;
        read_mail();
        return (usrptr->substt);
      case 'H':
        road_fork_choice();
        break;
      case 'R':
        list_royal_pecking_order();
        break;
      case 'Q': /* leave Camelot                     */
        if (vda->plr.status_bits & 0x80) { /* confined           */
          prf("As you attempt to leave Camelot, you are "
              "accosted by a contingent of the\n");
          prf("%s's guards.  \"By order of the %s,\" one sayeth "
              "to thee, \"thou art\n",
              king_rec.key3, king_rec.key3);
          prf("confined to Camelot!\"\n\n");
          outprf(usrnum);
          clrprf();
          show_hit_enter_prompt();
          break;
        }
        if (!(vda->plr.status_bits & 1)) {
          taxman_collects_tax(); /* a subject, not the King      */
        }
        usrptr->substt = 200; /* state 200                    */
        if (vda->plr.status_bits & 1) {
          btuinj(usrnum, 240);
        }
        return (usrptr->substt);
      case 'M':
        show_kingdom_map();
        break;
      case 'I':
        ask_information_choice();
        break;
      case 'K':
        show_knight_shoppe();
        break;
      case 'V':
        royal_vault_deposit();
        break;
      case 'J':
        tiltyard_joust();
        break;
      case 'P':
        sorceress_potion_shop();
        break;
      case 'W':
        make_war_on_ruler();
        break;
      case 'D': /* the mail room                     */
        prompt_for_mail_message();
        break;
      case 'A':
        ask_for_help_in_camelot();
        break;
      case 'X':
        exit_game_save_king();
        break;
      case 'T': /* a screen only for the King        */
        if (vda->plr.status_bits & 1) {
          prompt_king_tax_rate();
        }
        break;
      case '?':
        vda->plr.status_bits ^= 2; /* toggle the long menu          */
        break;
      default:
        if (vda->plr.status_bits & 2) {
          prf("Enter a question mark ? for a full menu.\n");
          outprf(usrnum);
          clrprf();
        }
    }
  }
  if (cmd_char != 'X') { /* X shows no menu                  */
    if (usrptr->substt == 100) {
      usrptr->substt = 110;
    }
    if (usrptr->substt > 99 && usrptr->substt < 200) {
      if (!(vda->plr.status_bits & 2)) { /* short or long menu     */
        if (vda->plr.status_bits & 1) {
          msg_to_show = KMAINMNU;
        } else {
          msg_to_show = MAINMENU;
        }
      } else {
        if (vda->plr.status_bits & 1) {
          msg_to_show = KXPRTMNU;
        } else {
          msg_to_show = XPRTMMNU;
        }
      }
      if (usrptr->substt == 110) { /* at the Camelot menu     */
        roll = 1;
        if (!(vda->plr.status_bits & 0x8000)) {
          roll = (int)(((long)rand() * 12) / 32768L);
        } else {
          vda->plr.status_bits &= 0x7FFF;
        }
        if (roll == 0) { /* one chance in twelve     */
          beggar_encounter();
        } else {
          if (demo_flag) { /* demo: add the notice */
            prfmsg(msg_to_show, demo_notice);
          } else {
            prfmsg(msg_to_show, "");
          }
          outprf(usrnum);
          clrprf();
        }
      }
    }
  }
  return (usrptr->substt);
}

/*
The map of the kingdom (Camelot menu command M).  The kingdom is a grid of
ten rows (the digits 0-9) and twenty-six columns (the letters A-Z); a place
has the map code letter-and-digit.  The routine first builds the picture in
a local table of ten text rows of 52 characters (two per place: a
separator and the place's letter) and shows it afterwards:
  * Each place's county record is read (the finder at 2:EEE7; a failure
    ends the routine with state 0).  The county protected by the dragon
    (-100 in knights) is remembered by its code in the text at 5:0264.  A
    place the player has been to (bit letter-'A' of the long map_seen[digit])
    shows the letter of its kind: C city (@ when the city's name is the
    player's own), D desert, S swamp, F forest, P plain, M mountains; any
    other place is a blank.  Every row ends with a bar.
  * Then the screen is cleared (with ANSI) and the title shown, and the ten
    rows are printed with their digit in front.  Camelot's row (5) shows a
    C in the middle of the row, and the player's own row shows their letter
    blinking at their place.  The row that holds both is shown by one of
    three cases: the player west of Camelot, east of it, or in it.
  * The legend follows, with the dragon's place ("The DRAGON is at ..."), and
    the county of the player's place is read again.
It is called by the Camelot menu command M and by the Questing menu's M.
*/
STATIC int show_kingdom_map(void) {
  unsigned char here; /* the digit of the player's row        */
  unsigned char mid;  /* the column cut, 25 or the player's   */
  unsigned char lim;  /* the other cut                        */
  unsigned char k;    /* the row being built, a copy index    */
  char code[3];       /* map code of a place: letter, digit   */
  char* p;            /* the text of the row being shown      */
  char left[56];      /* the part of a row before a cut       */
  char right[56];     /* the part of a row after a cut        */
  char tail[56];      /* the rest of Camelot's row            */
  char line[80];      /* a text line                          */
  char map[10][54];   /* the ten rows of the picture          */
  int i;              /* the column / the row shown           */

  /* with ANSI, clear the screen (ACLRSCR) and switch to light red */
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(ACLRSCR);
    prfmsg(FLRED);
  } else {
    prf("\n\n\n\n\n\n\n\n\n\n");
  }
  prf("\n");
  outprf(usrnum);
  clrprf();
  /* the heading, then the player's place (key1) */
  print_centred_line("Map of the Kingdom of Excalibur!\n");
  prfmsg(FLWHITE);
  sprintf(left, "Thou art at %s", vda->plr.key1);
  print_centred_line(left);
  prf("\n");
  outprf(usrnum);
  clrprf();
  /* build the picture: one text row for each digit 0-9 of the map code */
  code[2] = 0;
  for (k = 0; k < 10; k++) {
    code[1] = k + '0';
    /* the columns: two per letter A-Z (separator, place) */
    for (i = 0; i < 52; i++) {
      if (i / 2 == (i + 1) / 2) { /* the separator column      */
        map[k][i] = (i / 2) ? '|' : ':';
      } else {
        /* an odd column is a place: read its county */
        code[0] = i / 2 + 'A';
        find_county_by_code(code);
        /* no county: leave with the state cleared */
        if (game_error) {
          usrptr->substt = 0;
          return (0);
        }
        /* -100 in knights is the dragon's county: keep its code */
        if (vda->cnty.knights == -100) {
          strcpy(dragon_place, code); /* the dragon's place */
        }
        /* been there? (bit letter-'A' of long map_seen[digit]) */
        if (vda->plr.map_seen[k] & (1L << (i / 2))) {
          switch (vda->cnty.kind) {
            /* the kind of place (kind of the county) */
            case 0:
              load_city_record(vda->cnty.key1);
              /* city: C, @ for the player (key4) */
              if (strcmp(vda->plr.key4, vda->town.key0) != 0) {
                map[k][i] = 'C';
              } else {
                map[k][i] = '@';
              }
              break;
            case 1:
              map[k][i] = 'D';
              break;
            case 2:
              map[k][i] = 'S';
              break;
            case 3:
              map[k][i] = 'F';
              break;
            case 4:
              map[k][i] = 'P';
              break;
            case 5:
              map[k][i] = 'M';
              break;
          }
        } else {
          map[k][i] = ' ';
        }
      }
    }
    /* each row ends with a bar and a NUL */
    map[k][i++] = '|';
    map[k][i] = 0;
  }
  /* the map heading; the player's row digit is key1[1] */
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(FLWHITE);
  }
  prfmsg(MAPTOP);
  outprf(usrnum);
  clrprf();
  here = vda->plr.key1[1] - '0';
  for (i = 0; i < 10; i++) {
    if (here != i && i != 5) { /* an ordinary row           */
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLWHITE);
      }
      prf("             %d", i);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      prf("%s\n", map[i]);
      outprf(usrnum);
      clrprf();
    }
    if (here != i && i == 5) { /* Camelot's row             */
      strcpy(line, map[i]);
      mid = 25;
      strncpy(left, line, mid);
      left[mid] = 0;
      strcpy(tail, &line[mid + 1]);
      sprintf(line, "%s", left);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLWHITE);
      }
      sprintf(left, "             %d", i);
      prf(left);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      prf(line);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLGREEN);
      }
      prf("C");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      prf("%s\n", tail);
      outprf(usrnum);
      clrprf();
    }
    if (here == i && i != 5) { /* the player's own row      */
      mid = (vda->plr.key1[0] - 'A') * 2 + 1;
      p = map[i];
      strncpy(line, p, mid);
      line[mid] = 0;
      strcpy(left, p + mid + 1);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLWHITE);
      }
      prf("             %d", i);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLYELLOW);
      }
      prf(line);
      outprf(usrnum);
      clrprf();
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(XCLBLINK);
      }
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLBLUE);
      }
      prf("%c", map[i][mid]);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(XCLNORM);
        prfmsg(FLYELLOW);
      }
      prf("%s\n", left);
      outprf(usrnum);
      clrprf();
    }
    if (here == i && i == 5) {      /* the player in Camelot's row */
      if (vda->plr.key1[0] < 'M') { /* west of Camelot      */
        p = map[i];
        mid = (vda->plr.key1[0] - 'A') * 2 + 1;
        strncpy(line, p, mid);
        line[mid] = 0;
        lim = 25;
        for (k = mid + 1; k < lim; k++) {
          left[k - mid - 1] = p[k];
        }
        left[k - mid - 1] = 0;
        for (k = 0; p[k + 26]; k++) {
          right[k] = p[k + 26];
        }
        right[k] = 0;
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLWHITE);
        }
        prf("             %d", i);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf(line);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(XCLBLINK);
          prfmsg(FLBLUE);
        }
        prf("%c", map[i][mid]);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(XCLNORM);
        }
        outprf(usrnum);
        clrprf();
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf(left);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLGREEN);
        }
        prf("C");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf("%s\n", right);
        outprf(usrnum);
        clrprf();
      }
      if (vda->plr.key1[0] > 'M') { /* east of Camelot      */
        p = map[i];
        mid = 25;
        strncpy(line, p, mid);
        line[mid] = 0;
        lim = (vda->plr.key1[0] - 'A') * 2 + 1;
        for (k = mid + 1; k < lim; k++) {
          left[k - mid - 1] = p[k];
        }
        left[lim - mid - 1] = 0;
        for (k = lim + 1; p[k]; k++) {
          right[k - lim - 1] = p[k];
        }
        right[k - lim - 1] = 0;
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLWHITE);
        }
        prf("             %d", i);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf(line);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLGREEN);
        }
        prf("%c", 'C');
        outprf(usrnum);
        clrprf();
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf(left);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(XCLBLINK);
          prfmsg(FLBLUE);
        }
        prf("%c", map[i][lim]);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(XCLNORM);
          prfmsg(FLYELLOW);
        }
        prf("%s\n", right);
        outprf(usrnum);
        clrprf();
      }
      if (vda->plr.key1[0] == 'M') { /* in Camelot itself    */
        strcpy(line, map[i]);
        mid = 25;
        strncpy(left, line, mid);
        left[mid] = 0;
        strcpy(tail, &line[mid + 1]);
        sprintf(line, "%s", left);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLWHITE);
        }
        sprintf(left, "             %d", i);
        prf(left);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        prf(line);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(XCLBLINK);
          prfmsg(FLBLUE);
        }
        prf("C");
        outprf(usrnum);
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(XCLNORM);
          prfmsg(FLYELLOW);
        }
        prf("%s\n", tail);
        outprf(usrnum);
        clrprf();
      }
    }
  }
  /* the legend, then the dragon's place (or the news that it is dead) */
  prfmsg(LEGEND);
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(XCLBLINK);
    prfmsg(FLRED);
  }
  if (!dragon_hoard) {
    strcpy(line, "The DRAGON hast been SLAIN!");
  } else if (strlen(dragon_place) != 0) {
    sprintf(line, "The DRAGON is at %s", dragon_place);
    print_centred_line(line);
  }
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(XCLNORM);
  }
  outprf(usrnum);
  clrprf();
  /* read the player's county again; return the state */
  find_county_by_code(vda->plr.key1);
  return (usrptr->substt);
}

/*
The status screen and the daily accounting of the player (Camelot menu
command S, and the first call after the day's first logon, see
check_new_day_on_logon).  The argument is 1 when the player has just come
into a new day.  The routine is called in two phases, told apart by the
input state:
  * Any state but 112 shows the player's status: the title, the amulets
    they carry, the retinue and potion counts, the moves and jousts left
    today and the ruler's name, then waits for the Enter key (state 112).
    A word in the player's record (unk_0xFF) remembers whether the day
    was new, so that the second call can go on with it.
  * State 112 (back from the Enter prompt) goes on to the report proper.
    A commoner is shown the list of their fiefs, the cities whose owner is
    the player, with the tax each has accrued; each city's county is marked as
    visited on the map.  On a new day the retinue's wages are paid, first
    from the vault, then from the purse; a shortfall in both makes some
    of the knights (or the King's Camelot guards) leave.  The royal army
    and palace guard, the crown's tax rate, the gold in the vault and the
    purse, the mail waiting and the dragon follow.
  * The sentences are then checked against the penalty file (a record with
    days left means the sentence runs).  The flag word status_bits holds
    them: bit 0x80 confines the player to Camelot, bit 0x100 bans them from
    it, both together exile them from the game (state 400 while it lasts).
    A sentence that has run out is cleared with a message, and the player's
    arrival at their place is processed.  On a new day a court case against
    the player (court book, stage 0) opens the defence dialogue; the King
    is sent to the court session instead if a case is still open.
Returns the input state for the next call.
*/
int show_status_and_pay_wages(char newday) /*   1 when a new day has begun */
{
  struct dosdate_t today; /* today's date from DOS                */
  char date[9];           /* today as mm/dd/yy (never used)       */
  unsigned char found;    /* result of the Btrieve calls          */
  unsigned char limit;    /* highest court stage that counts      */
  long wages;             /* a bit mask, then the sum owed        */
  struct county cnty;     /* a county record                      */
  struct city town;       /* a city record                        */
  struct court crt;       /* a court case                         */
  struct penalty pen;     /* a sentence (exile and the like)      */
  char line[80];          /* a line of text to centre             */
  char text[80];          /* a line of a table                    */
  unsigned int count;     /* the tax rate shown, knights lost     */

  _dos_getdate(&today);
  sprintf(date, "%2d", today.month);
  sprintf(date + 2, "/%2d", today.day);
  sprintf(date + 5, "/%2d", today.year % 100);
  if (usrptr->substt != 112) {
    /* first call: clear the screen (ACLRSCR, or blank lines) */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR);
      prfmsg(FLRED);
    } else {
      prf("\n\n\n\n\n\n\n\n\n\n");
    }
    outprf(usrnum);
    clrprf();
    /* the title; the sprintf overwrites the strcpy (sic) */
    strcpy(line, "Status of ");
    sprintf(line, "%s %s", vda->plr.key3, vda->plr.key4);
    print_centred_line(line);
    prf("\n");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    outprf(usrnum);
    clrprf();
    /* status_bits: bit 0x10 the highwaymen amulet, 0x20 the */
    /* cutpurse amulet, 1 the King                              */
    if (vda->plr.status_bits & 0x10) {
      prf("You possess an amulet to ward you against highwaymen.\n");
    }
    if (vda->plr.status_bits & 0x20) {
      prf("You possess an amulet to ward you against a cutpurse.\n");
    }
    prf("\n");
    prfmsg(FLGREEN);
    outprf(usrnum);
    /* the knights with the player */
    prf("Thy retinue consists of    : %u\n", vda->plr.knights);
    find_county_by_code("M5");
    if (game_error != 0) {
      skip_save = 1;
      usrptr->substt = 400;
      return (0);
    }
    /* the potions */
    prf("Thy potion inventory is    : %u\n", vda->plr.potions);
    /* moves_used, the day's moves: 20 allowed for a commoner, 30 */
    /* for the King (a larger count is cut back to the limit)      */
    if (!(vda->plr.status_bits & 1)) {
      if (vda->plr.moves_used > 20) {
        vda->plr.moves_used = 20;
      }
      prf("Moves remaining today      : %u\n", 20 - vda->plr.moves_used);
    } else {
      if (vda->plr.moves_used > 30) {
        vda->plr.moves_used = 30;
      }
      prf("Moves remaining today      : %u\n", 30 - vda->plr.moves_used);
    }
    /* jousts_used, today's jousts: 12 are allowed */
    prf("Jousts remaining today     : %u\n\n", 12 - vda->plr.jousts_used);
    outprf(usrnum);
    clrprf();
    prfmsg(FLMAGENT);
    if (vda->plr.status_bits & 1) {
      sprintf(line, "All hail the Magnificent %s %s!", king_rec.key3,
              king_rec.key4);
    } else {
      sprintf(line, "Our Ruler is the Magnificent %s %s!", king_rec.key3,
              king_rec.key4);
    }
    print_centred_line(line);
    prf("\n");
    outprf(usrnum);
    clrprf();
    usrptr->substt = 112;
    show_hit_enter_prompt();
    /* remember whether the day was new, for the second call */
    if (newday) {
      vda->plr.unk_0xFF = 1;
    } else {
      vda->plr.unk_0xFF = 0;
    }
    return (usrptr->substt);
  } else {
    /* second call, back from the Enter prompt */
    if (vda->plr.unk_0xFF != 0) {
      newday = 1;
    }
    vda->plr.unk_0xFF = 0;
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLBLUE);
      outprf(usrnum);
      clrprf();
    }
    usrptr->substt = 110;
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR);
    } else {
      prf("\n\n\n\n\n\n\n\n\n\n");
    }
    outprf(usrnum);
    clrprf();
    if (!(vda->plr.status_bits & 1)) {
      /* a commoner: the table of their fiefs, city by city */
      sprintf(line, "Here be the fiefs of %s %s", vda->plr.key3, vda->plr.key4);
      print_centred_line(line);
      strcpy(line,
             "-------------------------------------------------------"
             "------");
      print_centred_line(line);
      prfmsg(FWHITE);
      setbtv(town_file);
      for (found = obtbtv(&town, vda->plr.key4, 0, 5); found;
           found = anpbtv(&town, 6)) {
        /* the county of the city (key 1 is the city number) */
        setbtv(county_file);
        found = obtbtv(&cnty, &town.key1, 1, 5);
        if (!found) {
          rstbtv();
          rstbtv();
          sprintf(line, "Error!  County for city # %d not found!\n", town.key1);
          prf(line);
          prf("Please notify the sysop of this problem so it "
              "can be repaired.\n");
          outprf(usrnum);
          clrprf();
          skip_save = 1;
          usrptr->substt = 400;
          return (0);
        }
        /* the tax rate shown: the city's daily_taxes, halved */
        /* when the test on its flag_bits holds; the           */
        /* test `!flags & 2` is always false (sic)             */
        count = town.daily_taxes;
        if (!town.flag_bits & 2) {
          count = (unsigned)town.daily_taxes >> 1;
        }
        sprintf(text,
                "%-16.16s %3.3s    Tax accrued: %4d    Knights: "
                "%5d    Tax rate: %3d\n",
                cnty.key2, cnty.key0, town.coffers, cnty.knights, count);
        prf(text);
        outprf(usrnum);
        clrprf();
        rstbtv();
        /* the city's place is marked as known on the map: */
        /* bit letter-'A' of the long map_seen[digit]      */
        wages = 1L << (cnty.key0[0] - 'A');
        vda->plr.map_seen[cnty.key0[1] - '0'] |= wages;
        vda->plr.status_bits |= 0x200;
      }
      rstbtv();
    }
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FWHITE);
    }
    if (newday) {
      /* a new day: the retinue's wages */
      vda->plr.status_bits &= 0xFFF; /* clear the top four bits */
      prf("\n");
      if (!(vda->plr.status_bits & 1)) {
        prf("Thy daily stipend is           :    200 GPs (placed "
            "in the vaults)\n");
      }
      prf("Wages owed to thy retinue      : %6d GPs\n", vda->plr.knights * 10);
      if (vda->plr.status_bits & 1) {
        find_county_by_code("M5");
        prf("Wages owed to the Camelot guard: %6d GPs\n",
            vda->cnty.knights * 5);
      }
      outprf(usrnum);
      clrprf();
      /* 10 gold a knight, 5 a Camelot guard; the gold in the */
      /* vault is plr.vault, the purse plr.gold (both longs)   */
      wages = vda->plr.knights * 10L;
      if (vda->plr.status_bits & 1) {
        wages += vda->cnty.knights * 5L;
      }
      if (!(vda->plr.status_bits & 1)) {
        vda->plr.vault += 200; /* the stipend      */
      }
      if (vda->plr.vault < wages) {
        /* the vault cannot pay: take it all, then the purse */
        wages -= vda->plr.vault;
        vda->plr.vault = 0;
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
          prfmsg(XCLBLINK);
        }
        prf("Thou hast not enough in thy vault to make thy "
            "payroll.\n");
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(XCLNORM);
        }
        prf("%s GPs are being deducted from thy purse.\n", l2as(wages));
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FLYELLOW);
        }
        if (vda->plr.gold < wages) {
          /* nor can the purse: knights leave, one for */
          /* every ten gold missing, and one more      */
          wages -= vda->plr.gold;
          vda->plr.gold = 0;
          count = wages / 10 + 1;
          prfmsg(XCLBLINK);
          prf("Likewise, thou has not enough in thy purse!\n");
          if (vda->plr.status_bits & 1) {
            /* the King loses Camelot guards, the knights */
            /* guarding the county, knights of its record */
            if (vda->cnty.knights < count) {
              count = vda->cnty.knights;
            }
            vda->cnty.knights -= (int)count;
            save_county_record("M5");
            prf("%u of thy Camelot Guards left thee as a "
                "result of thy mismanagement.\n",
                count);
          } else {
            if (vda->plr.knights < count) {
              count = vda->plr.knights;
            }
            prf("%u of thy knights left thee as a result of "
                "thy mismanagment.\n",
                count);
            vda->plr.knights -= count;
          }
          prfmsg(XCLNORM);
        } else {
          /* the purse pays the balance */
          vda->plr.gold -= wages;
          if (vda->plr.status_bits & 1) {
            prf("Thy knights wages hath taken all thou "
                "hadst in the vault,\n");
            prf("and the balance of %s GPs, hast been paid "
                "from thy purse.\n",
                l2as(wages));
          } else {
            prf("Thy retinue hast been paid from thy "
                "holdings in the vaults\n");
            prf("and the balance of %s GPs hast been paid "
                "from thy purse.\n",
                l2as(wages));
          }
        }
        outprf(usrnum);
        clrprf();
        if (uacoff(usrnum)->ansifl & 1) {
          prfmsg(FWHITE);
        }
      } else {
        /* the vault pays it all */
        vda->plr.vault -= wages;
        if (vda->plr.status_bits & 1) {
          prf("Thy knights hath been paid %s GPs from thy "
              "monies in the vaults.\n",
              l2as(wages));
        } else {
          prf("Thy retinue hast been paid %s GPs from thy "
              "holdings in the vaults.\n",
              l2as(wages));
        }
      }
      vda->plr.status_bits |= 0x200; /* rate them again  */
    }
    /* the royal army and the crown's tax rate (the King's city) */
    find_county_by_code("M5");
    prf("\nThe royal army numbers     :  %5u\n",
        king_rec.knights + vda->cnty.knights);
    prf("The palace guard numbers   :  %5u\n", vda->cnty.knights);
    load_city_record(vda->cnty.key1);
    prf("The crown's tax rate is    :  %5d%%\n\n", vda->town.daily_taxes);
    outprf(usrnum);
    clrprf();
    /* the vault never shows a debt */
    if (vda->plr.vault < 0) {
      vda->plr.vault = 0;
    }
    prf("Thou hast in the vaults : %s pieces of gold.\n", l2as(vda->plr.vault));
    prf("Thou hast in thy purse  : %s pieces of gold.\n\n",
        l2as(vda->plr.gold));
    /* mail waiting for the player (the message file, key 0) */
    setbtv(msg_file);
    if (qrybtv(vda->plr.key4, 0, 55)) {
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(XCLBLINK);
        prfmsg(FLCYAN);
      }
      prf("\nThou hast mail awaiting disposition.\n\n");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(XCLNORM);
        prfmsg(FWHITE);
      }
    }
    rstbtv();
    outprf(usrnum);
    clrprf();
    /* the dragon: dead, or at a place with so much gold; its gold */
    /* is the city record's coffers word, a shared long           */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(XCLBLINK);
      prfmsg(FLRED);
    }
    if (!(dragon_hoard = vda->town.coffers)) {
      prf("The DRAGON hast been SLAIN!\n\n");
    } else if (strlen(dragon_place) != 0) {
      prf("The DRAGON is at %s hoarding %s pieces of gold.\n\n", dragon_place,
          l2as(dragon_hoard));
    }
    prfmsg(XCLNORM);
    outprf(usrnum);
    clrprf();
    prfmsg(FWHITE);
    /* read the county of the player's place again */
    if (strcmp(vda->plr.key1, "M5") != 0) {
      find_county_by_code(vda->plr.key1);
    }
    if (game_error != 0) {
      usrptr->substt = 400;
      skip_save = 1;
      return (0);
    }
    /* an exile (both bits): announce it, or end it with a message */
    if ((vda->plr.status_bits & 0x180) == 0x180) {
      setbtv(penalty_file);
      pen.days = 0; /* days of the sentence left */
      found = obtbtv(&pen, vda->plr.key4, 0, 5);
      if (found && pen.days) {
        rstbtv();
        vda->plr.moves_used = 20;  /* moves and jousts */
        vda->plr.jousts_used = 12; /*   all used up    */
        prf("\n\nThou art exiled from Excalibur!  Thy sentence "
            "expires in %d days.\n\n",
            pen.days);
        outprf(usrnum);
        clrprf();
        usrptr->substt = 400;
        return (400);
      }
      vda->plr.status_bits &= 0xFE7F;
      vda->plr.status_bits |= 0x200;
      prf("Thine exile is ended!  Welcome back to Excalibur!\n\n");
      outprf(usrnum);
      clrprf();
      if (found) {
        delbtv();
      }
      rstbtv();
    }
    /* confined to Camelot (bit 0x80) and away from it (the county */
    /* kind is 0 for an ordinary place): bring them back            */
    if (vda->cnty.kind == 0 && (vda->plr.status_bits & 0x80) &&
        strcmp(line, "M5") != 0) { /* (sic) line */
      setbtv(penalty_file);
      pen.days = 0;
      found = obtbtv(&pen, vda->plr.key4, 0, 5);
      if (found && pen.days) {
        rstbtv();
        strcpy(vda->plr.key1, "M5");
        vda->plr.status_bits |= 0x200;
        prf("\nBy Royal Decree, thou art confined to Camelot!\n");
        outprf(usrnum);
        clrprf();
      } else {
        vda->plr.status_bits &= 0xFF7F;
        vda->plr.status_bits |= 0x200;
        prf("Thine confinement is ended!  The gates of Camelot "
            "are open to thee!\n\n");
        outprf(usrnum);
        clrprf();
        if (found) {
          delbtv();
        }
      }
      rstbtv();
    }
    arrive_at_map_place(1);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FWHITE);
    }
    /* banished from Camelot (bit 0x100) while in it */
    if ((vda->plr.status_bits & 0x100) && strcmp(vda->plr.key1, "M5") == 0) {
      setbtv(penalty_file);
      pen.days = 0;
      found = obtbtv(&pen, vda->plr.key4, 0, 5);
      if (found && pen.days) {
        rstbtv();
        prf("By Royal Decree, thou mayest not remain "
            "in Camelot!\n");
        prfmsg(FWHITE);
        outprf(usrnum);
        clrprf();
      } else {
        vda->plr.status_bits &= 0xFEFF;
        vda->plr.status_bits |= 0x200;
        prf("Thy banishment is ended!  The gates of Camelot are "
            "open to thee!\n\n");
        outprf(usrnum);
        clrprf();
        if (found) {
          delbtv();
        }
      }
      rstbtv();
    }
    if (newday) {
      if (!(vda->plr.status_bits & 1)) {
        /* a commoner: is there a court case against them? */
        setbtv(book_file);
        found = obtbtv(&crt, vda->plr.key4, 1, 5);
        rstbtv();
        if (found && !crt.key3) {
          /* stage 0 (key 3 of the court record): the charge */
          /* is new and they must answer it; the second      */
          /* player record keeps the role, "Defendant"       */
          vda->plr2.unk_0x103 = 0;
          if (usrptr->substt == 270) {
            vda->plr2.unk_0x103 = usrptr->substt;
          }
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(XCLBLINK);
            prfmsg(FLRED);
          }
          prf("\nCharges hath been submitted against thee in "
              "the court of the %s\n\n",
              king_rec.key3);
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(XCLNORM);
            prfmsg(FLYELLOW);
          }
          prf("Your accuser, %s %s, sayest:\n", crt.title, crt.key0);
          outprf(usrnum);
          clrprf();
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FLGREEN);
          }
          prf(crt.complaint);
          if (uacoff(usrnum)->ansifl & 1) {
            prfmsg(FLYELLOW);
          }
          prf("\nThou must now issue a statement in thine own "
              "defense, if thou art wise.\n");
          prf("Thy words may carry great weight with the %s "
              "and Court of Camelot.\n",
              king_rec.key3);
          outprf(usrnum);
          clrprf();
          strcpy(vda->plr2.typed_text, "Defendant");
          strcpy(vda->plr2.key4, vda->plr.key4);
          usrptr->substt = 33;
          btuinj(usrnum, 240);
          return (usrptr->substt);
        } else if (court_cases) {
          vda->plr2.unk_0x103 = 0;
          if (usrptr->substt == 270) {
            vda->plr2.unk_0x103 = usrptr->substt;
          }
          vda->plr.unk_0x103 = 0;
          usrptr->substt = 45;
          btuinj(usrnum, 240);
          return (usrptr->substt);
        }
      } else {
        /* the King: the oldest case that is still open */
        setbtv(book_file);
        found = obtbtv(&crt, NULL, 3, 12);
        limit = 8;
        if (found && crt.key3 < limit) {
          rstbtv();
          usrptr->substt = 34;
          btuinj(usrnum, 240);
          return (usrptr->substt);
        }
        rstbtv();
      }
    }
    /* put the player where they belong */
    if ((vda->plr.status_bits & 0x80) && strcmp(vda->plr.key1, "M5") != 0) {
      strcpy(vda->plr.key1, "M5");
      vda->plr.status_bits |= 0x200;
    }
    if (usrptr->substt != 270) {
      usrptr->substt = strcmp(vda->plr.key1, "M5") ? 200 : 110;
    }
    if ((vda->plr.status_bits & 0x100) && strcmp(vda->plr.key1, "M5") == 0) {
      usrptr->substt = 200;
    }
  }
  return (usrptr->substt);
}

/*
The Chambers of the Sorceress (Camelot menu command P): the shop of the
sorceress Morgana, where the player buys potions for gold and sells them
back.  The potions are the word potions of the player's record, the gold
is the long gold, and bit 0x200 of the flag word status_bits is set on
every sale or purchase.  The prices come from the options file (BMPTNBUY
and BMPTNSEL for the places A0 and Z9, the black market towns, PTIONBUY
and PTIONSEL elsewhere: BUY is what the player pays, SEL what they are paid)
and are read by stgopt, which returns allocated text that is freed again.

The routine serves the input states 130 to 133 and is also called from the
Camelot menu (any state outside the 130s):
  * From the menu the shop is shown.  A player who is not the King sees
    how many potions their gold buys.  With no money (and, in A0 and Z9,
    no potions to sell) they are sent away (message PSGOAWAY) to state 200
    in A0 and Z9 or to 110 elsewhere; with money they are asked how many they
    want (message PHOWMANY, state 130, which the routine also returns).
    The King, or a player in A0 and Z9 who has potions, goes on to the
    selling prompt (state 132).
  * State 131: the number typed (typed_word) is how many to buy.  A
    negative number is scolded, zero gets the shopkeeper's remark, both
    end the visit.  Otherwise the price is read again and, when the gold
    covers it, the potions are added and the cost taken from the gold.
  * State 133: the number typed is how many to sell; it is paid for at
    the selling price and taken from the potions.
The routine returns the new state of the user.  Original defects kept:
the tests of count in the buying branch and in the selling prompt can
never be false (they are redundant), and "(sic)" marks them below.
*/
STATIC int sorceress_potion_shop(void) {
  int most;      /* number of potions they can pay for  */
  long cost;     /* price of the potions asked for      */
  char word[8];  /* "potions" or "pieces", or singular  */
  char* opt;     /* option text from stgopt (allocated) */
  int count = 1; /* the number typed (1 until read)     */
  int price;     /* the price of one potion             */

  if (usrptr->substt / 10 != 13) {    /* shown from the menu           */
    if (uacoff(usrnum)->ansifl & 1) { /* clear the screen         */
      prfmsg(ACLRSCR);
    } else {
      prf("\n\n\n\n\n\n\n\n\n\n");
    }
    outprf(usrnum);
    clrprf();
    if (!(vda->plr.status_bits & 1)) { /* not the King             */
      /* the price of a potion, from the module's option block  */
      setmbk(option_msgs);
      if (!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) {
        opt = stgopt(BMPTNBUY);
      } else {
        opt = stgopt(PTIONBUY);
      }
      rstmbk();
      price = (int)atol(opt);
      galfree(opt);
      most = vda->plr.gold / price; /* what their gold buys   */
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLRED);
      }
      print_centred_line("Thou art in the Chambers of the Sorceress");
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLBLUE);
      }
      if (!(vda->plr.status_bits & 2)) {
        prfmsg(MORGANA);
      }
      /* no money, and nothing to sell in the black market towns */
      if (most == 0 && ((strcmp(vda->plr.key1, "A0") != 0 &&
                         strcmp(vda->plr.key1, "Z9") != 0) ||
                        vda->plr.potions == 0)) {
        prfmsg(PSGOAWAY);
        outprf(usrnum);
        clrprf();
        if (!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) {
          usrptr->substt = 200;
          btuinj(usrnum, 240);
        } else {
          usrptr->substt = 110;
        }
        return (usrptr->substt);
      }
      if (most != 0) { /* ask how many to buy    */
        prfmsg(PHOWMANY, vda->plr.potions, l2as(vda->plr.gold), price, most);
        outprf(usrnum);
        clrprf();
        usrptr->substt = 130;
        return (130);
      }
    }
  }
  if (usrptr->substt == 131) { /* the number to buy was typed   */
    count = (int)atol(typed_word);
    if (count <= 0) {
      if (count < 0) {
        scold_jester();
      }
      if (count == 0) {
        prf("\"%s,\" saith the shopkeeper, \"my lady Morgana hast "
            "no time for browsers!\"\n",
            vda->plr.key3); /* the title of the player    */
      }
      if (!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) {
        usrptr->substt = 200;
      } else {
        usrptr->substt = 110;
      }
      prfmsg(HITENTER);
      outprf(usrnum);
      clrprf();
      return (usrptr->substt);
    }
    setmbk(option_msgs);
    if (!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) {
      opt = stgopt(BMPTNBUY);
    } else {
      opt = stgopt(PTIONBUY);
    }
    rstmbk();
    price = (int)atol(opt);
    galfree(opt);
    cost = count * price; /* int product, then long  */
    if (vda->plr.gold < cost) {
      scold_penniless_player();
    } else if (count != 0) {     /* (sic) always true       */
      vda->plr.potions += count; /* the potions bought      */
      vda->plr.status_bits |= 0x200;
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FCYAN);
      }
      strcpy(word, "potions");
      if (vda->plr.potions == 1) {
        word[6] = 0; /* "potion"                */
      }
      prf("Thou hast %u %s in thy possession and thy purse\n", vda->plr.potions,
          word);
      vda->plr.gold -= cost; /* the gold paid           */
      strcpy(word, "pieces");
      if (vda->plr.gold == 1) {
        word[5] = 0; /* "piece"                 */
      }
      prf("containest %s %s of gold.  Fare thee well.\n", l2as(vda->plr.gold),
          word);
      outprf(usrnum);
      clrprf();
      if (!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) {
        usrptr->substt = 200;
      } else {
        usrptr->substt = 110;
      }
      if (count == 0) { /* (sic) never true        */
        btuinj(usrnum, 240);
      }
      return (usrptr->substt);
    }
  }
  /* the King, and a player in A0 or Z9, may sell potions back; in    */
  /* the 130s the test of count is false (it is 1 or more here)       */
  if (usrptr->substt / 10 != 13 ||
      (usrptr->substt / 10 == 13 && count == 0)) { /* (sic)        */
    if ((vda->plr.status_bits & 1) || !strcmp(vda->plr.key1, "A0") ||
        !strcmp(vda->plr.key1, "Z9")) {
      setmbk(option_msgs);
      if (!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) {
        opt = stgopt(BMPTNSEL);
      } else {
        opt = stgopt(PTIONSEL);
      }
      rstmbk();
      price = (int)atol(opt);
      galfree(opt);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLBLUE);
      }
      prfmsg(MORGANA2);
      outprf(usrnum);
      clrprf();
      prfmsg(MORGANA3, vda->plr.key3);
      prf("How many of thy %u ", vda->plr.potions);
      strcpy(word, "potions");
      prf("%s woulds't thou permit\nme to purchase at %d gold pieces "
          "each?\"  ",
          word, price);
      outprf(usrnum);
      clrprf();
      usrptr->substt = 132;
    }
  }
  if (usrptr->substt == 133) { /* the number to sell was typed  */
    count = (int)atol(typed_word);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
      outprf(usrnum);
      clrprf();
    }
    if (count < 0) {
      scold_jester();
      if (!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) {
        usrptr->substt = 200;
      } else {
        usrptr->substt = 110;
      }
      return (usrptr->substt);
    }
    if (count == 0) {
      prfmsg(EVILEYE);
      prfmsg(HITENTER);
      outprf(usrnum);
      clrprf();
      usrptr->substt = 200;
    }
    if (vda->plr.potions < count) { /* more than they have     */
      scold_penniless_player();
      if (!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) {
        usrptr->substt = 200;
      } else {
        usrptr->substt = 110;
      }
      return (usrptr->substt);
    }
    if (count != 0) {
      setmbk(option_msgs);
      if (!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) {
        opt = stgopt(BMPTNSEL);
      } else {
        opt = stgopt(PTIONSEL);
      }
      rstmbk();
      price = (int)atol(opt);
      galfree(opt);
      vda->plr.potions -= count; /* the potions sold        */
      vda->plr.status_bits |= 0x200;
      strcpy(word, "potions");
      if (vda->plr.potions == 1) {
        word[6] = 0; /* "potion"                */
      }
      prf("\"Thou hast %u %s in thy possession.\n", vda->plr.potions, word);
      cost = count * price;
      vda->plr.gold += cost; /* the gold paid to them   */
      prf("Thy purse containest %s pieces of gold.\n"
          "Fare thee well!\"\n",
          l2as(vda->plr.gold));
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FLBLUE);
      }
      prfmsg(MORGANA4);
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
      outprf(usrnum);
      clrprf();
    }
    if (!strcmp(vda->plr.key1, "A0") || !strcmp(vda->plr.key1, "Z9")) {
      usrptr->substt = 200;
    } else {
      usrptr->substt = 110;
    }
  }
  return (usrptr->substt);
}

/*
The Questing menu screen: the menu that the player meets after leaving
Camelot, shown for input state 200.  The routine:
  * works out the moves the player may make in a day (20, or 30 for the
    King) and the moves left (the limit less the moves already used, the
    word moves_used); the moves left are never used afterwards (sic);
  * for a player who is not the King and has moved (more than 2 moves
    used, and the word thugs is not 0), one time in three meets a
    highwayman (when thugs is positive and the county is not of kind 0)
    or a cutpurse (when thugs is negative, the county is of kind 0 and
    the player is not in Camelot);
  * reads the county record of the place the player is at, when the one
    held is not that of the place (the map code, cnty.key0, differs);
  * names the kind of place ("city" or "town", "wasteland", "muck",
    "greenwood", "expanse", "height", by the county's kind word), shows
    the demo notice while the demo flag is set (the test of the demo
    flag is kept exactly as the original), then prints the heading
    lines, the amulets the player carries, the moves used, the potions
    (for a subject, not the King), the knights and the gold;
  * prints the menu: a short prompt line when the flag 2 of status_bits
    is set, otherwise one line for every command the player may use now
    (the letters come from build_questing_prompt).
It sets the input state 250 and returns 0.
Original defects kept: for exactly one potion the routine makes the word
singular but then prints nothing, so a player with one potion is not told
of it; "Thou has an amulet" is the original's text.
*/
STATIC int show_questing_menu(void) {
  char moves[8];     /* moves used, or potions as text       */
  char place[10];    /* the kind of place                    */
  char word[8];      /* "potions" or "pieces", or singular   */
  char commands[22]; /* the letters of the commands allowed  */
  char line[82];     /* a line of text being built           */
  int limit;         /* moves allowed in a day               */
  int left;          /* moves left today                     */

  limit = 20;
  if (vda->plr.status_bits & 1) { /* the King has more moves         */
    limit = 30;
  }
  left = limit - vda->plr.moves_used;
  if (left < 0) {
    left = 0;
  }
  if (vda->plr.thugs != 0 && vda->plr.moves_used > 2 &&
      !(vda->plr.status_bits & 1)) {
    if ((int)(((long)rand() * 3) / 32768L) == 0) { /* one in three  */
      if (vda->plr.thugs > 0 && vda->cnty.kind != 0) {
        highwayman_encounter();
      }
      if (vda->plr.thugs < 0 && vda->cnty.kind == 0 &&
          strcmp(vda->plr.key1, "M5") != 0) {
        cutpurse_encounter();
      }
    }
  }
  if (strcmp(vda->cnty.key0, vda->plr.key1) != 0) {
    find_county_by_code(vda->plr.key1); /* the county of the place */
  }
  if (uacoff(usrnum)->ansifl & 1) {
    prfmsg(ACLRSCR);
    prfmsg(FWHITE);
  } else {
    prf("\n\n\n\n\n\n\n\n");
  }
  outprf(usrnum);
  clrprf();
  switch (vda->cnty.kind) { /* the kind of place              */
    case 0:
      if (strcmp(vda->plr.key1, "M5") != 0) {
        strcpy(place, "town");
      } else {
        strcpy(place, "city");
      }
      break;
    case 1:
      strcpy(place, "wasteland");
      break;
    case 2:
      strcpy(place, "muck");
      break;
    case 3:
      strcpy(place, "greenwood");
      break;
    case 4:
      strcpy(place, "expanse");
      break;
    case 5:
      strcpy(place, "height");
      break;
  }
  if (demo_flag) { /* demo version: the notice         */
    prf(demo_notice);
    outprf(usrnum);
    clrprf();
  }
  sprintf(line, "Thou art at %s in the %s of", vda->plr.key1, place);
  print_centred_line(line);
  sprintf(line, "%s on a quest for adventure and riches!", vda->cnty.key2);
  print_centred_line(line);
  if (vda->plr.status_bits & 0x10) {
    prf("\nThou hast an amulet to ward thee against highwaymen.");
  }
  if (vda->plr.status_bits & 0x20) {
    prf("\nThou has an amulet to ward thee against a cutpurse.");
  }
  if (vda->plr.moves_used >= limit) {
    strcpy(moves, "all");
  } else {
    itoa(vda->plr.moves_used, moves, 10);
  }
  prf("\nThou hast used %s of thy %d moves.  ", moves, limit);
  outprf(usrnum);
  clrprf();
  if (!(vda->plr.status_bits & 1)) { /* a subject, not the King         */
    if (vda->plr.potions == 0) {
      strcpy(moves, "no");
    } else {
      itoa(vda->plr.potions, moves, 10);
    }
    strcpy(word, "potions");
    if (vda->plr.potions == 1) {
      word[6] = 0; /* "potion" (sic: not shown)  */
    } else {
      prf("Thou hast %s %s with thee.", moves, word);
    }
    outprf(usrnum);
    clrprf();
  }
  sprintf(line, "\n%u knight", vda->plr.knights);
  if (vda->plr.knights != 1) {
    strcat(line, "s are ");
  } else {
    strcat(line, " is ");
  }
  strcpy(word, "pieces");
  if (vda->plr.gold == 1) {
    word[5] = 0; /* "piece"                    */
  }
  prf("%sin thy company, and thy purse holds %s %s of gold\n", line,
      l2as(vda->plr.gold), word);
  prf("What wouldst thou do now?\n");
  prfmsg(FWHITE);
  outprf(usrnum);
  clrprf();
  if (vda->plr.status_bits & 2) { /* the short menu: the prompt only */
    build_questing_prompt(1, commands);
  } else {
    build_questing_prompt(0, commands);
    if (strchr(commands, '+')) {
      prf("    (+)  Post a Patrol\n");
    }
    if (strcmp(vda->plr.key1, "M5") == 0) {
      prf("    (E)  Enter the Gates of Camelot\n");
    }
    prf("    (M)  Examine thy Map of Excalibur\n");
    outprf(usrnum);
    if (strchr(commands, 'O')) {
      prf("    (O)  Open your Mail\n");
    }
    if (strchr(commands, 'P')) {
      prf("    (P)  Take a Traveling Potion\n");
    }
    if (strchr(commands, 'K')) {
      prf("    (K)  Kill The DRAGON!\n");
    }
    if (strchr(commands, 'T')) {
      prf("    (T)  Travel (March) to the next Fief\n");
    }
    if (strchr(commands, 'S')) {
      prf("    (S)  Send out a Scout\n");
    }
    prf("    (X)  Exit the Game\n");
    outprf(usrnum);
    if (strchr(commands, 'G')) {
      prf("    (G)  Change thy City's Guard\n");
    }
    if (strchr(commands, 'C')) {
      prf("    (C)  Capture this Fief!\n");
    }
    if (strchr(commands, 'B')) {
      prf("    (B)  Visit the Black Market\n");
    }
    prf("    (D)  Dispatch a Message to a Player\n");
    prf("    (A)  Ask Thy Wise Men for Advice\n");
    outprf(usrnum);
    if (strchr(commands, 'F')) {
      prf("    (F)  Fling the Gauntlet!\n");
    }
    prf("    (?)  Toggle Expert Mode On/Off\n\n");
    prfmsg(225);
    outprf(usrnum);
    clrprf();
  }
  usrptr->substt = 250;
  return (0);
}

/*
The Questing menu's commands: the dispatcher of the letter in cmd_char,
run for input state 250.  It sets the input state 200,
works out the moves left (as show_questing_menu does), reads the county
record of the place and, in a county of kind 0, the city record, then
does the command:
  +  the King's patrol decree (county kind 3 or 5, the King only)
  E  enter Camelot (from Camelot's own place only): state 110, or the
     banishment notice
  O  open the mail (clears the word unk_0xFF first)
  M  the map of Excalibur
  P  take a traveling potion (not the King, with a potion, below 20 moves)
  T  march to the next fief (when moves are left)
  C  capture the fief (a county of kind 0, a stranger's city)
  S  send out a scout (when there are moves left)
  X  exit the game
  G  change the city's guard (the player whose name the city record
     carries, or the King in Camelot)
  D  the mail room
  A  ask the wise men for advice
  ?  toggle the short menu (bit 2 of status_bits)
  W  the warlock's riddle
  K  the dragon (in the county that holds it, with moves left)
  B  the Black Market (in the two end counties)
  F  fling the gauntlet at the named player (county of kind 4)
Any other letter (the default arm) clears the short-menu bit of status_bits,
sets state 200 and injects the status code 240 with btuinj, which runs
the input routine again.  S, K, B, F and W do the same injection when
they cannot be done (W sets state 200 first).  A game error
(game_error) leaves with state 0.
The tests of the commands + T C and G end in an `else { break; }` that
the original's code has (an empty else leaves other jumps); it changes
nothing the player sees.  The routine
ends in a `return;` after the switch for the same reason.
*/
STATIC void questing_menu_command(void) {
  int left; /* moves left today                     */

  usrptr->substt = 200;
  if (vda->plr.status_bits & 1) {
    left = 30 - vda->plr.moves_used;
  } else {
    left = 20 - vda->plr.moves_used;
  }
  find_county_by_code(vda->plr.key1);
  if (vda->cnty.kind == 0) { /* a city: read it               */
    load_city_record(vda->cnty.key1);
  }
  if (game_error != 0) { /* a game error: leave             */
    usrptr->substt = 0;
    return;
  }
  switch (cmd_char) { /* the command letter              */
    case '+':         /* the King's patrol decree */
      if (vda->plr.status_bits & 1) {
        if (vda->cnty.kind == 3 || vda->cnty.kind == 5) {
          if (vda->cnty.knights >= 0) {
            ask_king_patrol_decree();
          } else {
            break;
          }
        }
      }
      break;
    case 'E': /* enter Camelot */
      if (strcmp(vda->plr.key1, "M5") == 0) {
        if (vda->plr.status_bits & 0x100) { /* banished             */
          prf("Thou hast been banished from Camelot and art "
              "forbidden to enter the city!\n");
          outprf(usrnum);
          clrprf();
        } else {
          usrptr->substt = 110;
          btuinj(usrnum, 240);
        }
      }
      break;
    case 'O': /* open the mail */
      vda->plr.unk_0xFF = 0;
      read_mail();
      break;
    case 'M': /* the map */
      show_kingdom_map();
      break;
    case 'P': /* a traveling potion */
      if (vda->plr.status_bits & 1) {
        prfmsg(119);
        outprf(usrnum);
        clrprf();
      } else {
        if (vda->plr.potions != 0) {
          if (vda->plr.moves_used <= 19) {
            travel_by_potion();
          }
        }
      }
      break;
    case 'T': /* march to the next fief */
      if (left != 0) {
        move_on_the_map();
      } else {
        break;
      }
      break;
    case 'C': /* capture the fief */
      if (left != 0) {
        if (vda->cnty.kind == 0) {
          if (strcmp(vda->plr.key4, vda->town.key0) != 0) {
            if (vda->cnty.knights > -1) {
              attack_city();
            } else {
              break;
            }
          }
        }
      }
      break;
    case 'S': /* send out a scout */
      if (left != 0) {
        send_out_scout();
      } else {
        btuinj(usrnum, 240);
      }
      break;
    case 'X': /* exit the game */
      exit_game_save_king();
      break;
    case 'G': /* the city's guard */
      if ((vda->cnty.kind == 0 && strcmp(vda->town.key0, vda->plr.key4) == 0) ||
          ((vda->plr.status_bits & 1) && strcmp(vda->plr.key1, "M5") == 0)) {
        usrptr->substt = 286;
        post_city_guards();
      } else {
        break;
      }
      break;
    case 'D': /* the mail room */
      prompt_for_mail_message();
      break;
    case 'A': /* advice of the wise men */
      ask_for_help_in_camelot();
      break;
    case '?': /* toggle the short menu */
      vda->plr.status_bits ^= 2;
      btuinj(usrnum, 240);
      break;
    case 'W': /* the warlock's riddle */
      if (vda->plr.standing > 3 && strcmp(vda->plr.key1, warlock_place) == 0 &&
          !(vda->plr.status_bits & 0x40)) {
        warlock_riddle_encounter();
      } else {
        usrptr->substt = 200;
        btuinj(usrnum, 240);
      }
      break;
    case 'K': /* the dragon */
      if (vda->cnty.knights == -100 && left != 0) {
        fight_the_dragon();
      } else {
        btuinj(usrnum, 240);
      }
      break;
    case 'B': /* the Black Market */
      if ((strcmp(vda->plr.key1, "A0") == 0 ||
           strcmp(vda->plr.key1, "Z9") == 0) &&
          vda->cnty.knights != -100) {
        show_black_market_menu();
      } else {
        btuinj(usrnum, 240);
      }
      break;
    case 'F': /* fling the gauntlet */
      if (vda->cnty.kind == 4 && strlen(vda->plr2.key4) != 0) {
        meet_named_player();
      } else {
        btuinj(usrnum, 240);
      }
      break;
    default: /* any other letter */
      if (vda->plr.status_bits & 2) {
        vda->plr.status_bits ^= 2;
      }
      usrptr->substt = 200;
      btuinj(usrnum, 240);
      break;
  }
  return;
}

/*
The royal pecking order (Camelot menu command R), a list of the players
ranked by their wealth, ten to a page.  State 165 is the "more" prompt of
the list.  The first call (any other state) remembers the state to go
back to in the word unk_0x266 of the volatile data area, clears the
screen, prints the title and the column heads and the line of the King
(the shared record, at the head of the list), and sets the page counter
(the word unk_0x264) to 1.  Each further call goes on from the player
whose record is in the second player record: the records of the player
file are read by key 2 (the wealth), the ones with the same wealth as
the last one shown are passed over and the next one is found; the page
counter 1 means the start of the list.  A line shows the character's
title and name, a star when the character goes under an alias, the
wealth, where the player is ("In Camelot", "Questing", or the place code
when the viewer is the King) and the number of fiefs (the records of the
town file found for the player's name, counted by reading them one after
the other).  The list stops after ten players and
asks "Continue? Y/n"; at the end of the list the player goes back to the
saved state.
*/
STATIC int list_royal_pecking_order(void) {
  int more;      /* result of the fief count             */
  int* rank;     /* the page counter, unk_0x264          */
  int* back;     /* the state to return to, unk_0x266    */
  char star;     /* '*' when the name is an alias        */
  char found;    /* result of the last Btrieve call      */
  char wrapped;  /* the list has come round to the start */
  long wealth;   /* wealth of the last player shown      */
  char text[14]; /* where the player is                  */
  char name[40]; /* title and name of the player         */
  char fief[38]; /* a city record being counted          */
  int count;     /* number of fiefs of the player        */

  wrapped = 0;
  rank = &vda->unk_0x264;
  back = &vda->unk_0x266;
  if (usrptr->substt != 165) {
    *back = usrptr->substt; /* where to go when the list ends   */
    *rank = 1;              /* the list starts here             */
    usrptr->substt = 165;
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR);
      prfmsg(FLRED);
    }
    print_centred_line("ROYAL PECKING ORDER");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLBLUE);
    }
    prf("\n            PLAYER                  (alias=*)  WEALTH       "
        "SITUATION     FIEFS\n");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FBLUE);
    }
    prf("---------------------------------------   -   --------     "
        "-----------    -----\n");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    outprf(usrnum);
    clrprf();
    sprintf(name, "%s %s", king_rec.key3, king_rec.key4);
    if (strcmp(king_rec.key0, king_rec.key4) != 0) {
      star = '*';
    } else {
      star = ' ';
    }
    if (strcmp(king_rec.key1, "M5") != 0) {
      strcpy(text, "Questing  ");
    } else {
      strcpy(text, "In Camelot");
    }
    prf("%-39.39s   %c   %7s      %s\n", name, star, l2as(king_rec.key2), text);
    outprf(usrnum);
    clrprf();
  }
  setbtv(player_file); /* the player file                      */
  if (*rank == 1) {
    found = qrybtv(NULL, 2, 63); /* the start of the list          */
  } else {
    found = qrybtv(&vda->plr2.key2, 2, 55); /* find the last one shown */
    wealth = vda->plr2.key2;
    strcpy(name, vda->plr2.key0);
    do {
      qnpbtv(56);
      gabbtv(&vda->plr2, absbtv(), 2);
    } while (vda->plr2.key2 == wealth); /* same wealth: skip      */
    qnpbtv(57);
    do {
      gabbtv(&vda->plr2, absbtv(), 2);
      if (strcmp(vda->plr2.key0, name) != 0) {
        found = qnpbtv(57);
      } else {
        wrapped = 1;
      }
    } while (found && !wrapped);
    if (!found) { /* end of the list              */
      rstbtv();
      usrptr->substt = *back;
      if (uacoff(usrnum)->ansifl & 1) {
        prfmsg(FWHITE);
      }
      outprf(usrnum);
      clrprf();
      btuinj(usrnum, 240);
      return (usrptr->substt);
    }
    found = qnpbtv(57);
  }
  *rank = 0;
  while (found && *rank < 10) { /* ten players to a page        */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    outprf(usrnum);
    clrprf();
    gabbtv(&vda->plr2, absbtv(), 2);    /* read the player found        */
    if (!(vda->plr2.status_bits & 1)) { /* (not the King)               */
      sprintf(name, "%s %s", vda->plr2.key3, vda->plr2.key4);
      setbtv(town_file); /* the city file                */
      count = 0;
      for (more = obtbtv(fief, vda->plr2.key4, 0, 5); more;
           more = anpbtv(fief, 6)) {
        count++; /* one more fief                */
      }
      rstbtv();
      if (strcmp(vda->plr2.key0, vda->plr2.key4) != 0) {
        star = '*';
      } else {
        star = ' ';
      }
      if (strcmp(vda->plr2.key1, "M5") != 0) {
        if (vda->plr.status_bits & 1) {
          sprintf(text, "   %s     ", vda->plr2.key1);
        } else {
          strcpy(text, "Questing  ");
        }
      } else {
        strcpy(text, "In Camelot");
      }
      prf("%-39.39s   %c   %7s      %s      %2u\n", name, star,
          l2as(vda->plr2.key2), text, count);
      outprf(usrnum);
      clrprf();
      *rank = *rank + 1;
    }
    found = qnpbtv(57);
  }
  rstbtv();
  if (!found) { /* the last player has been shown */
    usrptr->substt = *back;
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FWHITE);
    }
  } else {
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLCYAN);
    }
    prf("Continue? Y/n  ");
    outprf(usrnum);
    clrprf();
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    outprf(usrnum);
    clrprf();
  }
  return (usrptr->substt);
}

/*
Finds the county record of a place and leaves it in the volatile data
area (vda->cnty).  "where" is the two-character place code, a letter and
a digit ("M5" is the royal city).  The routine uses the user's state word
as a trail of breadcrumbs for the sysop's debugging: it saves the state,
sets it to 952 + 10 * (letter - 'A') + digit before the county file is
selected, to 1952 + the same before the read and to 2952 + the same after
it, and restores the saved state at the end.  A county that is not found
is reported as a game error.
*/
void find_county_by_code(char* where) {
  int oldstate; /* the state word, put back at the end  */
  char found;   /* result of the Btrieve read           */
  char msg[65]; /* the error message                    */

  oldstate = usrptr->substt;
  usrptr->substt = (where[0] - 'A') * 10 + where[1] + 952;
  setbtv(county_file); /* the county file                      */
  usrptr->substt = (where[0] - 'A') * 10 + where[1] + 1952;
  found = obtbtv(&vda->cnty, where, 0, 5);
  rstbtv();
  if (!found) {
    sprintf(msg, "County at %s not found!", where);
    report_game_error(msg);
  }
  usrptr->substt = (where[0] - 'A') * 10 + where[1] + 2952;
  usrptr->substt = oldstate;
}

/*
Dead code (nothing calls it): sends the user in "othusn" the text in the
print buffer as an urgent message, switches the user's output on, sets
the flag bit 2 of that user and prints the message in the module's state
word, if there is one.  Returns 1.
*/
STATIC int send_prfbuf_to_other_user(void) {
  btuxmn(othusn, prfbuf); /* send the text of the print buffer    */
  btuoes(othusn, 1);
#ifdef GCWINNT
  usroff(othusn)->flags |= 2; /* flag bit 2 of the other user         */
#else
  user[othusn].flags |= 2; /* flag bit 2 of the other user         */
#endif
  if (msg_to_show) {
    prfmsg(msg_to_show);
  }
  outprf(usrnum);
  clrprf();
  return (1);
}

/*
The royal vaults (Camelot menu command V), where a player leaves gold
for safe-keeping.  The first call (any state other than 120) clears the
screen, welcomes the player, shows how many gold coins are in the vault
(vault) and in the purse (gold) and asks how many the player wants to
have in the purse when leaving; the state becomes 120.  The answer (the
text in typed_word) must be a number from zero up to the vault and the
purse together, else the scribe refuses ("what?") and the state goes
back to 110.  Otherwise the difference between the purse and the answer
goes into the vault (a negative one takes gold out), bit 0x200 of the
flag word (status_bits) is set, the purse becomes the answer, the new
sums are shown and the state goes back to 110.
*/
STATIC int royal_vault_deposit(void) {
  long amount; /* the gold the player asks to carry    */

  if (usrptr->substt != 120) { /* first call: show the tally   */
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(ACLRSCR);
      prfmsg(FLRED);
      prf("\n\n\n");
    } else {
      prf("\n\n\n\n\n\n\n\n\n\n");
    }
    outprf(usrnum);
    clrprf();
    print_centred_line("WELCOME TO THE ROYAL VAULTS OF CAMELOT");
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    prfmsg(VAULT);
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLBLUE);
    }
    prf("\nA scribe approaches and presents thee\n");
    prf("a tally sheet which reads as follows:\n\n");
    outprf(usrnum);
    clrprf();
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FCYAN);
    }
    prf("%s %s\n\n", vda->plr.key3, vda->plr.key4); /* title, name */
    prf("Thou hast %s gold coins here\n", l2as(vda->plr.vault));
    prf("Thou hast %s gold coins in thy purse\n\n", l2as(vda->plr.gold));
    outprf(usrnum);
    clrprf();
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLYELLOW);
    }
    print_centred_line("How many gold coins dost thou wish to have");
    print_centred_line("in thy purse when thou dost depart?  ");
    usrptr->substt = 120; /* wait for the answer           */
    return (120);
  }
  amount = atol(typed_word); /* the answer the player typed       */
  if (amount < 0 || amount > vda->plr.vault + vda->plr.gold) {
    if (uacoff(usrnum)->ansifl & 1) {
      prfmsg(FLRED);
    }
    prfmsg(STUNNED);
    prf("\n");
    outprf(usrnum);
    clrprf();
    usrptr->substt = 110;
    return (110);
  } else { /* a good answer: move the gold      */
    vda->plr.vault += vda->plr.gold - amount; /* the vault */
    vda->plr.status_bits |= 512;
    vda->plr.gold = amount;
    prf("\nThou hast %s gold coins in thy purse\n", l2as(amount));
    /* show the new sums             */
    prf("and we shall faithfully guard the remaining %s\n",
        l2as(vda->plr.vault));
    prf("in thy best interests.\n\n");
    outprf(usrnum);
    clrprf();
    usrptr->substt = 110;
    return (110);
  }
}

/*
Make war upon the ruler (Camelot menu command W).  The King (bit 1
of status_bits) is told that war upon themselves would be a tragic waste of
resources and is sent back to the menu (state 240).  Any other player is
the challenger: the message record is prepared (the challenger's name and
date, an empty text and the text "A Royal Toady" as the subject), the
challenger's word unk_0xFF is cleared and they are told that they are bold.
The county of the royal city "M5" and the city in it are read, the shared
record (the ruler's) is copied into the second player record, the words
unk_0x264 and unk_0x266 are cleared and the fight (the war routine of the
travel file) starts.
*/
STATIC void make_war_on_ruler(void) {
  if (vda->plr.status_bits & 1) { /* the King                   */
    prf("\nYour Majesty, war upon thyself would be a tragic waste of "
        "resources!\n\n");
    btuinj(usrnum, 240);
    return;
  }
  strcpy(vda->msg.key0, king_rec.key4); /* the player's name     */
  /* the date              */
  strcpy(vda->msg.sent_date, vda->plr.last_played);
  strcpy(vda->msg.title, "");
  strcpy(vda->msg.key1, "A Royal Toady");
  vda->plr.unk_0xFF = 0;
  prf("Thou art bold, m'%s.  May God have mercy upon thy soul!\n",
      vda->plr.key3);
  outprf(usrnum);
  clrprf();
  find_county_by_code("M5"); /* the royal county          */
  load_city_record(vda->cnty.key1);
  vda->plr2 = king_rec;
  vda->unk_0x264 = vda->unk_0x266 = 0;
  ask_knights_to_risk();
}

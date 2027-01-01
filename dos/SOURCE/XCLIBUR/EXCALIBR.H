/***************************************************************************
 *                                                                         *
 *   EXCALIBR.H                                                            *
 *                                                                         *
 *   Excalibur!, a module for The Major BBS.  The module is built from     *
 *   three source files: XCLIBUR (the start-up, the input routine and the  *
 *   Camelot menus, courts and map; it owns the shared variables),         *
 *   XCLTRAVL (travel, battles, cities, scouts and the dragon) and         *
 *   XCLTAXES (the Taxman, the daily maintenance and the registration      *
 *   keyword check).  This header holds what they share: the record        *
 *   layouts of the Btrieve files, the variables that more than one file   *
 *   uses and the prototypes of every function that is called from         *
 *   another file.  The player and the message record, which the player    *
 *   editor and the message reader read too, are in ..\SHARED\XCLRECS.H,   *
 *   which this header includes.                                           *
 *                                                                         *
 *   The record layouts name every member for what the code does with it.  *
 *   Six members keep a name made from their offset (unk_0xNN): scratch    *
 *   words that many input states use for unrelated things (two of them    *
 *   in the player record of XCLRECS.H), a word that is only ever          *
 *   cleared, and two bytes of padding; the comment of each says what is   *
 *   known.  The size of a table or buffer is the span up to the next      *
 *   shared variable, an upper bound.  The prototypes take their argument  *
 *   counts and types from the way the functions are called.               *
 *                                                                         *
 *   The one function the module exports, init__xclibur, is declared       *
 *   EXPORT.                                                               *
 *                                                                         *
 *   Include order for the C files: "gcomm.h", "majorbbs.h", "excalibr.h", *
 *   "xclibrsa.h", "xclibur.h" (the last two are the message headers).     *
 *   XCLIBUR.C defines XCLIBUR_OWNER before this include and defines the   *
 *   shared variables itself.                                              *
 *                                                                         *
 ***************************************************************************/

#ifndef EXCALIBR_H
#define EXCALIBR_H

/*--- records --------------------------------------------------------------*/

/* the player record (struct player, XCLPLYRS.DAT) and the message record */
/* (struct xmsg, XCLMSGS.DAT), which the two utilities read too           */
#include "xclrecs.h"

/*
The record of XCLCITYS.DAT (record length 38, TOWNFILE, opened at 2:00C2).
A copy lives in the volatile data area, its member town (+0x23E).
*/
#ifdef GCWINNT
#pragma pack(push, 1)
#endif
struct city {
  char key0[30];          /* key 0 (+0x00): the city's name            */
                          /*   (string 30, duplicates)                 */
  xcl_i16 daily_taxes;    /* the city's daily taxes in GPs (+0x1E)     */
  xcl_u16 coffers;        /* the gold held by the city (+0x20)         */
  xcl_u16 flag_bits;      /* bit flags of the city (+0x22)             */
  xcl_i16 key1;           /* key 1 (+0x24): the city number            */
                          /*   (integer 2)                             */
};

/*
The record of XCLCNTYS.DAT (record length 30, CNTYFILE, opened at 2:00F5).
A copy lives in the volatile data area, its member cnty (+0x220): its kind
(+0x15) is read there at 32 places and its map code key0 (+0x1B) at 11,
43 in all: the source (vda->cnty, vp->cnty) and the compiled code have
the same accesses.
*/
struct county {
  char key2[21]; /* key 2 (+0x00): the county's name (string  */
                 /*   21), for example "Miasma Marsh" or      */
                 /*   "Nottingham"                            */
  xcl_i16 kind;  /* kind of place (+0x15):                    */
                 /*   0 city, 1-5 country                     */
  xcl_i16 knights; /* the county's guard knights (+0x17)      */
  xcl_i16 key1;  /* key 1 (+0x19): a city number (integer 2,  */
                 /*   with null): 54 in the record            */
                 /*   "Nottingham", 0 in "Miasma Marsh"; 54   */
                 /*   is the key 1 of the first city record   */
  char key0[3];  /* key 0 (+0x1B): the county's map code      */
                 /*   (string 3), a letter and a digit ("A0", */
                 /*   "A2"); its digit in the volatile data   */
                 /*   area, cnty.key0[1] (+0x23C), indexes    */
                 /*   the player's long table (2:37E5)        */
};

/*
The record of XCLBOOK.DAT (record length 1367, BOOKFILE, opened at 2:0190).
The four keys are key3 (+0x00, 1 byte), key2 (+0x01, 9 bytes), key0 (+0x13,
30 bytes) and key1 (+0x31, 30 bytes); three texts of 401 bytes follow the
keys and a text of 81 bytes ends the record. The code keeps it in function
locals only.
*/
struct court {
  char key3;           /* key 3 (+0x00): a one-character code       */
                       /*   (string 1, duplicates, modifiable),     */
                       /*   assigned at 9 places and tested at 11   */
  char key2[9];        /* key 2 (+0x01): a text of up to 8          */
                       /*   characters (string 9, duplicates)       */
  char title[9];       /* the plaintiff's title (+0x0A)             */
  char key0[30];       /* key 0 (+0x13): a name of 30 characters    */
                       /*   (string 30, unique)                     */
  char key1[30];       /* key 1 (+0x31): a name of 30 characters    */
                       /*   (string 30, unique)                     */
  char complaint[401]; /* what the plaintiff said (+0x4F)           */
  char defence[401];   /* what the defendant said (+0x1E0)          */
  char statement[401]; /* the ruler's statement (+0x371)            */
  xcl_i16 guilty_votes;   /* the votes of guilty (+0x502)           */
  xcl_i16 innocent_votes; /* the votes of innocent (+0x504)         */
  char verdict[81];    /* the verdict text, 80 characters (+0x506)  */
};

/*
The record of XCLPNLTY.DAT (record length 42, PNLTYFIL, opened at 2:01C4).
*/
struct penalty {
  char key0[30];    /* key 0 (+0x00): a name of 30 characters    */
                    /*   (string 30, duplicates)                 */
  char set_date[9]; /* the date the penalty was set (+0x1E)      */
  char kind;        /* the kind of penalty, a letter (+0x27)     */
  xcl_i16 days;     /* the days still to run (+0x28)             */
};

/*
The record of XCLNEWS.DAT (record length 165, NEWSFILE, opened at 2:01F7).
*/
struct news {
  long key0;      /* key 0 (+0x00): a running number           */
                  /*   (integer 4), added to with add/adc      */
                  /*   pairs                                   */
  char line[161]; /* the news line, 160 characters (+0x04)     */
};
#ifdef GCWINNT
#pragma pack(pop)
#endif

/*
The per-user volatile data area, reached through vdaptr (dclvda(1181) at
2:021D, 1,181 bytes per user): two player records (the user's own and a
second one for the other party), then copies of the county, city and
message records that the Btrieve calls read and write in place, with a few
working words and texts between. Every offset the code reaches through
vdaptr falls inside one of these members.
*/
struct vdarec {
  struct player plr;   /* the user's own player record (+0x00), its */
                       /*   keys the first fields: copied to and    */
                       /*   from the shared copy king_rec (2:03B5,  */
                       /*   2:6580)                                 */
  struct player plr2;  /* a second player record (+0x110): the      */
                       /*   other player of a fight or court case   */
                       /*   (Btrieve DATAFILE reads land here:      */
                       /*   GABBTV, OBTBTV, ANPBTV at 2:1BC9-1BCE;  */
                       /*   4:263C takes a pointer to either)       */
  struct county cnty;  /* the county record (+0x220) of the place   */
                       /*   the player stands in: read by key 0     */
                       /*   (the map code) with OBTBTV/GABBTV on    */
                       /*   CNTYFILE (2:EEE7 sets key0)             */
  struct city town;    /* the city record (+0x23E): read from       */
                       /*   TOWNFILE with OBTBTV by its city        */
                       /*   number, town.key1 (+0x262), at 2:7691   */
  int unk_0x264;       /* scratch word (+0x264): own knights slain  */
                       /*   in a battle, rounds won in a duel, the  */
                       /*   page of the pecking order; added to     */
                       /*   unk_0x266 (2:4CB1)                      */
  int unk_0x266;       /* scratch word (+0x266): enemies slain, the */
                       /*   rounds fought in a duel, a state to     */
                       /*   return to (states 113 and 165)          */
  int unk_0x268;       /* a word (+0x268) cleared with              */
                       /*   sentence_kind when a court case ends    */
                       /*   (2:1631, 2:1908) and never read         */
  int sentence_kind;   /* the court's sentence kind kept (+0x26A)   */
  char unk_0x26C[2];   /* not used by the code (+0x26C): padding    */
                       /*   between the words and the text          */
  char saved_name[40]; /* a character name put aside (+0x26E)       */
  char duel_kind[40];  /* the kind of duel (+0x296): "J" a joust,   */
                       /*   empty on foot                           */
  struct xmsg msg;     /* the message record (+0x2BE) of the mail   */
                       /*   being read or written (MSGFILE:         */
                       /*   ANPBTV/OBTBTV with vda->msg as the      */
                       /*   record)                                 */
};

/* the volatile data area of the current user, as the code reaches it */
#define vda ((struct vdarec*)vdaptr)

/*--- variables the objects share ---------------------------------------*/

/* data segment 5: XCLIBUR defines XCLIBUR_OWNER before this include */
#ifndef XCLIBUR_OWNER

/*
5:003D: the shared copy of the player record (272 bytes, struct
player): the King's record, read from DATAFILE by obtbtv at 2:0296.  The
input routine copies it INTO the user's own record (vda->plr) at 2:03B5
when bit 1 of that record's status_bits is set, and copies the user's record
back into it at 2:6580 when the user-IDs agree; 4:263C refreshes it when
it saves the same player.  XCLTRAVL and XCLTAXES read it by address.
*/
extern struct player king_rec;

/*
5:0151: the first character of the word typed (typed_word[0]; 0 for a
cycle poll), set by the input routine; XCLTRAVL stores it at 3:1BA9 and
compares it with '2' at 3:1BAD (the answer to the captain).
*/
extern int typed_char;

/*
5:0153: the first word the user typed (80 characters and the NUL), copied
from margv[0] by the input routine; XCLTRAVL converts it with
atol at 3:18A2 in input state 287, and the states copy it into records.
*/
extern char typed_word[81];

/*
5:01A4: the map place where the warlock can be met: a random letter A-Z
and digit 0-9 and the NUL that 2:0B08, 2:0B2D and 2:0B30 store (3 bytes).
It is the %s of the "type W" travel hint at 3:0EEF, and the command W is
offered at the player's place when it equals this.
*/
extern char warlock_place[3];

/*
5:01A9: the module number returned by register_module (2:003B),
compared with usrptr->state in the hangup routine (2:81E0).
*/
extern int module_num;

/*
5:0252: the command letter typed, in upper case (a blank when none):
2:04A7 tests it for 'X'; XCLTRAVL uses it at 10 places: 5 compare it with
the letters of its menus, 5 take it as a number (the weapons duel turns the
typed digit '1' to '3' into 0 to 2).
*/
extern int cmd_char;

/*
5:025A: a credit amount: when not zero XCLTRAVL deducts it from the
user with dedcrd (3:5911, 3:5903).
*/
extern int flat_rate;

/*
5:025E: the game error flag: set to 1 by the "Excalibur! Error" report
(3:1068); the input routine then sends the user out of the game.  1 use
in XCLTRAVL.
*/
extern int game_error;

/*
5:0260: the dragon's gold (a long): shown with message GETHOARD, added to
the player's gold (vda->plr.gold) when the dragon is slain and cleared
(3:871E-8775); the gold of a player who loses to the dragon is added to
it.
*/
extern long dragon_hoard;

/*
5:0264: the map code of the dragon's county (the county with -100
knights), a letter A-Z and a digit and the NUL; the midnight clean-up
finds it and moves the dragon (4:131C-13A8) away from "M5" (4:13B8).
*/
extern char dragon_place[3];

/*
5:0267: the demo flag, 1 = demo (unsigned char): set by the
registration keyword check in the input routine (2:05EA, 2:05F1) and in
the maintenance (4:0C6C, 4:0C79).
*/
extern unsigned char demo_flag;

#ifdef GCWINNT
extern HMCVFILE option_msgs;
extern HMCVFILE game_msgs;
#else
/*
5:0268: the XCLIBRSA.MCV message block (opnmsg at 2:005D), the options
file, setmbk argument.
*/
extern FILE* option_msgs;

/*
5:026C: the XCLIBUR.MCV message block (opnmsg at 2:004A), the game
texts, setmbk argument.
*/
extern FILE* game_msgs;
#endif

/*
5:0270: the Btrieve file pointer of the NEWSFILE file (opened with
opnbtv at 2:0200, record length 165).
*/
extern BTVFILE* news_file;

/*
5:0274: the Btrieve file pointer of the PNLTYFIL file (opened with
opnbtv at 2:01CC, record length 42).
*/
extern BTVFILE* penalty_file;

/*
5:0278: the Btrieve file pointer of the BOOKFILE file (opened with
opnbtv at 2:0199, record length 1367).
*/
extern BTVFILE* book_file;

/*
5:027C: the Btrieve file pointer of the MSGFILE file (opened with
opnbtv at 2:0165, record length 479).
*/
extern BTVFILE* msg_file;

/*
5:0280: the Btrieve file pointer of the CNTYFILE file (opened with
opnbtv at 2:00FD, record length 30).
*/
extern BTVFILE* county_file;

/*
5:0284: the Btrieve file pointer of the TOWNFILE file (opened with
opnbtv at 2:00CA, record length 38).
*/
extern BTVFILE* town_file;

/*
5:0288: the Btrieve file pointer of the DATAFILE file (opened with
opnbtv at 2:0131, record length 272).
*/
extern BTVFILE* player_file;

#endif

/*--- XCLIBUR (code segment 2, 6 public functions) -------------------------*/

void EXPORT init__xclibur(void);            /* 2:0000 */
int date_text_to_day_number(char* date);    /* 2:6DD6 */
void load_city_record(int city);            /* 2:7691 */
void visit_city(void);                      /* 2:8568 */
int show_status_and_pay_wages(char newday); /* 2:BB03 */
void find_county_by_code(char* where);      /* 2:EEE7 */

/*--- XCLTRAVL (code segment 3, 36 public functions) -----------------------*/

void highwayman_encounter(void);                              /* 3:0000 */
void beggar_encounter(void);                                  /* 3:09A9 */
void show_black_market_menu(void);                            /* 3:0F9F */
void report_game_error(char* what);                           /* 3:1046 */
void scold_penniless_player(void);                            /* 3:10D8 */
void attack_city(void);                                       /* 3:1133 */
void close_court_case(char* name, char* verdict, int keynum); /* 3:14F2 */
void print_centred_line(char* text);                          /* 3:15AB */
void post_city_guards(void);                                  /* 3:16AF */
void arrive_at_map_place(char carried);                       /* 3:1C83 */
void cutpurse_encounter(void);                                /* 3:29B8 */
void plains_duel_for_stakes(void);                            /* 3:2FA7 */
void resolve_city_battle_round(void);                         /* 3:4702 */
void check_new_day_on_logon(void);                            /* 3:57BB */
int load_other_player(char* key, int keynum);                 /* 3:59D2 */
void ask_for_help_in_camelot(void);                           /* 3:5CBE */
void hire_knights(void);                                      /* 3:5E6D */
void show_hit_enter_prompt(void);                             /* 3:623A */
void ask_knights_to_risk(void);                               /* 3:6284 */
void ask_kill_or_spare(void);                                 /* 3:680A */
void read_mail(void);                                         /* 3:6D07 */
void store_mail_message(void);                                /* 3:71E0 */
void ask_king_patrol_decree(void);                            /* 3:72A6 */
void read_town_crier_news(void);                              /* 3:7308 */
void meet_named_player(void);                                 /* 3:747F */
void show_run_or_fight_prompt(void);                          /* 3:7644 */
void send_out_scout(void);                                    /* 3:7662 */
void sell_knights(void);                                      /* 3:7E0E */
/* 3:8380 */
void record_penalty(char* char_name, int* amount, char penalty_kind);
void fight_the_dragon(void);             /* 3:83F7 */
void travel_by_potion(void);             /* 3:89F9 */
void move_on_the_map(void);              /* 3:8E3D */
void save_city_record(xcl_i16* city_num); /* 3:92E4 */
void save_county_record(char* map_code); /* 3:94EA */
void scold_jester(void);                 /* 3:965F */
void warlock_riddle_encounter(void);     /* 3:96EA */

/*--- XCLTAXES (code segment 4, 6 public functions) ------------------------*/

void taxman_collects_tax(void);              /* 4:0000 */
void xclibur_midnight_cleanup(void);         /* 4:0AA3 */
void kings_court_session(void);              /* 4:197C */
void prompt_king_tax_rate(void);             /* 4:22E5 */
int check_registration_key(char* key);       /* 4:23D5 */
void save_player_record(struct player* plr); /* 4:263C */

#endif

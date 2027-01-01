/***************************************************************************
 *                                                                         *
 *   XCLRECS.H                                                             *
 *                                                                         *
 *   The records of the game files that more than one program of           *
 *   Excalibur! reads: the player record of XCLPLYRS.DAT (the game module  *
 *   and the player editor XCLPLEDT) and the message record of XCLMSGS.DAT *
 *   (the game module and the message reader XCLRDMSG).  EXCALIBR.H,       *
 *   XCLPLEDT.H and XCLRDMSG.H include it.  Each member is named for what  *
 *   the code does with it; its offset in the record follows in            *
 *   parentheses.                                                          *
 *                                                                         *
 **************************************************************************/

#ifndef XCLRECS_H
#define XCLRECS_H

#ifdef GCWINNT
#pragma pack(push, 1)
typedef short xcl_i16;
typedef unsigned short xcl_u16;
#else
typedef int xcl_i16;
typedef unsigned int xcl_u16;
#endif

/*
The record of the player file XCLPLYRS.DAT (record length 272 (0x110)),
one per player; the members cover the whole record with no gap.  The five
keys of the file keep their key names; the other members are named for
what the game does with them.
The game module opens the file as DATAFILE when it starts.  Its shared
copy of the record is the variable king_rec, and the volatile data area of
every user begins with two of them (struct vdarec): the user's own record
and a second one for the other party of a fight or a court case.  The
player editor reads the records one after the other into player_rec and
shows 18 members as numbered fields: 1 key0 "User ID", 2 key4 "Gamename",
3 key2 "Wealth", 4 key1 "Location", 5 key3 "Title", 6 gold "Purse", 7
vault "Vault", 8 moves_used "Moves Today", 9 last_played "Date", 10
knights "Retinue", 11 potions "Potions", 12 standing "Good Deeds", 13
status_bits "Flags", 14 jousts_used "Jousts Today", 15 joust_losses
"Defeats", 16 thugs "Thugs", 17 other_party "Thugsender", 18 taunt
"Thugtaunt".
Bits of status_bits: 0x0001 the King or Queen, 0x000C a heat counter in
the desert, 0x0010 and 0x0020 an amulet against highwaymen and against
cutpurses, 0x0040 has been to the lair, 0x0080 confined and 0x0100
banished by the court, 0x0200 save the record and rate it again, 0x0400
the menu has been seen, 0x0800 a man (Lord or King), 0x4000 the old man
has been met, 0x8000 the beggar has been met.
The stand-in King's record is shipped in the release's player file and is a
record the demonstration check of input state 0 uses; the editor shows 0 for
two of its members and does not change nine of them.
Two members are scratch words that the game's input states reuse for
unrelated things and keep unk_0xNN; neither utility reads or writes them:
unk_0xFF (a count or a number kept between two input states: knights taken
on a trip, steps right in the maze, mail messages read, the fine, the
guilty percentage of a court case), unk_0x103 (a loop counter, the maze
moves used (10 allowed), a state to return to, 1 = carried, a bit per
joust result seen).
*/
struct player {
  char key0[30];             /* key 0 (+0x00): the player's user-ID       */
                             /*   (string 30, unique)                     */
  char key1[3];              /* key 1 (+0x1E): where the player is on the */
                             /*   map (string 3, duplicates): a letter, a */
                             /*   digit, NUL ("M5" is Camelot, the King's */
                             /*   place); letter and digit are compared   */
                             /*   and counted separately                  */
  long key2;                 /* key 2 (+0x21): the player's rating,       */
                             /*   "wealth" (integer 4, duplicates),       */
                             /*   worked out as knights * 20 + gold +     */
                             /*   vault + potions * 25 when the game      */
                             /*   saves the record                        */
  char key3[9];              /* key 3 (+0x25): the title text (string 9,  */
                             /*   duplicates), "King" in the King's       */
                             /*   record                                  */
  char key4[30];             /* key 4 (+0x2E): the character's name       */
                             /*   (string 30, duplicates); the King's     */
                             /*   record holds a stand-in name            */
  char last_played[9];       /* the date of the last session (+0x4C)      */
  xcl_u16 knights;           /* the knights in the retinue (+0x55)        */
  xcl_u16 potions;           /* the potions carried (+0x57)               */
  xcl_i16 standing;          /* the player's standing, a score, "good     */
                             /*   deeds" (+0x59)                          */
  xcl_u16 status_bits;       /* bit flags of the player (+0x5B), listed   */
                             /*   in the note above                       */
  xcl_u16 moves_used;        /* the moves used today (+0x5D)              */
  xcl_u16 jousts_used;       /* the jousts fought today (+0x5F)           */
  xcl_u16 joust_losses;      /* the jousts lost in a row (+0x61)          */
  long gold;                 /* the gold in the purse (+0x63)             */
  xcl_i16 thugs;             /* the highwaymen ("thugs") hired against    */
                             /*   the player (+0x67)                      */
  char other_party[30];      /* the name of the other party (+0x69): who  */
                             /*   sent the thugs, whom a message goes to  */
  char taunt[76];            /* the text of the contract's taunt (+0x87)  */
  long vault;                /* the gold in the royal vault (+0xD3)       */
  long map_seen[10];         /* the places seen on the map, a bit each    */
                             /*   (+0xD7)                                 */
  xcl_i16 unk_0xFF;          /* scratch word of the game's input states   */
                             /*   (+0xFF), see the note above             */
  xcl_i16 voters;            /* the number of voters of a case (+0x101)   */
  xcl_i16 unk_0x103;         /* scratch word of the game's input states   */
                             /*   (+0x103), see the note above            */
  char typed_text[11];       /* a text typed, kept between input states   */
                             /*   (+0x105)                                */
};

/*
The record of the message file XCLMSGS.DAT (record length 479), a
message that one character of the game sent to another.  The game module
opens the file as MSGFILE when it starts and keeps the message being read
or written in the volatile data area (struct vdarec).  The message reader
reads the records one after the other into message_rec and shows five of
the members: the addressee and the date, the text, and the sender's title
and name.
*/
struct xmsg {
  char key0[30];     /* key 0 (+0x00): the addressee's name       */
                     /*   (string 30, duplicates)                 */
  char sent_date[9]; /* the date the message was sent (+0x1E)     */
  char body[401];    /* the message text, 400 characters (+0x27)  */
  char title[9];     /* the sender's title (+0x1B8)               */
  char key1[30];     /* key 1 (+0x1C1): the sender's name (string */
                     /*   30, duplicates)                         */
};

#ifdef GCWINNT
#pragma pack(pop)
#endif

#endif /* XCLRECS_H */

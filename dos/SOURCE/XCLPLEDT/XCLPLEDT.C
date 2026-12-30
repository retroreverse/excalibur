/***************************************************************************
 *                                                                         *
 *   XCLPLEDT.C                                                            *
 *                                                                         *
 *   Excalibur! player editor.  The program reads the records of the       *
 *   game's player file XCLPLYRS.DAT one after the other through the       *
 *   Btrieve record manager, shows each one on the screen as 18 numbered   *
 *   fields and lets the sysop change a field, delete the record or go on  *
 *   to the next one, until the end of the file is reached.                *
 *                                                                         *
 *   The original's file names are not known; XCLPLEDT.C is a chosen name. *
 *                                                                         *
 **************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <ctype.h>
#include "xclpledt.h"

#define STATIC static /* file-local function (as in the SDK)  */

STATIC int edit_player_file(void);   /* the record loop                      */
STATIC int show_player_record(void); /* shows the record, asks what next     */
STATIC int edit_player_record(void); /* the record editor                    */

/*
The program has no initialised variables: the data segment from 00AE to
162E holds only the text literals of the functions, in the order in which
they are first used.  Its six variables are uninitialised, so they stand in
the uninitialised part (_BSS, DGROUP 19D8-1E56).  The compiler lays
uninitialised variables out in the reverse of the order in which they are
defined, so they are defined here from the highest address down.
*/
struct stat_buf stat_buffer; /* 1BAE  stat buffer, 680 bytes          */
struct player player_rec;    /* 1A9E  the record being edited, 272    */
char pos_block[128];         /* 1A1E  position block of the open file */
char file_path[38];          /* 19F8  file path typed at the prompt   */
char key_buffer[30];         /* 19DA  key buffer                      */
int data_length;             /* 19D8  data length passed to BTRV      */

/*
The program's start.  Draws the title logo and a box of explanation in
ANSI colours (the screen driver on the sysop's console must understand ANSI
escape sequences, as the BBS's own screens do), waits for a key and quits
on Q.  Anything else starts the record loop.  If the loop cannot open the
player file the program shows an error and ends; otherwise it says it is
done.  Either way it leaves the console in white on black.
Original address: 0000:0457.
*/
void main(void) /* program entry, called from c0        */
{
  char key;

  /* yellow text on blue, then clear the screen */
  printf("\033[1;33m"); /* ESC[1;33m  bright yellow     */
  printf("\033[44m\n"); /* ESC[44m    blue background   */
  clrscr();
  /*
  The logo.  It is drawn in slices.  Each slice but the first starts with
  ESC[u (go back to the saved cursor position) and ends with ESC[s (save
  the position), so that the next slice continues at the same spot.  The
  codes inside are colour changes (ESC[0;30;44m, ESC[1;37;40m, ESC[40m,
  ESC[44m: black or white on blue or black) and the bytes \334, \335, \333
  and \337 (octal) are the PC block characters (lower half, left half, full
  and upper half blocks) that make the letters.  The bytes are the
  original's, copied as they stand.
  */
  printf(
      "\033[40m\033[2J\033[44m                                   "
      "                       \033[40m\033[s");
  printf(
      "\033[u\033[44m                                       \033["
      "0;1m\334\334\334\334\033[0;30;44m\335\033[40m\033[s");
  printf(
      "\033[u\033[1;37;40m\334\033[44m  \033[40m\334\033[0;30;44m"
      "\335\033[1;37;40m\334\334\334\334\033[0;30;44m\335\033[40m"
      "\033[s");
  printf(
      "\033[u\033[1;37;40m\334\334\334\334\033[0;30;44m\335\033[1"
      ";37;40m\334\033[0;30;44m\335   \033[1;37;40m\334\334\334"
      "\033[44m \033[40m\033[s");
  printf(
      "\033[u\033[40m\334\334\334\033[44m  \033[40m\334\033[44m  "
      "\033[40m\334\033[0;30;44m\335\033[1;37;40m\334\334\334\334"
      "\033[0;30;44m\033[40m\033[s");
  printf(
      "\033[u\033[44m\335 \033[1;37;40m\334\033[0;30;44m\335     "
      "                            \033[40m\033[s");
  printf(
      "\033[u\033[1;37;40m\333\334\033[44m   \033[40m\337\334\334"
      "\337\033[0;30;44m\335\033[1;37;40m\333\033[44m    \033[40m"
      "\333\334\334\333\033[s");
  printf(
      "\033[u\033[0;30;44m\335\033[1;37;40m\333\033[0;30;44m\335 "
      "   \033[1;37;40m\333\033[0;30;44m\335 \033[40m\033[s");
  printf(
      "\033[u\033[1;37;40m\333\334\333\334\033[0;30;44m\335\033[1"
      ";37;40m\333\033[44m  \033[40m\333\033[0;30;44m\335\033[40m"
      "\033[s");
  printf(
      "\033[u\033[1;37;40m\333\334\334\333\033[0;30;44m\335 \033["
      "1;37;40m\333\033[0;30;44m\335                     \033[40m"
      "\033[s");
  printf(
      "\033[u\033[44m            \033[1;37;40m\333\334\334\334"
      "\033[0;30;44m\335\033[1;37;40m\333\033[44m  \033[40m\333"
      "\033[s");
  printf(
      "\033[u\033[0;30;44m\335\033[1;37;40m\333\334\334\334\033[0"
      ";30;44m\335\033[1;37;40m\333\033[44m  \033[40m\333\033[s");
  printf(
      "\033[u\033[0;30;44m\335\033[1;37;40m\333\334\334\334\033[4"
      "4m \033[40m\334\333\334\033[44m \033[40m\333\334\334\333"
      "\033[0;30;44m\335\033[40m\033[s");
  printf(
      "\033[u\033[1;37;40m\333\334\334\333\033[0;30;44m\335\033[1"
      ";37;40m\333\033[44m \033[40m\333\334\033[0;30;44m\335 \033"
      "[40m\033[s");
  printf(
      "\033[u\033[1;37;40m\334\033[0;30;44m\335                  "
      "                             \033[40m\033[s");
  printf(
      "\033[u\033[44m                                            "
      "                    \033[40m\033[s");
  printf("\033[1;33m"); /* back to yellow on blue       */
  printf("\033[44m\n");
  printf("\033[1A"); /* ESC[1A  up one line          */
  /* the box of text under the logo (\261 octal is the shaded block) */
  puts(
      " \261\261\261\261\261\261\261\261\261\261\261\261\261\261"
      "\261\261\261\261\261\261\261\261\261\261\261\261\261\261"
      "\261\261\261\261\261\261\261\261\261\261\261\261\261\261"
      "\261\261\261\261\261\261\261\261\261\261\261\261\261\261"
      "\261\261\261\261\261\261\261\261\261\261\261\261\261\261"
      "\261\261\261\261\261");
  puts(
      " \261 This program will read entries from the Excalibur! p"
      "layer file and      \261");
  puts(
      " \261 display them on the screen, allowing you to edit the"
      "m if desired, until \261");
  puts(
      " \261 the end of the file is reached.  Press Enter to cont"
      "inue, or Q to quit. \261");
  puts(
      " \261\261\261\261\261\261\261\261\261\261\261\261\261\261"
      "\261\261\261\261\261\261\261\261\261\261\261\261\261\261"
      "\261\261\261\261\261\261\261\261\261\261\261\261\261\261"
      "\261\261\261\261\261\261\261\261\261\261\261\261\261\261"
      "\261\261\261\261\261\261\261\261\261\261\261\261\261\261"
      "\261\261\261\261\261");
  /* wait for a key: Enter goes on, Q quits */
  key = toupper(getche());
  if (key == 'Q') {
    exit(0);
  }
  /* run the record loop; -1 means the player file could not be opened */
  if (edit_player_file() == -1) {
    clrscr();
    gotoxy(30, 3);
    textcolor(140); /* 140 = 12+128: blinking light red */
    cputs("Cannot open XCLPLYRS.DAT!");
    gotoxy(24, 4);
    textcolor(14); /* yellow                           */
    cputs("Press any key to exit the program.");
    getch();
    printf("\033[37m"); /* ESC[37m  white text again        */
    printf("\033[40m"); /* ESC[40m  black background        */
    exit(0);
  }
  clrscr();
  textcolor(14);
  cputs("End of program.");
  printf("\033[37m"); /* leave the console white on black */
  printf("\033[40m");
}

/*
The record loop.  Asks for the path of the player file (an empty answer
takes the default \bbsv6\xclibr!\xclplyrs.dat), opens it through Btrieve,
asks for its statistics and then goes through the records from the first to
the last.  Each record is shown as 18 numbered fields and the sysop is asked
"Any changes?": Q ends the loop, N goes on to the next record, anything else
calls the record editor, whose non-zero answer also ends the loop.  Finally
the file is closed.  Returns -1 if the file could not be opened, otherwise 0
(also when the statistics could not be read, and when the close failed: that
case shows an error and waits for a key first).
The screen shown here is the same as show_player_record() draws, with its
own copy of the texts; the field numbers are the ones the editor asks for.
Original address: 0000:05CE.
*/
STATIC int edit_player_file(void) /* go through the player file           */
{
  char status;  /* the Btrieve status of a call         */
  char changed; /* the editor's answer                  */
  char key;     /* the key typed at the question        */

  puts("Enter path\\file (default: \\bbsv6\\xclibr!\\xclplyrs.dat)\n");
  /* (sic) gets() has no length limit; the path holds 37 characters */
  gets(file_path);
  if (strcmp(file_path, "") == 0) {
    strcpy(file_path, "\\bbsv6\\xclibr!\\xclplyrs.dat");
  }
  /* open the file (operation 0); the path is its key buffer */
  status = BTRV(0, pos_block, (char*)&player_rec, &data_length, file_path, 0);
  if (status != 0) {
    printf("Error %d opening file!\n", status);
    return (-1);
  }
  /* ask for the file's statistics (operation 15) */
  data_length = 680;
  status =
      BTRV(15, pos_block, (char*)&stat_buffer, &data_length, key_buffer, 0);
  if (status != 0) {
    /* (sic) the file stays open: this return does not close it */
    printf("Error retrieving stats: stat=%d\n", status);
    return (0);
  }
  printf("Records: %ld   Pagesize: %d   Record Length: %d\n", stat_buffer.nrecs,
         stat_buffer.pagesize, stat_buffer.reclen);
  puts("Hit a key...");
  getch();
  /* from here on the buffer holds one player record */
  data_length = 272; /* sizeof(struct player)               */
  file_path[0] = 0;  /* the close below is given an empty   */
  changed = 0;       /* path as its key buffer              */
  /* read the first record (operation 12), then the next ones (6) */
  status = BTRV(12, pos_block, (char*)&player_rec, &data_length, key_buffer, 0);
  while (!status) {
    clrscr();
    puts("Data for the Player");
    printf(" 1.  User ID : %s\n", player_rec.key0); /* key0 (+0x00) */
    printf(" 2.  Gamename: %s\n", player_rec.key4); /* key4 (+0x2E) */
    printf(" 3.  Wealth: %5ld         4.  Location: %s\n", player_rec.key2,
           player_rec.key1);
    printf(" 5.  Title: %-8.8s       6.  Purse: %ld\n", player_rec.key3,
           player_rec.gold);
    printf(" 7.  Vault: %5ld          8.  Moves Today: %u\n", player_rec.vault,
           player_rec.moves_used);
    printf(" 9.  Date: %-8.8s       10.  Retinue: %u\n", player_rec.last_played,
           player_rec.knights);
    /* the stand-in King's record shows 0 for its good deeds */
    if (strcmp(player_rec.key0, "dummy_Excalibur!_king") != 0) {
      printf("11.  Potions: %5u       12.  Good Deeds:  %d\n",
             player_rec.potions, player_rec.standing);
    } else {
      printf("11.  Potions: %5u       12.  Good Deeds:  %d\n",
             player_rec.potions, 0);
    }
    printf("13.  Flags: %5d         14.  Jousts Today: %u\n",
           player_rec.status_bits, player_rec.jousts_used);
    /* ... and 0 for its thugs */
    if (strcmp(player_rec.key0, "dummy_Excalibur!_king") != 0) {
      printf("15.  Defeats: %5u       16.  Thugs: %d\n",
             player_rec.joust_losses, player_rec.thugs);
    } else {
      printf("15.  Defeats: %5u       16.  Thugs: %d\n",
             player_rec.joust_losses, 0);
    }
    printf("17.  Thugsender: %s\n", player_rec.other_party);
    printf("18.  Thugtaunt: %s\n", player_rec.taunt); /* taunt (+0x87) */
    printf("End of record.  Any changes? (Y/n/q) ");
    if ((key = toupper(getch())) == 'Q') {
      break;
    }
    changed = 0;
    if (key != 'N') {
      changed = edit_player_record(); /* the record editor        */
    }
    if (changed != 0) {
      break;
    }
    status =
        BTRV(6, pos_block, (char*)&player_rec, &data_length, key_buffer, 0);
  }
  /* close the file (operation 1) */
  status = BTRV(1, pos_block, (char*)&player_rec, &data_length, file_path, 0);
  if (status != 0) {
    clrscr();
    gotoxy(30, 3);
    textcolor(140);
    cputs("Cannot close XCLPLYRS.DAT!");
    gotoxy(24, 4);
    textcolor(14);
    cputs("Press any key to exit the program.");
    getch();
    return (0);
  }
  return (0);
}

/*
The record display.  Clears the screen and shows the record in player_rec as
18 numbered fields, then asks "End of record.  Any changes? (Y/n/q)".  The
record editor calls it after every change so that the sysop sees the new
values.  Returns 1 if Q was typed, 2 for any key but N, 0 for N.  The
stand-in King's record shows 0 for its good deeds and its thugs.
Original address: 0000:0895.
*/
STATIC int show_player_record(void) /* show the 18 fields, ask what next    */
{
  char key; /* the key typed at the question        */

  clrscr();
  puts("Data for the Player");
  printf(" 1.  User ID : %s\n", player_rec.key0); /* key0 (+0x00) */
  printf(" 2.  Gamename: %s\n", player_rec.key4); /* key4 (+0x2E) */
  printf(" 3.  Wealth: %5ld         4.  Location: %s\n", player_rec.key2,
         player_rec.key1); /* key2 (+0x21), key1 (+0x1E) */
  printf(" 5.  Title: %-8.8s       6.  Purse: %ld\n", player_rec.key3,
         player_rec.gold); /* key3 (+0x25), gold (+0x63) */
  printf(" 7.  Vault: %5ld          8.  Moves Today: %u\n", player_rec.vault,
         player_rec.moves_used);
  printf(" 9.  Date: %-8.8s       10.  Retinue: %u\n", player_rec.last_played,
         player_rec.knights);
  if (strcmp(player_rec.key0, "dummy_Excalibur!_king") != 0) {
    printf("11.  Potions: %5u       12.  Good Deeds:  %d\n", player_rec.potions,
           player_rec.standing);
  } else {
    printf("11.  Potions: %5u       12.  Good Deeds:  %d\n", player_rec.potions,
           0);
  }
  printf("13.  Flags: %5d         14.  Jousts Today: %u\n",
         player_rec.status_bits, player_rec.jousts_used);
  if (strcmp(player_rec.key0, "dummy_Excalibur!_king") != 0) {
    printf("15.  Defeats: %5u       16.  Thugs: %d\n", player_rec.joust_losses,
           player_rec.thugs);
  } else {
    printf("15.  Defeats: %5u       16.  Thugs: %d\n", player_rec.joust_losses,
           0);
  }
  printf("17.  Thugsender: %s\n", player_rec.other_party);
  printf("18.  Thugtaunt: %s\n\n", player_rec.taunt); /* taunt (+0x87) */
  printf("End of record.  Any changes? (Y/n/q) ");
  if ((key = toupper(getche())) == 'Q') {
    return (1);
  }
  if (key != 'N') {
    return (2);
  }
  return (0);
}

/*
The record editor.  Called with the record on screen (player_rec) and keeps
a copy of it as it was.  It asks "Update which item? (1-18, or D to delete
record)" and does what the answer says:

  - an empty answer leaves the editor (0: the record loop goes on to the next
    record);
  - D deletes the record (Btrieve operation 4) and leaves the same way;
  - 1 to 18 changes that field: the new value is typed, the old and the new
    value are shown and "Okay? (Y/n)" confirms.  N puts the old value back.
    Nine fields (user id, game name, location, title, good deeds, flags,
    thugs, thug sender, thug taunt) are refused for the stand-in King's
    record: the program says so and waits for a key.  This is program logic,
    not a registration check;
  - 0 or any other text asks "Abandon changes? (Y/n)" and, whatever the
    answer, asks for an item again; numbers above 18 are asked for again
    silently.

After a confirmed change the record is written back with Btrieve's update
(operation 3).  Then the record is shown again (show_player_record) and its
answer decides: N (0) leaves the editor, Q (1) leaves it with the answer 1,
which stops the record loop, anything else asks for the next item.
Original address: 0000:09CD.
*/
STATIC int edit_player_record(void) {
  char choice[4];       /* the answer: an item number or D      */
  char numbuf[8];       /* a number typed, before atol()        */
  char changed;         /* a new value was confirmed            */
  char del;             /* the record is to be deleted          */
  struct player before; /* the record as it was on entry        */
  int item;             /* the item asked for (99: none yet)    */
  int rc;               /* answer of the display, Btrieve status */

  /* start: nothing deleted, no item chosen yet */
  del = 0;
  item = 99;
  /* keep a copy so a refused change can be undone */
  before = player_rec;
  while (!del && (item > 18 || item < 1)) {
    /* ask for an item until one from 1 to 18 or D is given */
    changed = 0;
    printf("\nUpdate which item? (1-18, or D to delete record) ");
    /* read the answer as text; (sic) gets() has no length limit, the */
    /* buffer holds 3 characters, and the same holds for every other */
    /* line typed in this function */
    gets(choice);
    /* an empty answer leaves the editor */
    if (strlen(choice) == 0) {
      return (0);
    }
    /* turn the answer into an item number */
    item = atol(choice);
    /* not a number and not D: offer to abandon.  (sic) Whatever the  */
    /* answer, the item is asked for again (item is still 0) */
    if (item == 0 && toupper(choice[0]) != 'D') {
      printf("\nAbandon changes? (Y/n) ");
      if (toupper(getche()) == 'N') {
        continue;
      }
    }
    /* a number outside 1-18 asks again */
    if (toupper(choice[0]) != 'D' && (item < 1 || item > 18)) {
      continue;
    }
    /* D marks the record for deletion */
    if (toupper(choice[0]) == 'D') {
      del = 1;
    } else {
      printf("\n");
      switch (item) {
        /* item 1: user id, key0 (+0x00) */
        case 1:
          if (strcmp(player_rec.key0, "dummy_Excalibur!_king") == 0) {
            printf(
                "Arthur is a dummy king.  His user"
                " id cannot be changed.\n");
            printf("Press a key to continue...\n");
            getch();
            changed = 0;
          } else {
            printf("Enter new user id (Max. 30 chars): ");
            gets(player_rec.key0);
            printf("Old user id is %s\n", before.key0);
            printf("NEW user id is %s\n", player_rec.key0);
            printf("Okay? (Y/n) ");
            if (toupper(getche()) == 'N') {
              strcpy(player_rec.key0, before.key0);
              break;
            } else {
              changed = 1;
            }
          }
          break;
        /* item 2: game name, key4 (+0x2E) */
        case 2:
          if (strcmp(player_rec.key0, "dummy_Excalibur!_king") == 0) {
            printf(
                "Arthur is a dummy king.  His game"
                " name cannot be changed.\n");
            printf("Press a key to continue...\n");
            getch();
            changed = 0;
          } else {
            printf("Enter new game name (Max. 30 chars): ");
            gets(player_rec.key4);
            /* (sic) both lines say "user id" for the name */
            printf("Old user id is %s\n", before.key4);
            printf("NEW user id is %s\n", player_rec.key4);
            printf("Okay? (Y/n) ");
            if (toupper(getche()) == 'N') {
              strcpy(player_rec.key4, before.key4);
              break;
            } else {
              changed = 1;
            }
          }
          break;
        /* item 3: wealth, the rating key2 (+0x21), a long */
        case 3:
          printf("Enter new wealth: ");
          gets(numbuf);
          player_rec.key2 = atol(numbuf);
          printf("Old wealth is %ld\n", before.key2);
          printf("NEW wealth is %ld\n", player_rec.key2);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            player_rec.key2 = before.key2;
            break;
          } else {
            changed = 1;
          }
          break;
        /* item 4: location on the map, key1 (+0x1E) */
        case 4:
          if (strcmp(player_rec.key0, "dummy_Excalibur!_king") == 0) {
            printf(
                "Arthur is a dummy king.  His loca"
                "tion cannot be changed.\n");
            printf("Press a key to continue...\n");
            getch();
            changed = 0;
          } else {
            printf("Enter new location: ");
            gets(player_rec.key1);
            printf("Old location is %s\n", before.key1);
            printf("NEW location is %s\n", player_rec.key1);
            printf("Okay? (Y/n) ");
            if (toupper(getche()) == 'N') {
              strcpy(player_rec.key1, before.key1);
              break;
            } else {
              changed = 1;
            }
          }
          break;
        /* item 5: title, key3 (+0x25) */
        case 5:
          if (strcmp(player_rec.key0, "dummy_Excalibur!_king") == 0) {
            printf(
                "Arthur is a dummy king.  His titl"
                "e cannot be changed.\n");
            printf("Press a key to continue...\n");
            getch();
            changed = 0;
          } else {
            printf("Enter new title: ");
            gets(player_rec.key3);
            printf("Old title is %s\n", before.key3);
            printf("NEW title is %s\n", player_rec.key3);
            printf("Okay? (Y/n) ");
            if (toupper(getche()) == 'N') {
              strcpy(player_rec.key3, before.key3);
              break;
            } else {
              changed = 1;
            }
          }
          break;
        /* item 6: purse, the long gold (+0x63) */
        case 6:
          printf("Enter new purse: ");
          gets(numbuf);
          player_rec.gold = atol(numbuf);
          printf("Old purse is %ld\n", before.gold);
          printf("NEW purse is %ld\n", player_rec.gold);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            player_rec.gold = before.gold;
            break;
          } else {
            changed = 1;
          }
          break;
        /* item 7: vault, the gold in the royal vault (+0xD3) */
        case 7:
          printf("Enter new vault: ");
          gets(numbuf);
          player_rec.vault = atol(numbuf);
          printf("Old vault is %ld\n", before.vault);
          printf("NEW vault is %ld\n", player_rec.vault);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            player_rec.vault = before.vault;
            break;
          } else {
            changed = 1;
          }
          break;
        /* item 8: moves used today, moves_used (+0x5D) */
        case 8:
          printf("Enter new moves: ");
          gets(numbuf);
          player_rec.moves_used = atol(numbuf);
          printf("Old moves is %d\n", before.moves_used);
          printf("NEW moves is %d\n", player_rec.moves_used);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            player_rec.moves_used = before.moves_used;
            break;
          } else {
            changed = 1;
          }
          break;
        /* item 9: date of the last session, last_played (+0x4C) */
        case 9:
          printf("Enter new date: ");
          gets(player_rec.last_played);
          printf("Old date is %s\n", before.last_played);
          printf("NEW date is %s\n", player_rec.last_played);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            strcpy(player_rec.last_played, before.last_played);
            break;
          } else {
            changed = 1;
          }
          break;
        /* item 10: retinue, the knights (+0x55) */
        case 10:
          printf("Enter new retinue: ");
          gets(numbuf);
          player_rec.knights = atol(numbuf);
          printf("Old retinue is %u\n", before.knights);
          printf("NEW retinue is %u\n", player_rec.knights);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            player_rec.knights = before.knights;
            break;
          } else {
            changed = 1;
          }
          break;
        /* item 11: potions (+0x57) */
        case 11:
          printf("Enter new potions: ");
          gets(numbuf);
          player_rec.potions = atol(numbuf);
          printf("Old potions = %u\n", before.potions);
          printf("NEW potions = %u\n", player_rec.potions);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            player_rec.potions = before.potions;
            break;
          } else {
            changed = 1;
          }
          break;
        /* item 12: good deeds, the standing (+0x59) */
        case 12:
          if (strcmp(player_rec.key0, "dummy_Excalibur!_king") == 0) {
            printf(
                "Arthur is a dummy king.  He canno"
                "t do good deeds.\n");
            printf("Press a key to continue...\n");
            getch();
            changed = 0;
          } else {
            printf("Enter new good deeds: ");
            gets(numbuf);
            player_rec.standing = atol(numbuf);
            printf("Old Good Deeds:  %d\n", before.standing);
            printf("NEW Good Deeds:  %d\n", player_rec.standing);
            printf("Okay? (Y/n) ");
            if (toupper(getche()) == 'N') {
              player_rec.standing = before.standing;
              break;
            } else {
              changed = 1;
            }
          }
          break;
        /* item 13: flags, status_bits (+0x5B) */
        case 13:
          if (strcmp(player_rec.key0, "dummy_Excalibur!_king") == 0) {
            printf(
                "Arthur is a dummy king.  His flag"
                "s cannot be changed.\n");
            printf("Press a key to continue...\n");
            getch();
            changed = 0;
          } else {
            printf("Enter new flags: ");
            gets(numbuf);
            player_rec.status_bits = atol(numbuf);
            printf("Old flags is %d\n", before.status_bits);
            printf("NEW flags is %d\n", player_rec.status_bits);
            printf("Okay? (Y/n) ");
            if (toupper(getche()) == 'N') {
              player_rec.status_bits = before.status_bits;
              break;
            } else {
              changed = 1;
            }
          }
          break;
        /* item 14: jousts fought today, jousts_used (+0x5F) */
        case 14:
          printf("Enter new Jousts: ");
          gets(numbuf);
          player_rec.jousts_used = atol(numbuf);
          printf("Old jousts is %u\n", before.jousts_used);
          printf("NEW jousts is %u\n", player_rec.jousts_used);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            player_rec.jousts_used = before.jousts_used;
            break;
          } else {
            changed = 1;
          }
          break;
        /* item 15: defeats, the jousts lost, joust_losses (+0x61) */
        case 15:
          printf("Enter new defeats: ");
          gets(numbuf);
          player_rec.joust_losses = atol(numbuf);
          printf("Old defeats is %u\n", before.joust_losses);
          printf("NEW defeats is %u\n", player_rec.joust_losses);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            player_rec.joust_losses = before.joust_losses;
            break;
          } else {
            changed = 1;
          }
          break;
        /* item 16: thug number, the highwaymen hired, thugs (+0x67) */
        case 16:
          if (strcmp(player_rec.key0, "dummy_Excalibur!_king") == 0) {
            printf(
                "Arthur is a dummy king.  He canno"
                "t be attacked by thugs.\n");
            printf("Press a key to continue...\n");
            getch();
            changed = 0;
          } else {
            printf("Enter new Thug Number: ");
            gets(numbuf);
            player_rec.thugs = atol(numbuf);
            printf("Old thugnum is %d\n", before.thugs);
            printf("NEW thugnum is %d\n", player_rec.thugs);
            printf("Okay? (Y/n) ");
            if (toupper(getche()) == 'N') {
              player_rec.thugs = before.thugs;
              break;
            } else {
              changed = 1;
            }
          }
          break;
        /* item 17: thug sender, other_party (+0x69) */
        case 17:
          if (strcmp(player_rec.key0, "dummy_Excalibur!_king") == 0) {
            printf(
                "Arthur is a dummy king.  He canno"
                "t be attacked by thugs.\n");
            printf("Press a key to continue...\n");
            getch();
            changed = 0;
          } else {
            printf("Enter new Thug Sender: ");
            gets(player_rec.other_party);
            printf("Old thug sender is %s\n", before.other_party);
            printf("NEW thug sender is %s\n", player_rec.other_party);
            printf("Okay? (Y/n) ");
            if (toupper(getche()) == 'N') {
              strcpy(player_rec.other_party, before.other_party);
              break;
            } else {
              changed = 1;
            }
          }
          break;
        /* item 18: thug taunt, the taunt (+0x87) */
        case 18:
          if (strcmp(player_rec.key0, "dummy_Excalibur!_king") == 0) {
            printf(
                "Arthur is a dummy king.  He canno"
                "t be attacked by thugs.\n");
            printf("Press a key to continue...\n");
            getch();
            changed = 0;
          } else {
            printf("Enter new Thug Taunt (Max. 75 chars): ");
            gets(player_rec.taunt);
            printf("Old taunt is %s\n", before.taunt);
            printf("NEW taunt is %s\n", player_rec.taunt);
            printf("Okay? (Y/n) ");
            if (toupper(getche()) == 'N') {
              strcpy(player_rec.taunt, before.taunt);
              break;
            } else {
              changed = 1;
            }
          }
          break;
        default:
          break;
      }
    }
    /* after the item: delete the record (Btrieve operation 4) */
    if (del != 0) {
      /* (sic) the status of the delete is not looked at */
      rc = BTRV(4, pos_block, (char*)&player_rec, &data_length, key_buffer, 0);
      return (0);
    }
    /* a confirmed change is written back (operation 3) */
    else if (changed != 0) {
      /* (sic) the status of the update is not looked at */
      rc = BTRV(3, pos_block, (char*)&player_rec, &data_length, key_buffer, 0);
    }
    /* show the record again; its answer decides what follows */
    if ((rc = show_player_record()) == 0) {
      return (0);
    }
    /* Q from the display: leave with 1 to stop the record loop */
    if (rc == 1) {
      return (1);
    }
    /* any other answer: ask for the next item */
    item = 99;
  }
  return (0);
}

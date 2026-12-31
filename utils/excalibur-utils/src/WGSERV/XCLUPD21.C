/*  XCLUPD21.C : brings the player file of Excalibur! 2.0x up to version 2.1.

    Reads every record of XCLPLYRS.DAT and clears the two words that the
    new version uses: the second set of flags and the free jousts. */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <conio.h>
#include <dos.h>
#include "xclibr.h"
int read_file(), update();
#include "turcbtrv.c"

/* one key of the file, as the stat operation of Btrieve reports it */

struct KeySpecType {
   int  keyPos; /* Byte position of the indexed field. */
   int  keyLen; /* Length of the key in bytes. */
   int  keyFlag; /* Btrieve key attribute flags. */
   long keyTotal; /* Count of unique keys reported by Btrieve. */
   char keyType; /* Btrieve extended key type. */
   char reserve1[5]; /* Reserved key specification bytes. */
   };
/* and the file itself */
struct StatData {
   int  recordLen; /* Record length reported by Btrieve. */
   int  pageSize; /* Database page size in bytes. */
   int  indexCount;
   long recordTotal;
   int  fileFlags;
   char reserve2[2];
   int  unusedP;
   struct KeySpecType keyBuf[4];
   char altkeySeq[600];
   };

struct StatData StatBuff;
struct userspecific Arthur; /* Current player record read from the file. */
char P_B[128], filename[38], keybuf[30];
int Alen; /* Record buffer length passed to Btrieve. */
/* Run the offline upgrade of the player database to the 2.1 record layout. */
void main() {
  char reply; /* Response to the opening prompt. */


  printf("\x1b[1;33m");
  printf("\x1b[44m\n");
  clrscr();
  printf("\x1b[40m\x1b[2J\x1b[44m                                                          \x1b[40m\x1b[s");
  printf("\x1b[u\x1b[44m                                       \x1b[0;1m▄▄▄▄\x1b[0;30;44m▌\x1b[40m\x1b[s");
  printf("\x1b[u\x1b[1;37;40m▄\x1b[44m  \x1b[40m▄\x1b[0;30;44m▌\x1b[1;37;40m▄▄▄▄\x1b[0;30;44m▌\x1b[40m\x1b[s");
  printf("\x1b[u\x1b[1;37;40m▄▄▄▄\x1b[0;30;44m▌\x1b[1;37;40m▄\x1b[0;30;44m▌   \x1b[1;37;40m▄▄▄\x1b[44m \x1b[40m\x1b[s");
  printf("\x1b[u\x1b[40m▄▄▄\x1b[44m  \x1b[40m▄\x1b[44m  \x1b[40m▄\x1b[0;30;44m▌\x1b[1;37;40m▄▄▄▄\x1b[0;30;44m\x1b[40m\x1b[s");
  printf("\x1b[u\x1b[44m▌ \x1b[1;37;40m▄\x1b[0;30;44m▌                                 \x1b[40m\x1b[s");
  printf("\x1b[u\x1b[1;37;40m█▄\x1b[44m   \x1b[40m▀▄▄▀\x1b[0;30;44m▌\x1b[1;37;40m█\x1b[44m    \x1b[40m█▄▄█\x1b[s");
  printf("\x1b[u\x1b[0;30;44m▌\x1b[1;37;40m█\x1b[0;30;44m▌    \x1b[1;37;40m█\x1b[0;30;44m▌ \x1b[40m\x1b[s");
  printf("\x1b[u\x1b[1;37;40m█▄█▄\x1b[0;30;44m▌\x1b[1;37;40m█\x1b[44m  \x1b[40m█\x1b[0;30;44m▌\x1b[40m\x1b[s");
  printf("\x1b[u\x1b[1;37;40m█▄▄█\x1b[0;30;44m▌ \x1b[1;37;40m█\x1b[0;30;44m▌                     \x1b[40m\x1b[s");
  printf("\x1b[u\x1b[44m            \x1b[1;37;40m█▄▄▄\x1b[0;30;44m▌\x1b[1;37;40m█\x1b[44m  \x1b[40m█\x1b[s");
  printf("\x1b[u\x1b[0;30;44m▌\x1b[1;37;40m█▄▄▄\x1b[0;30;44m▌\x1b[1;37;40m█\x1b[44m  \x1b[40m█\x1b[s");
  printf("\x1b[u\x1b[0;30;44m▌\x1b[1;37;40m█▄▄▄\x1b[44m \x1b[40m▄█▄\x1b[44m \x1b[40m█▄▄█\x1b[0;30;44m▌\x1b[40m\x1b[s");
  printf("\x1b[u\x1b[1;37;40m█▄▄█\x1b[0;30;44m▌\x1b[1;37;40m█\x1b[44m \x1b[40m█▄\x1b[0;30;44m▌ \x1b[40m\x1b[s");
  printf("\x1b[u\x1b[1;37;40m▄\x1b[0;30;44m▌                                               \x1b[40m\x1b[s");
  printf("\x1b[u\x1b[44m                                                                \x1b[40m\x1b[s");
  printf("\x1b[1;33m");
  printf("\x1b[44m\n");
  printf("\x1b[1A");
  puts("   ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒");
  puts("   ▒ This program will read entries from your Excalibur! player file  ▒");
  puts("   ▒ and update them so that they will work properly with vers. 2.10. ▒");
  puts("   ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒");
  puts(" Press Q to quit, or any other key to begin.");
  reply = toupper(getche());
  if (reply == 'Q') exit(0);
  if (read_file() == -1) {
    clrscr();
    gotoxy(30, 3);
    textcolor(140);
    cputs("Cannot open XCLPLYRS.DAT!");
    gotoxy(24, 4);
    textcolor(14);
    cputs("Press any key to exit the program.");
    getch();
    printf("\x1b[37m");
    printf("\x1b[40m");
    exit(0); }

  clrscr();
  textcolor(14);
  cputs("End of program.");
  printf("\x1b[37m");
  printf("\x1b[40m");
}
/* Open the player database and visit each record for conversion. */
int read_file() {
  char k, a;
  puts("Enter path\\file (default: \\wgserv\\xclibr!\\xclplyrs.dat)\n");
  gets(filename);
  if (strcmp(filename, "") == 0) strcpy(filename, "\\wgserv\\xclibr!\\xclplyrs.dat");
  k = BTRV(0, P_B, &Arthur, &Alen, filename, 0);
  if (k != 0) {
    printf("Error %d opening file!\n", k);
    return(-1);
    }
  Alen = sizeof(StatBuff);
  k = BTRV(15, P_B, &StatBuff, &Alen, keybuf, 0);
  if (k != 0) {
    printf("Error retrieving stats: stat=%d\n", k);
    return(0);
    }
  printf("Records: %ld   Pagesize: %d   Record Length: %d\n", StatBuff.recordTotal, StatBuff.pageSize, StatBuff.recordLen);
  Alen = sizeof(Arthur);
  filename[0] = 0;
  a = 0;
  k = BTRV(12, P_B, &Arthur, &Alen, keybuf, 0);
  clrscr();
  while (k == 0) {
    printf("Updating %s\n", Arthur.userid);
    a = update();
    if (a != 0) break;
    k = BTRV(6, P_B, &Arthur, &Alen, keybuf, 0);
    }
  k = BTRV(1, P_B, &Arthur, &Alen, filename, 0);
  if (k != 0) {
    clrscr();
    gotoxy(30, 3);
    textcolor(140);
    cputs("Cannot close XCLPLYRS.DAT!");
    gotoxy(24, 4);
    textcolor(14);
    cputs("Press any key to exit the program.");
    getch();
    return(0);
    }
  return(0);
}
/* Clear the newly assigned flags and free-joust fields in the saved record. */
int update() {
  char mark_for_delete = 0;
  int w = 99, k;
  Arthur.flags2 = 0;
  Arthur.freejousts = 0;
  k = BTRV(3, P_B, &Arthur, &Alen, keybuf, 0);
  if (k == 1) return(1);
  w = 99;
  return 0;
}


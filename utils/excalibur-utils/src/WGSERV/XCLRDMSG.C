/*  XCLRDMSG.C : reads the messages of Excalibur!, XCLMSGS.DAT, one by one
    and deletes those the sysop does not want.
    This is the Worldgroup copy of 2.11; its files are in \wgserv. */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <conio.h>
#include <dos.h>
#include "xclibr.h"
#include "xclfiefs.h"
#include "turcbtrv.c"


struct KeySpecType {
   int  keyPos; /* Byte position of the indexed field. */
   int  keyLen; /* Length of the key in bytes. */
   int  keyFlag; /* Btrieve key attribute flags. */
   long keyTotal; /* Count of unique keys reported by Btrieve. */
   char keyType; /* Btrieve extended key type. */
   char reserve1[5]; /* Reserved key specification bytes. */
   };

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

struct msgbuf {
   long whereisit;
   struct messages XMsg;
   } Msgbuf;

struct StatData StatBuff;
/* Display the pending messages from the Btrieve file and offer to delete each one. */
void main() {
  char reply, k, P_B[128], filename[38], whatnow, keybuf[31];
  int Alen, Blen, Longlen;

  long delindex;
  clrscr();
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
  puts(" ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒");
  puts(" ▒ This program will read entries from the Excalibur! message file and     ▒");
  puts(" ▒ display them, allowing the option for you to delete each message, until ▒");
  puts(" ▒ the end of the file is reached.  Press Enter to continue, or Q to quit. ▒");
  puts(" ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒");
  reply = toupper(getche());
  if (reply == 'Q') exit(0);
  puts("Enter path\\file (\\wgserv\\xclibr!\\xclmsgs.dat) ");
  gets(filename);
  if (strcmp(filename, "") == 0) strcpy(filename, "\\wgserv\\xclibr!\\xclmsgs.dat");
  k = BTRV(0, P_B, &Msgbuf.XMsg, &Alen, filename, 0);
  if (k != 0) {
    printf("Error %d opening file!\n", k);
    exit(0);
    }
  Alen = sizeof(StatBuff);
  k = BTRV(15, P_B, &StatBuff, &Alen, keybuf, 0);
  if (k != 0) {
    printf("Error retrieving stats: stat=%d\n", k);
    exit(0);
    }
  printf("Records: %ld   Pagesize: %d   Record Length: %d\n", StatBuff.recordTotal, StatBuff.pageSize, StatBuff.recordLen);
  puts("Hit a key...");
  getch();
  Alen = sizeof(struct messages);
  filename[0] = 0;
  k = BTRV(12, P_B, &Msgbuf.XMsg, &Alen, keybuf, 0);
  while (k == 0) {
    clrscr();
    printf("\n\n\nMessage Contents\n");
    printf("-------------------\n");
    printf("\nTo: %-30.30s   Date: %s\n", Msgbuf.XMsg.Toline, Msgbuf.XMsg.Date);
    printf("\n%s\n", Msgbuf.XMsg.Body);
    printf("From: %s %s\n", Msgbuf.XMsg.Fromtitle, Msgbuf.XMsg.Fromline);
    printf("Press Q to quit, D to delete, or any other key to continue...");
    whatnow = toupper(getch());
    if (whatnow == 'Q') break;
    if (whatnow == 'D') {
      Blen = sizeof(Msgbuf);
      Longlen = 4;
      k = BTRV(22, P_B, &delindex, &Longlen, keybuf, 0);



      k = BTRV(4, P_B, &Msgbuf.XMsg, &Alen, keybuf, 0);
      printf("\n   Message deleted.\n");
      Msgbuf.whereisit = delindex;
      k = BTRV(23, P_B, &Msgbuf, &Blen, keybuf, 0);
      }
    printf("\n\n\n\n\n");
    k = BTRV(6, P_B, &Msgbuf.XMsg, &Alen, keybuf, 0);
    }
  k = BTRV(1, P_B, &Msgbuf.XMsg, &Alen, filename, 0);
  if (k != 0) {
    clrscr();
    gotoxy(30, 3);
    textcolor(140);
    cputs("Cannot close XCLMSGS.DAT!");
    gotoxy(24, 4);
    textcolor(14);
    cputs("Press any key to exit the program.");
    getch();
    }
  textcolor(14);
  cputs("End of program.");
  printf("\x1b[37m");
  printf("\x1b[40m");
  exit(0);
}

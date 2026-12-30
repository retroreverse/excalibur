/***************************************************************************
 *                                                                         *
 *   XCLRDMSG.C                                                            *
 *                                                                         *
 *   Excalibur! message reader.  The program opens the game's message      *
 *   file XCLMSGS.DAT through the Btrieve record manager, shows each       *
 *   message (addressee, date, text, sender) one after the other, and      *
 *   lets the sysop delete the message or keep it and go on to the next    *
 *   one, until the end of the file is reached.                            *
 *                                                                         *
 *   The original's file names are not known; XCLRDMSG.C is a chosen name. *
 *                                                                         *
 **************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <ctype.h>
#include "xclrdmsg.h"

/*
The program has no initialised variables: the data segment from 00AE to
08DF holds only the text literals of main(), in the order in which they are
first used.  Its three variables are uninitialised, so they stand in the
uninitialised part (_BSS, DGROUP 0C8A-1115).  The compiler lays
uninitialised variables out in the reverse of the order in which they are
defined, so they are defined here from the highest address down.

The message record is the buffer of the open, delete and close calls too;
its members key0 (+0x00), sent_date (+0x1E), body (+0x27), title (+0x1B8)
and key1 (+0x1C1) are the ones main() shows.  The stat buffer holds the record
length, page size and record count in reclen (+0x00), pagesize (+0x02) and
nrecs (+0x06, a long).

The long that follows the message record in the definitions (so it lies
right below the record in memory) is load-bearing for behaviour: the
get-direct call (operation 23) is given the long's address as its data
buffer with a data length of 483 (4 + 479), so the record manager writes
the position into the long and the record into the message record above it.
*/
struct xmsg message_rec;     /* 0F36  the message record, 479         */
long record_position;        /* 0F32  record position for op 23       */
struct stat_buf stat_buffer; /* 0C8A  stat buffer, 680 bytes          */

/*
The program's start and only function.  Draws the title logo and a box of
explanation in ANSI colours (the screen driver on the sysop's console must
understand ANSI escape sequences, as the BBS's own screens do), waits for a
key and quits on Q.  Anything else starts the reader: it asks for the path
of the message file (an empty answer takes the default
\bbsv6\xclibr!\xclmsgs.dat), opens it through Btrieve, asks for its
statistics and shows them, and then goes through the messages from the first
to the last.  Each message is shown with its addressee and date, its text
and its sender; the sysop is asked "Press Q to quit, D to delete, or any
other key to continue": Q ends the reader, D deletes the message, anything
else goes on to the next one.  At the end the file is closed, the program
says it is done and leaves the console in white on black.
Original address: 0000:0457.
*/
void main(void) /* program entry, called from c0        */
{
  char key;            /* the key typed at the first question  */
  char status;         /* the Btrieve status of a call         */
  char answer;         /* the key typed at a message           */
  int data_length;     /* data length passed to BTRV           */
  char* p;             /* (sic) assigned, never used           */
  int direct_length;   /* data length of the get direct (483)  */
  int pos_length;      /* data length of the get position (4)  */
  long pos;            /* position of the message being shown  */
  char pos_block[128]; /* position block of the open file      */
  char file_path[38];  /* file path typed at the prompt        */
  char key_buffer[32]; /* key buffer                           */

  p = 0; /* (sic) dead assignment                */
  clrscr();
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
      " \261 This program will read entries from the Excalibur! m"
      "essage file and     \261");
  puts(
      " \261 display them, allowing the option for you to delete "
      "each message, until \261");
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
  puts("Enter path\\file (\\bbsv6\\xclibr!\\xclmsgs.dat) ");
  /* (sic) gets() has no length limit; file_path holds 37 characters */
  gets(file_path);
  if (strcmp(file_path, "") == 0) {
    strcpy(file_path, "\\bbsv6\\xclibr!\\xclmsgs.dat");
  }
  /*
  open the file (operation 0); the path is its key buffer.  (sic) The
  data length is passed before anything has set it: data_length holds
  whatever the stack held.
  */
  status = BTRV(0, pos_block, (char*)&message_rec, &data_length, file_path, 0);
  if (status != 0) {
    printf("Error %d opening file!\n", status);
    exit(0);
  }
  /* ask for the file's statistics (operation 15) */
  data_length = 680;
  status =
      BTRV(15, pos_block, (char*)&stat_buffer, &data_length, key_buffer, 0);
  if (status != 0) {
    /* (sic) the file stays open: exit does not close it */
    printf("Error retrieving stats: stat=%d\n", status);
    exit(0);
  }
  printf("Records: %ld   Pagesize: %d   Record Length: %d\n", stat_buffer.nrecs,
         stat_buffer.pagesize, stat_buffer.reclen);
  puts("Hit a key...");
  getch();
  /* from here on the buffer holds one message record */
  data_length = 479; /* sizeof(struct xmsg)                 */
  file_path[0] = 0;  /* the close below is given an empty   */
                     /* path as its key buffer              */
  clrscr();
  printf("\n\n\nMessage Contents\n");
  printf("-------------------\n");
  /* read the first message (operation 12), then the next ones (6) */
  status =
      BTRV(12, pos_block, (char*)&message_rec, &data_length, key_buffer, 0);
  while (!status) {
    printf("\nTo: %-30.30s   Date: %s\n", message_rec.key0,
           message_rec.sent_date);      /* addressee, date */
    printf("\n%s\n", message_rec.body); /* body (+0x27) */
    printf("From: %s %s\n", message_rec.title,
           message_rec.key1); /* the sender */
    printf(
        "Press Q to quit, D to delete, "
        "or any other key to continue...");
    answer = toupper(getch());
    if (answer == 'Q') {
      break;
    }
    if (answer == 'D') {
      /*
      Delete the message.  Get its position (operation 22, 4
      bytes into pos), delete it (operation 4), then ask for the
      record at that position again (operation 23, direct) with
      a data length of 483 = 4 + 479: the record manager writes
      the position into record_position and the record into
      message_rec right above it.  (sic) "Message deleted." is
      printed whatever the delete returned, and the status of
      none of the three calls is tested.
      */
      direct_length = 483;
      pos_length = 4;
      status = BTRV(22, pos_block, (char*)&pos, &pos_length, key_buffer, 0);
      status =
          BTRV(4, pos_block, (char*)&message_rec, &data_length, key_buffer, 0);
      printf("\n   Message deleted.\n");
      record_position = pos;
      status = BTRV(23, pos_block, (char*)&record_position, &direct_length,
                    key_buffer, 0);
    }
    p = key_buffer; /* (sic) dead assignment               */
    printf("\n\n\n\n\n");
    status =
        BTRV(6, pos_block, (char*)&message_rec, &data_length, key_buffer, 0);
  }
  /* close the file (operation 1); an empty path is the key buffer */
  status = BTRV(1, pos_block, (char*)&message_rec, &data_length, file_path, 0);
  if (status != 0) {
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
  printf("\033[37m"); /* leave the console white on black */
  printf("\033[40m");
  exit(0);
}

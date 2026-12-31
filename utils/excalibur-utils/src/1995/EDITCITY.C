/*  EDITCITY.C : edits the cities of Excalibur!, XCLCITYS.DAT.

    The one of 1.9.2, January 1995; 2.11 for Worldgroup still had it. */



#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <conio.h>
#include <dos.h>
#include "xclfie95.h"
int read_file();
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

struct StatData StatBuff;
struct town city;
/* Open the city editor and handle the initial operator prompt. */
void main() {
  char reply; /* Response to the opening prompt. */


  clrscr();
  printf("\n\n\n\n\n\n");
  puts(" ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒");
  puts(" ▒ This program allows the user to edit specified locations on the map.    ▒");
  puts(" ▒ Press Enter or Q to quit.                                               ▒");
  puts(" ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒");
  reply = toupper(getche());
  if (reply == 'Q') exit(0);
  if (read_file() == -1) {
    clrscr();
    gotoxy(30, 3);
    textcolor(140);
    cputs("Cannot open XCLCITYS.DAT!");
    gotoxy(24, 4);
    textcolor(14);
    cputs("Press any key to exit the program.");
    getch();
    exit(0); }

  textcolor(14);
  cputs("End of program.");
  textcolor(7);
}
/* Open the Btrieve file and edit the city records selected by the operator. */
int read_file() {
  char k, PB2[128], filename[38], keybuf[30], instr[31];
  int Alen, citynum;
  Alen = sizeof(city);
  puts("Enter path\\file (\\bbsv6\\xclibr!\\xclcitys.dat) ");
  gets(filename);
  if (strcmp(filename, "") == 0) strcpy(filename, "\\bbsv6\\xclibr!\\xclcitys.dat");
  k = BTRV(0, PB2, &city, &Alen, filename, 0);
  if (k != 0) {
    printf("Error %d opening file!\n", k);
    exit(0);
    }
  Alen = sizeof(StatBuff);
  k = BTRV(15, PB2, &StatBuff, &Alen, keybuf, 0);
  if (k != 0) {
    printf("Error retrieving stats: stat=%d\n", k);
    exit(0);
    }
  printf("Records: %ld   Pagesize: %d   Record Length: %d\n", StatBuff.recordTotal, StatBuff.pageSize, StatBuff.recordLen);
  puts("Hit a key...");
  getch();
  Alen = sizeof(city);
  filename[0] = 0;
  while (1) {
    clrscr();
    printf("Select a city number to edit  (or <Enter> alone to exit) ");
    gets(instr);
    if (strlen(instr) == 0) break;
    else citynum = atoi(instr);
    k = BTRV(5, PB2, &city, &Alen, &citynum, 1);
    if (k != 0) {
      printf("City number %d not found!  Press any key to continue ", citynum);
      getch();
      continue;
      }
    printf("\n\n\nData for City #%d\n", citynum);
    printf("-------------------\n");
    printf("Owner: %s   Tax Rate: %d\n", city.owner, city.basetax);
    printf("Accrued Tax: %d\n", city.tax);
    printf("Flags: %d    City Number: %d\n\n", city.flags, city.citynum);
    printf("Flags value is calculated as follows:  Start with 0.  If King has\n");
    printf("collected taxes since owner's last visit, add 1.  If leaders are alive,\n");
    printf("add 2.  If owner is refusing to pay taxes, add 4.  Valid range 0 to 7.\n");
    printf("\nE to edit, any other key to continue. ");
    if (toupper(getche()) == 'E') {
    puts(" ");
    puts("To edit an item, enter the new name or value.");
    puts("To keep the existing value, just press <Enter> with no entry.");
    puts("Warning!  Changing city numbers can lead to conflicts with XCLCNTYS.DAT");
    printf("\n\nEnter Owner (no title, please): ");
    gets(instr);
    if (strlen(instr) != 0) strcpy(city.owner, instr);
    printf("Name = %s\n\n", city.owner);
    printf("Base tax rate: ");
    gets(instr);
    if (strlen(instr) != 0) city.basetax = abs(atoi(instr));
    printf("Base tax rate = %d\n\n", city.basetax);
    printf("Accrued tax: ");
    gets(instr);
    if (strlen(instr) != 0) city.tax = abs(atoi(instr));
    if (city.tax < 0) {
      printf("City tax was less than zero, resetting to zero.\n");
      city.tax = 0;
      }
    printf("Accrued tax = %d\n\n", city.tax);
    printf("Flags: ");
    gets(instr);
    if (strlen(instr) != 0) city.flags = atoi(instr);
    if ((city.flags < 0) || (city.flags > 7)) {
      puts("Bad value for flags, setting it to 2");
      city.flags = 2;
      }
    printf("Flags = %d\n\n", city.flags);
    puts("Change city number ONLY if you know it does not agree with XCLCNTYS.DAT");
    printf("Enter citynum: ");
    gets(instr);
    if (strlen(instr) != 0) city.citynum = atoi(instr);
    printf("Citynum = %d\n\n", city.citynum);
    printf("Are these changes okay?  (Y to save, any other key to abort.)  ");
    } else continue;
    if (toupper(getche()) == 'Y') {
      k = BTRV(4, PB2, &city, &Alen, keybuf, 1);
      k = BTRV(2, PB2, &city, &Alen, keybuf, 1);
      }
    }


  k = BTRV(1, PB2, &city, &Alen, filename, 1);
  if (k != 0) {
    clrscr();
    gotoxy(30, 3);
    textcolor(140);
    cputs("Cannot close XCLCITYS.DAT!");
    gotoxy(24, 4);
    textcolor(14);
    cputs("Press any key to exit the program.");
    getch();
    exit(0);
    }
  return(0);
}

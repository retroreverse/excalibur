/*  EDITFIEF.C : edits the counties of Excalibur!, XCLCNTYS.DAT.

    The first of 2.11, December 1995. */


#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <conio.h>
#include <dos.h>
#include "xclibr.h"
#include "xclfiefs.h"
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
struct counties county;
/* Open the county editor and handle the initial operator prompt. */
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
    cputs("Cannot open XCLCNTYS.DAT!");
    gotoxy(24, 4);
    textcolor(14);
    cputs("Press any key to exit the program.");
    getch();
    exit(0); }

  textcolor(14);
  cputs("End of program.");
  textcolor(7);
}
/* Open the Btrieve file and edit the county records selected by the operator. */
int read_file() {
  char k, PB2[128], filename[38], keybuf[30], instr[31];
  int Alen; /* Record buffer length passed to Btrieve. */
  Alen = sizeof(county);
  puts("Enter path\\file (\\wgserv\\xclibr!\\xclcntys.dat) ");
  gets(filename);
  if (strcmp(filename, "") == 0) strcpy(filename, "\\wgserv\\xclibr!\\xclcntys.dat");
  k = BTRV(0, PB2, &county, &Alen, filename, 0);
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
  Alen = sizeof(county);
  filename[0] = 0;
  while (1) {
    clrscr();
    printf("Select a location to edit A0 - Z9 (or <Enter> alone to exit) ");
    gets(instr);
    if (strlen(instr) == 0) break;
    strupr(instr);
    printf("\n\n\nData for the County\n");
    printf("-------------------\n");
    k = BTRV(5, PB2, &county, &Alen, instr, 0);
    if (k != 0) {
      printf("Location not found!  Press any key to continue ");
      getch();
      continue;
      }
    printf("\nName: %s   Landscape: %d\n", county.name, county.terrain);
    printf("Knights: %ld  Location: %s\n", county.knights, county.location);
    if (county.terrain == 0) printf("Citynum: %d\n", county.citynum);
    else county.citynum = -1;
    printf("E to edit, any other key to continue. ");
    if (toupper(getche()) == 'E') {
    puts(" ");
    puts("To edit an item, enter the new name or value.");
    puts("To keep the existing value, just press <Enter> with no entry.");
    puts("Warning!  Changing cities to non-cities, or vice-versa, or changing");
    puts("city numbers can lead to conflicts with XCLCITYS.DAT");
    printf("\n\nEnter Name: ");
    gets(instr);
    if (strlen(instr) != 0) strcpy(county.name, instr);
    printf("Name = %s\n\n", county.name);
    printf("Landscapes: 0=City, 1=Desert, 2=Swamp, 3=Forest, 4=Plains, 5=Mountains\n");
    printf("Enter Landscape: ");
    gets(instr);
    if (strlen(instr) != 0) county.terrain = atoi(instr);
    printf("Landscape = %d\n\n", county.terrain);
    printf("Enter Knights: ");
    gets(instr);
    if (strlen(instr) != 0) county.knights = atoi(instr);
    printf("Knights = %ld\n\n", county.knights);
    puts("Change Location ONLY if it has somehow gotten out of sequence!");
    printf("Enter Location: ");
    gets(instr);
    if (strlen(instr) != 0) strcpy(county.location, instr);
    printf("Location = %s\n\n", county.location);
    puts("Change citynum ONLY if you know it does not agree with XCLCITYS.DAT");
    puts("For non-cities, this is ALWAYS -1 and does not print above.  Best not to change.");
    printf("Enter citynum: ");
    gets(instr);
    if (strlen(instr) != 0) county.citynum = atoi(instr);
    printf("Citynum = %d\n\n", county.citynum);
    printf("Are these changes okay?  (Y to save, any other key to abort.)  ");
    } else continue;
    if (toupper(getche()) == 'Y') {
      k = BTRV(4, PB2, &county, &Alen, keybuf, 0);
      printf("Deleted old record.  k = %d\n", k);
      k = BTRV(2, PB2, &county, &Alen, keybuf, 0);
      printf("Added new record.  k = %d\n", k);
      }
    }


  k = BTRV(1, PB2, &county, &Alen, filename, 0);
  if (k != 0) {
    clrscr();
    gotoxy(30, 3);
    textcolor(140);
    cputs("Cannot close XCLCNTYS.DAT!");
    gotoxy(24, 4);
    textcolor(14);
    cputs("Press any key to exit the program.");
    getch();
    exit(0);
    }
  return(0);
}

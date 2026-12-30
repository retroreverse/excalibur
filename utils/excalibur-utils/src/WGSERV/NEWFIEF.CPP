//  NEWFIEF.CPP : converts the map of Excalibur!, XCLCNTYS.DAT, to the format
//                of 2.11.  The garrison of a place grew from an int to a
//                long, so a record grew from 30 bytes to 32.
//
//  Use: NEWFIEF path      the directory that holds xclibr!
//
//  It reads xclcntys.dat and writes newcntys.dat, which must be there, empty.

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <conio.h>
#include <dos.h>

int read_file();

char wgpath[31];

#include "turcbtrv.c"

enum landscape {City, Desert, Swamp, Forest, Plain, Mountain};

struct oldcounties {                // as they were
   char name[21];
   enum landscape terrain;
   int knights;
   int citynum;
   char location[3];
   };

struct newcounties {                // and as they are now
   char name[21];
   enum landscape terrain;
   long knights;
   int citynum;
   char location[3];
   };


struct KeySpecType {
   int  keyPos;
   int  keyLen;
   int  keyFlag;
   long keyTotal;
   char keyType;
   char reserve1[5];
   };

struct StatData {
   int  recordLen;
   int  pageSize;
   int  indexCount;
   long recordTotal;
   int  fileFlags;
   char reserve2[2];
   int  unusedP;
   struct KeySpecType keyBuf[4];
   char altkeySeq[600];
   };

struct StatData StatBuff;

void main(int argc, char **argv) {



  if (argc > 1) strcpy(wgpath, argv[1]);
  clrscr();
  printf("\n\n\n\n\n\n");
  puts(" ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒");
  puts(" ▒ Converting county data file  ▒");
  puts(" ▒ to the new format.           ▒");
  puts(" ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒");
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

int read_file() {
  char PB2[128], PB3[128], filename[38], filename2[38], keybuf[30], keybuf2[30];
  char msgstr[32];
  struct oldcounties oldcounty;
  struct newcounties newcounty;
  int Alen, Alen2, k, n;
  Alen = sizeof(struct oldcounties);
  Alen2 = sizeof(struct newcounties);
  sprintf(filename, "%s\\xclibr!\\xclcntys.dat", wgpath);
  k = BTRV(0, PB2, (char *)&oldcounty, &Alen, filename, 0);
  if (k != 0) {
    printf("Error %d opening file!\n", k);
    exit(0);
    }
  sprintf(filename2, "%s\\xclibr!\\newcntys.dat", wgpath);
  k = BTRV(0, PB3, (char *)&newcounty, &Alen2, filename2, 0);
  if (k != 0) {
    printf("Error %d opening file!\n", k);
    exit(0);
    }
  Alen = sizeof(StatBuff);
  k = BTRV(15, PB2, (char *)&StatBuff, &Alen, keybuf, 0);
  if (k != 0) {
    printf("Error retrieving stats: stat=%d\n", k);
    exit(0);
    }
  Alen = sizeof(oldcounty);
  filename[0] = 0;
  clrscr();
  gotoxy(29, 3);
  cputs("Updating XCLCNTYS.DAT");
  for (n = 0; n < 260; n++) {
    gotoxy(30, 5);
    cputs("                    ");
    gotoxy(30, 5);
    sprintf(msgstr, "Modifying fief #%d.", n+1);
    cputs(msgstr);

    /* step through the file as it lies: 26 rows of ten */
    if (n == 0) k = BTRV(33, PB2, (char *)&oldcounty, &Alen, keybuf, 0);
    else k = BTRV(24, PB2, (char *)&oldcounty, &Alen, keybuf, 0);


    /* a place without a city has no city number */
    if (oldcounty.terrain != City) oldcounty.citynum = 0;


    strcpy(newcounty.name, oldcounty.name);
    newcounty.terrain = oldcounty.terrain;
    newcounty.knights = oldcounty.knights;
    newcounty.citynum = oldcounty.citynum;
    strcpy(newcounty.location, oldcounty.location);







    /* add it to the new file */
    k = BTRV(2, PB3, (char *)&newcounty, &Alen2, keybuf2, 0);
    if (k != 0) {
      printf("Error # %d while writing record # %d\n", k, n);
      n = 259; }      /* that ends it */
    }

  k = BTRV(1, PB2, (char *)&oldcounty, &Alen, filename, 0);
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
  k = BTRV(1, PB3, (char *)&newcounty, &Alen2, filename2, 0);
  if (k != 0) {
    clrscr();
    gotoxy(30, 3);
    textcolor(140);
    cputs("Cannot close NEWCNTYS.DAT!");
    gotoxy(24, 4);
    textcolor(14);
    cputs("Press any key to exit the program.");
    getch();
    exit(0);
    }
  printf("\n\n");
  return(0);
}

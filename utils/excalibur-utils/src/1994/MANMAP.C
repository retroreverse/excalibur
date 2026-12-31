/*  MANMAP.C : makes a map for Excalibur!  The sysop gives a letter for each of
    the 260 places, A0 to Z9; the names come from the XCL*.NAM files.  Then
    the program writes the places to XCLCNTYS.DAT and the cities to
    XCLCITYS.DAT.  QUICKMAP.EXE of version 1.9.2 is this program. */

#include "xclfie95.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <conio.h>
#include <dos.h>
int BTRV(int, char *, char *, int *, char *, int);
#include "turcbtrv.c"

void makedesert(int), makeforest(int), makemountains(int), makeplain(int);
void makeswamp(int), maketown(int), readnames(void), savemap(void);

unsigned char row, col, Abort, what; /* Map cursor, exit flag, and selected terrain. */
int usedrow, array; /* Previous map row and current tile index. */
struct counties county[260]; /* County records indexed by map coordinate. */
struct town XCity[60]; /* City records associated with town tiles. */
char cityname[60][15], desertname[60][25], swampname[60][25]; /* Name pools for towns, deserts, and swamps. */
char mountainname[60][25], forestname[60][25], plainname[60][25]; /* Name pools for mountains, forests, and plains. */
char citycount, desertcount, swampcount, mountaincount, forestcount, plaincount; /* Counts of names loaded for each terrain. */
char cpt, dpt, spt, mpt, fpt, ppt; /* Next name index for each terrain. */


/* Run the map editor and save the selected terrain layout. */
void main() {
  div_t locat; /* Column and row quotient and remainder for the map index. */
  cpt = dpt = spt = mpt = fpt = ppt = 0;
  randomize();
  readnames();
  clrscr();
  puts("                                    MAPMAKER");
  puts("                      Copyright (c) 1993 Richard L. Chism");
  puts("                 for use with registered versions of Excalibur!");
  printf("\n        You will now create your own custom map for the kingdom of Excalibur!");
  printf("\n                            Press  Enter to continue ");
  getch();
  clrscr();
  gotoxy(16, 10);
  cputs("A B C D E F G H I J K L M N O P Q R S T U V W X Y Z ");
  gotoxy(14, 11);
  cputs("0| | | | | | | | | | | | | | | | | | | | | | | | | | |");
  gotoxy(14, 12);
  cputs("1| | | | | | | | | | | | | | | | | | | | | | | | | | |");
  gotoxy(14, 13);
  cputs("2| | | | | | | | | | | | | | | | | | | | | | | | | | |");
  gotoxy(14, 14);
  cputs("3| | | | | | | | | | | | | | | | | | | | | | | | | | |");
  gotoxy(14, 15);
  cputs("4| | | | | | | | | | | | | | | | | | | | | | | | | | |");
  gotoxy(14, 16);
  cputs("5| | | | | | | | | | | | | | | | | | | | | | | | | | |");
  gotoxy(14, 17);
  cputs("6| | | | | | | | | | | | | | | | | | | | | | | | | | |");
  gotoxy(14, 18);
  cputs("7| | | | | | | | | | | | | | | | | | | | | | | | | | |");
  gotoxy(14, 19);
  cputs("8| | | | | | | | | | | | | | | | | | | | | | | | | | |");
  gotoxy(14, 20);
  cputs("9| | | | | | | | | | | | | | | | | | | | | | | | | | |");

  for (array = 0; array < 260; array++) {
    if (array == 0) {
      gotoxy(29, 5);
      cputs("Enter type for fief A0: "); }
    else {
      locat = div(array, 10);
      gotoxy(49, 5);
      cprintf("%c%c: ", locat.quot + 'A', locat.rem + '0');
      gotoxy(53, 5);
      cputs(" ");
      gotoxy(53, 5);
      }
    if (array == 125) {              /* M5 is always Camelot */
      what = 'C';
      } else {
      what = getche(); }
    gotoxy(1, 7);
    clreol();
    gotoxy(1, 8);
    clreol();
    switch (what) {
      case 'D': case 'd':
        makedesert(array);
        break;
      case 'F': case 'f':
        makeforest(array);
        break;
      case 'M': case 'm':
        makemountains(array);
        break;
      case 'P': case 'p':
        makeplain(array);
        break;
      case 'S': case 's':
        makeswamp(array);
        break;
      case 'C': case 'c':
        maketown(array);
        break;
      case 'Q': case 'q':
        exit(0);
      default: gotoxy(27, 7);
        cputs("*** ILLEGAL SELECTION ***            ");
        array--; }
    }

  savemap();
}
/* Assign a desert name and draw the terrain at the selected map coordinate. */
void makedesert(int array) {
  div_t locat; /* Column and row quotient and remainder for the map index. */
  int column; /* Console column for the selected tile. */
  char string[31];

  locat = div(array, 10);

  strcpy(county[array].name, desertname[dpt]);
  county[array].terrain = Desert;
  while (county[array].name[strlen(county[array].name) - 1] < 'A')
    county[array].name[strlen(county[array].name) - 1] = 0;
  county[array].knights = 0;

  if (!dpt) {
    gotoxy(10, 22);
    cputs("# Deserts");
    gotoxy(10, 23);
    cputs("~~~~~~~~~");
    }
  gotoxy(14, 24);
  sprintf(string, "%2d", dpt + 1);
  puts(string);
  string[0] = 0;
  column = 40 - (strlen(desertname[dpt]) / 2);
  gotoxy(column, 7);
  cputs(desertname[dpt]);
  sprintf(string, "Located at %c%c", locat.quot + 'A', locat.rem + '0');
  gotoxy(34, 8);
  cputs(string);
  gotoxy((locat.quot * 2) + 16, locat.rem + 11);
  cputs("D");
  dpt++;
}
/* Assign a forest name and draw the terrain at the selected map coordinate. */
void makeforest(int array) {
  div_t locat; /* Column and row quotient and remainder for the map index. */
  int column; /* Console column for the selected tile. */
  char string[31];

  locat = div(array, 10);

  strcpy(county[array].name, forestname[fpt]);
  if (county[array].name[strlen(county[array].name) - 1] < 'A')
    county[array].name[strlen(county[array].name) - 1] = 0;
  county[array].terrain = Forest;
  county[array].knights = 0;

  if (!fpt) {
    gotoxy(20, 22);
    cputs("# Forests");
    gotoxy(20, 23);
    cputs("~~~~~~~~~");
    }
  gotoxy(24, 24);
  sprintf(string, "%2d", fpt + 1);
  cputs(string);
  string[0] = 0;
  column = 40 - (strlen(forestname[fpt]) / 2);
  gotoxy(column, 7);
  cputs(forestname[fpt]);
  sprintf(string, "Located at %c%c", locat.quot + 'A', locat.rem + '0');
  gotoxy(34, 8);
  cputs(string);
  gotoxy((locat.quot * 2) + 16, locat.rem + 11);
  cputs("F");
  fpt++;
}
/* Assign a mountain name and draw the terrain at the selected map coordinate. */
void makemountains(int array) {
  div_t locat; /* Column and row quotient and remainder for the map index. */
  int column; /* Console column for the selected tile. */
  char string[31];

  locat = div(array, 10);

  strcpy(county[array].name, mountainname[mpt]);
  if (county[array].name[strlen(county[array].name) - 1] < 'A')
    county[array].name[strlen(county[array].name) - 1] = 0;
  county[array].terrain = Mountain;
  county[array].knights = 0;

  if (!mpt) {
    gotoxy(30, 22);
    cputs(" # Mounts ");
    gotoxy(30, 23);
    cputs("~~~~~~~~~");
    }
  gotoxy(34, 24);
  sprintf(string, "%2d", mpt + 1);
  cputs(string);
  string[0] = 0;
  column = 40 - (strlen(mountainname[mpt]) / 2);
  gotoxy(column, 7);
  cputs(mountainname[mpt]);
  sprintf(string, "Located at %c%c", locat.quot + 'A', locat.rem + '0');
  gotoxy(34, 8);
  cputs(string);
  gotoxy((locat.quot * 2) + 16, locat.rem + 11);
  cputs("M");
  mpt++;
}
/* Assign a plain name and draw the terrain at the selected map coordinate. */
void makeplain(int array) {
  div_t locat; /* Column and row quotient and remainder for the map index. */
  int column; /* Console column for the selected tile. */
  char string[31];

  locat = div(array, 10);

  strcpy(county[array].name, plainname[ppt]);
  if (county[array].name[strlen(county[array].name) - 1] < 'A')
    county[array].name[strlen(county[array].name) - 1] = 0;
  county[array].terrain = Plain;
  county[array].knights = 0;

  if (!ppt) {
    gotoxy(40, 22);
    cputs(" # Plains ");
    gotoxy(40, 23);
    cputs("~~~~~~~~~");
    }
  gotoxy(44, 24);
  sprintf(string, "%2d", ppt + 1);
  cputs(string);
  string[0] = 0;
  column = 40 - (strlen(plainname[ppt]) / 2);
  gotoxy(column, 7);
  cputs(plainname[ppt]);
  sprintf(string, "Located at %c%c", locat.quot + 'A', locat.rem + '0');
  gotoxy(34, 8);
  cputs(string);
  gotoxy((locat.quot * 2) + 16, locat.rem + 11);
  cputs("P");
  ppt++;
}
/* Assign a swamp name and draw the terrain at the selected map coordinate. */
void makeswamp(int array) {
  div_t locat; /* Column and row quotient and remainder for the map index. */
  int column; /* Console column for the selected tile. */
  char string[31];

  locat = div(array, 10);

  strcpy(county[array].name, swampname[spt]);
  if (county[array].name[strlen(county[array].name) - 1] < 'A')
    county[array].name[strlen(county[array].name) - 1] = 0;
  county[array].terrain = Swamp;
  county[array].knights = 0;

  if (!spt) {
    gotoxy(50, 22);
    cputs(" # Swamps ");
    gotoxy(50, 23);
    cputs("~~~~~~~~~");
    }
  gotoxy(54, 24);
  sprintf(string, "%2d", spt + 1);
  cputs(string);
  string[0] = 0;
  column = 40 - (strlen(swampname[spt]) / 2);
  gotoxy(column, 7);
  cputs(swampname[spt]);
  sprintf(string, "Located at %c%c", locat.quot + 'A', locat.rem + '0');
  gotoxy(34, 8);
  cputs(string);
  gotoxy((locat.quot * 2) + 16, locat.rem + 11);
  cputs("S");
  spt++;
}
/* Assign a town to the selected tile and initialize its city record. */
void maketown(int array) {
  div_t locat; /* Column and row quotient and remainder for the map index. */
  int column; /* Console column for the selected tile. */
  char string[31], icnvrt[4];

  locat = div(array, 10);
  if (array == 125) strcpy(county[array].name, "Camelot");
  else {
    if (array < 125) strcpy(county[array].name, cityname[cpt]);
    else strcpy(county[array].name, cityname[cpt - 1]);
    if (county[array].name[strlen(county[array].name) - 1] < 'A')
      county[array].name[strlen(county[array].name) - 1] = 0;
    }
  locat = div(array, 10);
  XCity[cpt].owner[0] = 0;
  XCity[cpt].citynum = cpt;
  county[array].citynum = cpt;
  county[array].knights = 0;
  XCity[cpt].tax = 0;
  if (array != 125) XCity[cpt].basetax = (random(31) * 10) + 300;
  else XCity[cpt].basetax = 10;
  XCity[cpt].flags = 2;
  if (!cpt) {
    gotoxy(60, 22);
    cputs(" # Cities ");
    gotoxy(60, 23);
    cputs("~~~~~~~~~");
    }
  gotoxy(64, 24);
  sprintf(string, "%2d", cpt + 1);
  cputs(string);
  string[0] = 0;
  column = 40 - (strlen(county[array].name) / 2);
  gotoxy(column, 7);
  cputs(county[array].name);
  itoa(XCity[cpt].basetax, icnvrt, 10);
  sprintf(string, "At %c%c - Tax is %s", locat.quot + 'A', locat.rem + '0', icnvrt);
  gotoxy(23, 8);
  cputs(string);
  gotoxy((locat.quot * 2) + 16, locat.rem + 11);
  cputs("C");
  cpt++;
}
/* Read the lists of names available to each terrain type. */
void readnames() {
/*  The names are lines; the last character of each is the end of line. */
  FILE *namefile;
  namefile = fopen("xclcity.nam", "r");
  citycount = -1;
  while (fgets(cityname[++citycount], 14, namefile) != NULL)
    cityname[citycount][strlen(cityname[citycount]) - 1] = 0;
  fclose(namefile);
  namefile = fopen("xcldsrt.nam", "r");
  desertcount = -1;
  while (fgets(desertname[++desertcount], 24, namefile) != NULL)
    desertname[desertcount][strlen(desertname[desertcount]) - 1] = 0;
  fclose(namefile);
  namefile = fopen("xclfrst.nam", "r");
  forestcount = -1;
  while (fgets(forestname[++forestcount], 24, namefile) != NULL)
    forestname[forestcount][strlen(forestname[forestcount]) - 1] = 0;
  fclose(namefile);
  namefile = fopen("xclplain.nam", "r");
  plaincount = -1;
  while (fgets(plainname[++plaincount], 24, namefile) != NULL)
    plainname[plaincount][strlen(plainname[plaincount]) - 1] = 0;
  fclose(namefile);
  namefile = fopen("xclmntn.nam", "r");
  mountaincount = -1;
  while (fgets(mountainname[++mountaincount], 24, namefile) != NULL)
    mountainname[mountaincount][strlen(mountainname[mountaincount]) - 1] = 0;
  fclose(namefile);
  namefile = fopen("xclswmp.nam", "r");
  swampcount = -1;
  while (fgets(swampname[++swampcount], 24, namefile) != NULL)
    swampname[swampcount][strlen(swampname[swampcount]) - 1] = 0;
  fclose(namefile);
}
/* Write the county and city records produced by the map editor. */
void savemap() {
  char P_B[128], filename[13], key[3];
  int Alen, status, k;
  struct counties CNTY;
  struct town CITY;

  strcpy(filename, "xclcntys.dat");
  county[125].knights = 200;         /* Camelot has a garrison */
  Alen = sizeof(struct counties);
  status = BTRV(0, P_B, &CNTY, &Alen, filename, -3);
  if (status == 0) printf("\n\n\n\nThe file is open.\n");
  else {
    printf("Error opening county file.  Status = %d\n", status);
    exit(0);
    }
  for (k = 0; k < 260; k++) {
    county[k].location[0] = (k / 10) + 'A';
    county[k].location[1] = (k % 10) + '0';
    county[k].location[2] = 0;
    if (county[k].terrain != 0) county[k].citynum = -1;
    printf("%s  %s  %d  %d  %d\n", county[k].name, county[k].location, county[k].terrain, county[k].knights, county[k].citynum);

    strcpy(key, county[k].location);
    status = BTRV(2, P_B, &county[k], &Alen, key, 0);
    if (status != 0) {
      printf("\n\nError %d inserting record %d.  County location = %s\n", status, k, county[k].location);
      exit(0);
      } else printf("Record %d inserted.\n", k);
    }
  printf("Inserted county records successfully...\n");
  status = BTRV(1, P_B, &CNTY, &Alen, filename, 0);
  if (status == 0) printf("File closed.\n");
  else printf("Error attempting to close the county file.\n");
  printf("Press a key...");
  getch();
  strcpy(filename, "xclcitys.dat");
  Alen = sizeof(struct town);
  status = BTRV(0, P_B, &CITY, &Alen, filename, -3);
  if (status == 0) printf("The file is open.\n");
  else {
    printf("Error opening city file.  Status = %d\n", status);
    exit(0);
    }
  for (k = 0; k < cpt; k++) {
    printf("%s  %d  %d  %d  %d\n", XCity[k].owner, XCity[k].citynum, XCity[k].basetax, XCity[k].tax, XCity[k].flags);
    status = BTRV(2, P_B, &XCity[k], &Alen, XCity[k].owner, 0);
    if (status != 0) {
      printf("Error inserting record %d.  XCity # = %d\n", k, XCity[k].citynum);
      exit(0); }
    }

  printf("Inserted city records successfully...\n");
  status = BTRV(1, P_B, &CITY, &Alen, filename, 0);
  if (status == 0) printf("File closed.\n");
  else printf("Error attempting to close the city file.\n");
  printf("Press a key...");
  getch();
  return;
}

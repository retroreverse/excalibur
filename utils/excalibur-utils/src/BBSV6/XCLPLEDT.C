/*  XCLPLEDT.C : the player editor of Excalibur!  Goes through XCLPLYRS.DAT
    and lets the sysop change, or delete, each player.

    This copy is for The Major BBS 6, whose files are in \bbsv6.

    The banner is the one of the other programs of the set. */




#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <conio.h>
#include <dos.h>
#include "xclibr.h"
int read_file(), update(), refresh();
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
struct userspecific Arthur; /* Current player record read from the file. */
char P_B[128], filename[38], keybuf[30];
int Alen; /* Record buffer length passed to Btrieve. */
/* Run the player record editor from its opening prompt. */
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
  puts(" ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒");
  puts(" ▒ This program will read entries from the Excalibur! player file and      ▒");
  puts(" ▒ display them on the screen, allowing you to edit them if desired, until ▒");
  puts(" ▒ the end of the file is reached.  Press Enter to continue, or Q to quit. ▒");
  puts(" ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒");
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
/* Open the player database and walk its records for editing. */
int read_file() {



  char k, a, query;
  puts("Enter path\\file (default: \\bbsv6\\xclibr!\\xclplyrs.dat)\n");
  gets(filename);
  if (strcmp(filename, "") == 0) strcpy(filename, "\\bbsv6\\xclibr!\\xclplyrs.dat");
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
  puts("Hit a key...");
  getch();
  Alen = sizeof(Arthur);
  filename[0] = 0;
  a = 0;
  k = BTRV(12, P_B, &Arthur, &Alen, keybuf, 0);
  while (k == 0) {
    clrscr();
    puts("Data for the Player");

    printf(" 1.  User ID : %s\n", Arthur.userid);
    printf(" 2.  Gamename: %s\n", Arthur.gamename);
    printf(" 3.  Wealth: %7ld       4.  Location: %s        5. Title: %-8.8s\n", Arthur.wealth, Arthur.location, Arthur.title);
    printf(" 6.  Purse:  %7ld       7.  Vault:  %7ld     8. Moves Today: %u\n", Arthur.purse, Arthur.vault, Arthur.movestoday);
    printf(" 9.  Date: %-8.8s       10.  Retinue: %u\n", Arthur.date, Arthur.retinue);
    if (strcmp(Arthur.userid, "dummy_Excalibur!_king") != 0)
      printf("11.  Potions: %5u       12.  Good Deeds:  %d\n", Arthur.potions, Arthur.gooddeeds);
    else printf("11.  Potions: %5u       12.  Good Deeds:  %d\n", Arthur.potions, 0);
    printf("13.  Flags: %5d         14.  Jousts Today: %u\n", Arthur.flags, Arthur.jouststoday);
    if (strcmp(Arthur.userid, "dummy_Excalibur!_king") != 0)
      printf("15.  Defeats: %5u       16.  Thugs: %d\n", Arthur.defeatstoday, Arthur.thugnum);
    else printf("15.  Defeats: %5u       16.  Thugs: %d\n", Arthur.defeatstoday, 0);
    printf("17.  Thugsender: %s\n", Arthur.thugsender);
    printf("18.  Thugtaunt: %s\n", Arthur.thugtaunt);
    printf("19.  Flags2: %5d        20.  Free Jousts: %u\n", Arthur.flags2, Arthur.freejousts);
    /*  What the names stand for:
        Moves Today   the moves the player has made since midnight
        Jousts Today  the jousts, and Defeats the lost ones in a row
        Thugs         -1 a cutpurse, else the number of highwaymen
        The King's good deeds and thugs are always shown as 0, as the
        record of the dummy king uses the two words for other things.  */


    printf("End of record.  Any changes? (Y/n/q) ");
    if ((query = toupper(getch())) == 'Q') break;
    a = 0;
    if (query != 'N') a = update();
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
    getch(); return(0);
    }

  return(0);
}
/* Redisplay the edited player and ask whether to continue editing. */
int refresh() {
/*  shows the player again after a change, and asks for the next one:
    0  leave this player, 1  leave the program, 2  another change     */

  char query;
  clrscr();
  puts("Data for the Player");

  printf(" 1.  User ID : %s\n", Arthur.userid);
  printf(" 2.  Gamename: %s\n", Arthur.gamename);
  printf(" 3.  Wealth: %7ld       4.  Location: %s        5. Title: %-8.8s\n", Arthur.wealth, Arthur.location, Arthur.title);
  printf(" 6.  Purse:  %7ld       7.  Vault:  %7ld     8. Moves Today: %u\n", Arthur.purse, Arthur.vault, Arthur.movestoday);
  printf(" 9.  Date: %-8.8s       10.  Retinue: %u\n", Arthur.date, Arthur.retinue);
  if (strcmp(Arthur.userid, "dummy_Excalibur!_king") != 0)
    printf("11.  Potions: %5u       12.  Good Deeds:  %d\n", Arthur.potions, Arthur.gooddeeds);
  else printf("11.  Potions: %5u       12.  Good Deeds:  %d\n", Arthur.potions, 0);
  printf("13.  Flags: %5u         14.  Jousts Today: %u\n", Arthur.flags, Arthur.jouststoday);
  if (strcmp(Arthur.userid, "dummy_Excalibur!_king") != 0)
    printf("15.  Defeats: %5u       16.  Thugs: %d\n", Arthur.defeatstoday, Arthur.thugnum);
  else printf("15.  Defeats: %5u       16.  Thugs: %d\n", Arthur.defeatstoday, 0);
  printf("17.  Thugsender: %s\n", Arthur.thugsender);
  printf("18.  Thugtaunt: %s\n", Arthur.thugtaunt);
  printf("19.  Flags2: %5u        20.  Free Jousts: %u\n", Arthur.flags2, Arthur.freejousts);
  printf("End of record.  Any changes? (Y/n/q) ");
  if ((query = toupper(getche())) == 'Q') return(1);
  if (query != 'N') return(2);
  return(0);
}
/* Apply the selected field change or delete the current player record. */
int update() {
/*  asks for an item, explains it, and changes it if the sysop agrees;
    then writes the record.  Returns 1 to leave the program. */
  char which[3], input[7], changed, mark_for_delete = 0;
  struct userspecific Old;
  int w = 99, k;
  Old = Arthur;
  while ((mark_for_delete == 0) && ((w > 20) || (w < 1))) {
    changed = 0;
    printf("\nUpdate which item? (1-20, or D to delete record) ");
    gets(which);
    if (strlen(which) == 0) break;
    w = atoi(which);
    if ((w == 0) && (toupper(which[0]) != 'D')) {
      printf("\nAbandon changes? (Y/n) ");
      if (toupper(getche()) == 'N') continue;
      }
    if ((toupper(which[0]) != 'D') && ((w < 1) || (w > 20))) continue;
    if (toupper(which[0]) == 'D') mark_for_delete = 1;
    else {
      printf("\n");
      switch (w) {
case  1: printf("A player's User ID is the name which is used on Worldgroup.\n");
        printf("It must not be modified to be anything different than the BBS\n");
        printf("is using for this person.  The only reasons you might consider\n");
        printf("changing this is if the user has a new account name on Worldgroup\n");
        printf("and you don't want him or her to have to start over in Excalibur!,\n");
        printf("or if you are assigning this player to another user for some reason.\n\n");
        if (strcmp(Arthur.userid, "dummy_Excalibur!_king") == 0) {
          printf("Arthur is a dummy king.  His user id cannot be changed.\n");
          printf("Press a key to continue...\n");
          getch();
          changed = 0;
          } else {
          printf("Enter new user id (Max. 30 chars): ");
          gets(Arthur.userid);
          printf("Old user id is %s\n", Old.userid);
          printf("NEW user id is %s\n", Arthur.userid);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            strcpy(Arthur.userid, Old.userid);
            break; } else {
            changed = 1; }
          }
        break;
case  2: printf("A player's Game Name is the name by which he or she is known in the game.\n");
        printf("It is usually preceeded by their title (Lord, Lady, King, or Queen)\n");
        printf("which is assigned by the game, thus the title should not be part of\n");
        printf("the Game Name.\n\n");
        if (strcmp(Arthur.userid, "dummy_Excalibur!_king") == 0) {
          printf("Arthur is a dummy king.  His game name cannot be changed.\n");
          printf("Press a key to continue...\n");
          getch();
          changed = 0;
          } else {
          printf("Enter new game name (Max. 30 chars): ");
          gets(Arthur.gamename);
          printf("Old user id is %s\n", Old.gamename);
          printf("NEW user id is %s\n", Arthur.gamename);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            strcpy(Arthur.gamename, Old.gamename);
            break; } else {
            changed = 1; }
          }
        break;
case  3: printf("The wealth of a player is automatically calculated within Excalibur!\n");
        printf("and is primarily provided for ease of indexing.  The formula used is:\n");
        printf("Gold in purse + Gold in vault + (25 * potions) + (20 * retinue)\n");
        printf("Generally, it is better to change purse, vault, potions, or retinue\n");
        printf("and let the game automatically recalculate the wealth.\n\n");
        printf("Enter new wealth: ");
        gets(input);
        Arthur.wealth = atol(input);
        printf("Old wealth is %ld\n", Old.wealth);
        printf("NEW wealth is %ld\n", Arthur.wealth);
        printf("Okay? (Y/n) ");


        if (toupper(getche()) == 'N') {
          Arthur.wealth = Old.wealth;
          break; } else {
          changed = 1; }
        break;
case  4: printf("A player's location is the two-character alphanumeric (A0 to Z9) which\n");
        printf("identifies where he is on the map.  Camelot is at M5.\n\n");
        if (strcmp(Arthur.userid, "dummy_Excalibur!_king") == 0) {
          printf("Arthur is a dummy king.  His location cannot be changed.\n");
          printf("Press a key to continue...\n");
          getch();
          changed = 0;
          } else {
          printf("Enter new location: ");
          gets(Arthur.location);
          strupr(Arthur.location);
          printf("Old location is %s\n", Old.location);
          printf("NEW location is %s\n", Arthur.location);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            strcpy(Arthur.location, Old.location);
            break; } else {
            changed = 1; }
          }
        break;
case  5: printf("A player's title identifies him or her as King, Queen, Lord, or Lady.\n");
        printf("However, changing a player's title gender will create problems, because\n");
        printf("the game recognizes the player's gender from the accounting database\n");
        printf("which was created in Worldgroup for the user.  In addition, assigning\n");
        printf("the title of King or Queen to a player who has not earned that ranking\n");
        printf("will result in more trouble.  First, the ruling King or Queen must have\n");
        printf("an odd-numbered Flags value.  Second, there must be only one King or\n");
        printf("Queen (and not one of each, either) in Excalibur!.  Last, assigning a\n");
        printf("title other than Lord, Lady, King, or Queen will cause the game to be\n");
        printf("unable to make the appropriate decision or response at key places.\n\n");
        if (strcmp(Arthur.userid, "dummy_Excalibur!_king") == 0) {
          printf("Arthur is a dummy king.  His title cannot be changed.\n");
          printf("Press a key to continue...\n");
          getch();
          changed = 0;
          } else {
          printf("Enter new title: ");
          gets(Arthur.title);

          printf("Old title is %s\n", Old.title);
          printf("NEW title is %s\n", Arthur.title);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            strcpy(Arthur.title, Old.title);
            break; } else {
            changed = 1; }
          }
        break;
case  6: printf("The player's purse is the amount of gold he or she is carrying\n");
        printf("upon their person.  It is one of the items used in calculating a\n");
        printf("a player's wealth.  If this value is modified, the value of Wealth\n");
        printf("will be automatically recalculated.\n\n");
        printf("Enter new purse: ");
        gets(input);
        Arthur.purse = atol(input);
        printf("Old purse is %ld\n", Old.purse);
        printf("NEW purse is %ld\n", Arthur.purse);
        printf("Okay? (Y/n) ");
        if (toupper(getche()) == 'N') {
          Arthur.purse = Old.purse;
          break; } else {

          changed = 1;
          Arthur.wealth = Arthur.purse + Arthur.vault + (20 * (long)Arthur.retinue) + (25 * (long)Arthur.potions);
          }
        break;
case  7: printf("Vault is the amount of gold a player has in the Royal Vaults for\n");
        printf("safekeeping.  It is one of the items used in calculating a\n");
        printf("a player's wealth.  If this value is modified, the value of Wealth\n");
        printf("will be automatically recalculated.\n\n");
        printf("Enter new vault: ");
        gets(input);
        Arthur.vault = atol(input);
        printf("Old vault is %ld\n", Old.vault);
        printf("NEW vault is %ld\n", Arthur.vault);
        printf("Okay? (Y/n) ");
        if (toupper(getche()) == 'N') {
          Arthur.vault = Old.vault;
          break; } else {

          changed = 1;
          Arthur.wealth = Arthur.purse + Arthur.vault + (20 * (long)Arthur.retinue) + (25 * (long)Arthur.potions);
          }
        break;
case  8: printf("Moves is the number of moves a player has made today.  It is reset\n");
        printf("to zero automatically each new calendar day.\n\n");
        printf("Enter new moves: ");
        gets(input);
        Arthur.movestoday = atoi(input);
        printf("Old moves is %d\n", Old.movestoday);
        printf("NEW moves is %d\n", Arthur.movestoday);
        printf("Okay? (Y/n) ");
        if (toupper(getche()) == 'N') {
          Arthur.movestoday = Old.movestoday;
          break; } else {
          changed = 1; }
        break;
case  9: printf("Date is the date the player last played the game.  The format is MM/DD/YY\n");
        printf("It is used primarily when deleting inactive players and when determining\n");
        printf("if it is a new day for the player (to update jousts, moves, etc.)\n\n");
        printf("Enter new date: ");
        gets(Arthur.date);
        printf("Old date is %s\n", Old.date);
        printf("NEW date is %s\n", Arthur.date);
        printf("Okay? (Y/n) ");
        if (toupper(getche()) == 'N') {
          strcpy(Arthur.date, Old.date);
          break; } else {
          changed = 1; }
        break;
case 10: printf("Retinue is the number of knights the player has accompanying him or her.\n");
        printf("It does not include knights guarding a player's cities.  It is one of the\n");
        printf("factors used to determine a player's wealth.  If this value is modified,\n");
        printf("the value of Wealth will be automatically recalculated.\n\n");
        printf("Enter new retinue: ");
        gets(input);
        Arthur.retinue = atoi(input);
        printf("Old retinue is %u\n", Old.retinue);
        printf("NEW retinue is %u\n", Arthur.retinue);
        printf("Okay? (Y/n) ");
        if (toupper(getche()) == 'N') {
          Arthur.retinue = Old.retinue;
          break; } else {

          changed = 1;
          Arthur.wealth = Arthur.purse + Arthur.vault + (20 * (long)Arthur.retinue) + (25 * (long)Arthur.potions);
          }
        break;
case 11: printf("Potions is the number of traveling potions the player has in his or her\n");
        printf("possession.  It is one of the factors used to determine a player's wealth.\n");
        printf("If this value is modified, the value of Wealth will be auto-recalculated.\n\n");
        printf("Enter new potions: ");
        gets(input);
        Arthur.potions = atoi(input);
        printf("Old potions = %u\n", Old.potions);
        printf("NEW potions = %u\n", Arthur.potions);
        printf("Okay? (Y/n) ");
        if (toupper(getche()) == 'N') {
          Arthur.potions = Old.potions;
          break; } else {

          changed = 1;
          Arthur.wealth = Arthur.purse + Arthur.vault + (20 * (long)Arthur.retinue) + (25 * (long)Arthur.potions);
          }
        break;
case 12: printf("Good Deeds is a measure of how kind the player has been to the beggar.\n");
        printf("A player gets one good deed point each time he or she gives the beggar\n");
        printf("a coin.  Certain happenings depend upon the number of Good Deeds, and some\n");
        printf("happenings can cause good deeds to be reduced in value (in payment for a\n");
        printf("service or consideration).\n\n");
        if (strcmp(Arthur.userid, "dummy_Excalibur!_king") == 0) {
          printf("Arthur is a dummy king.  He cannot do good deeds.\n");
          printf("Press a key to continue...\n");
          getch();
          changed = 0;
          } else {
          printf("Enter new good deeds: ");
          gets(input);
          Arthur.gooddeeds = atoi(input);
          printf("Old Good Deeds:  %d\n", Old.gooddeeds);
          printf("NEW Good Deeds:  %d\n", Arthur.gooddeeds);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            Arthur.gooddeeds = Old.gooddeeds;
            break; } else {
            changed = 1; }
          }
        break;
case 13: printf("Flags is a set of bit flags used to track certain events or states in the\n");
        printf("game.  The value is calculated by summing the following items.  If a\n");
        printf("flag is true, the value is used in the sum, otherwise the value for\n");
        printf("that flag is zero.\n");
        printf("Player is the King or Queen   =    1  Player is using expert mode   =    2\n");
        printf("Player has a highwaymen amulet=   16  Player has cutpurse amulet    =   32\n");
        printf("Player visited Warlock today  =   64  Player is confined to Camelot =  128\n");
        printf("Player banished from Camelot  =  256  Player data in memory modified=  512\n");
        printf("Player jousted this logon     = 1024  Player is male                = 2048\n");
        printf("Met a Camelot citizen today   = 4096  Unused (may be true or false) = 8192\n");
        printf("Player warned by the beggar   =16384  Player just encountered beggar=32768\n");
        printf("Two of the bits are used to track a player's progress across deserts.  If\n");
        printf("only the last move was in a desert, the value is 4.  If the last two\n");
        printf("consecutive moves were through deserts, the value is 8, and if the last\n");
        printf("3 consecutive moves were in deserts, the value is 12.  If the last move was\n");
        printf("not in a desert, the value is zero.\n");
        printf("Clearly these values are not to be modified lightly.\n\n");
        if (strcmp(Arthur.userid, "dummy_Excalibur!_king") == 0) {
          printf("Arthur is a dummy king.  His flags cannot be changed.\n");
          printf("Press a key to continue...\n");
          getch();
          changed = 0;
          } else {
          printf("Enter new flags: ");
          gets(input);
          Arthur.flags = atoi(input);
          printf("Old flags is %u\n", Old.flags);
          printf("NEW flags is %u\n", Arthur.flags);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            Arthur.flags = Old.flags;
            break; } else {
            changed = 1; }
          }
        break;
case 14: printf("Jousts is the number of times a player jousted the last day\n");
        printf("he or she played the game.\n\n");
        printf("Enter new Jousts: ");
        gets(input);
        Arthur.jouststoday = atoi(input);
        printf("Old jousts is %u\n", Old.jouststoday);
        printf("NEW jousts is %u\n", Arthur.jouststoday);
        printf("Okay? (Y/n) ");
        if (toupper(getche()) == 'N') {
          Arthur.jouststoday = Old.jouststoday;
          break; } else {
          changed = 1; }
        break;
case 15: printf("Defeats is the number of consecutive jousting defeats a player had during\n");
        printf("his or her last round of jousting.  If 4, the player can not joust any more\n");
        printf("until the date changes\n\n");
        printf("Enter new defeats: ");
        gets(input);
        Arthur.defeatstoday = atoi(input);
        printf("Old defeats is %u\n", Old.defeatstoday);
        printf("NEW defeats is %u\n", Arthur.defeatstoday);
        printf("Okay? (Y/n) ");
        if (toupper(getche()) == 'N') {
          Arthur.defeatstoday = Old.defeatstoday;
          break; } else {
          changed = 1; }
        break;
case 16: printf("Thug Number is set to show that a cutpurse (value -1) or some highwaymen\n");
        printf("(value > 0 represents how many) have been sent by another player to attack\n");
        printf("this player.  If zero, none have been sent.\n\n");
        if (strcmp(Arthur.userid, "dummy_Excalibur!_king") == 0) {
          printf("Arthur is a dummy king.  He cannot be attacked by thugs.\n");
          printf("Press a key to continue...\n");
          getch();
          changed = 0;
          } else {
          printf("Enter new Thug Number: ");
          gets(input);
          Arthur.thugnum = atoi(input);
          printf("Old thugnum is %d\n", Old.thugnum);
          printf("NEW thugnum is %d\n", Arthur.thugnum);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            Arthur.thugnum = Old.thugnum;
            break; } else {
            changed = 1; }
          }
        break;
case 17: printf("Thug Sender identifies the player gamename who sent the highwaymen or\n");
        printf("cutpurse against the player.  This name is revealed in the event the\n");
        printf("player has the appropriate amulet at the time of attack.\n\n");
        if (strcmp(Arthur.userid, "dummy_Excalibur!_king") == 0) {
          printf("Arthur is a dummy king.  He cannot be attacked by thugs.\n");
          printf("Press a key to continue...\n");
          getch();
          changed = 0;
          } else {
          printf("Enter new Thug Sender: ");
          gets(Arthur.thugsender);
          printf("Old thug sender is %s\n", Old.thugsender);
          printf("NEW thug sender is %s\n", Arthur.thugsender);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            strcpy(Arthur.thugsender, Old.thugsender);
            break; } else {
            changed = 1; }
          }
        break;
case 18: printf("Thug taunt is a message of up to 75 characters which is sent in the event\n");
        printf("the highwaymen or cutpurse succeed.  It is assigned by the sender.\n\n");
        if (strcmp(Arthur.userid, "dummy_Excalibur!_king") == 0) {
          printf("Arthur is a dummy king.  He cannot be attacked by thugs.\n");
          printf("Press a key to continue...\n");
          getch();
          changed = 0;
          } else {
          printf("Enter new Thug Taunt (Max. 75 chars): ");
          gets(Arthur.thugtaunt);
          printf("Old taunt is %s\n", Old.thugtaunt);
          printf("NEW taunt is %s\n", Arthur.thugtaunt);
          printf("Okay? (Y/n) ");
          if (toupper(getche()) == 'N') {
            strcpy(Arthur.thugtaunt, Old.thugtaunt);
            break; } else {
            changed = 1; }
          }
        break;
case 19: printf("Flags2 is a set of bit flags used to track certain events or states in the\n");
        printf("game.  The value is calculated by summing the following items.  If a\n");
        printf("flag is true, the value is used in the sum, otherwise the value for\n");
        printf("that flag is zero.\n");
        printf("Player can get out of Camelot one time without paying taxes = 1\n");
        printf("Player possesses an additive to make potions work correctly = 2\n");
        printf("Player has temporarily improved odds at jousting            = 4\n\n");
        printf("Enter new flags2: ");
        gets(input);
        Arthur.flags2 = atoi(input);
        printf("Old flags2 is %u\n", Old.flags2);
        printf("NEW flags2 is %u\n", Arthur.flags2);
        printf("Okay? (Y/n) ");
        if (toupper(getche()) == 'N') {
          Arthur.flags2 = Old.flags2;
          break; } else {
          changed = 1; }
        break;
case 20: printf("Free Jousts is the number of free jousting passes a player has, which\n");
        printf("were given to him or her by a citizen of Camelot.\n\n");
        printf("Enter new number of Free Jousts: ");
        gets(input);
        Arthur.freejousts = atoi(input);
        printf("Old free jousts is %u\n", Old.freejousts);
        printf("NEW free jousts is %u\n", Arthur.freejousts);
        printf("Okay? (Y/n) ");
        if (toupper(getche()) == 'N') {
          Arthur.freejousts = Old.freejousts;
          break; } else {
          changed = 1; }
default: break; }
      }

    if (mark_for_delete != 0) {
      k = BTRV(4, P_B, &Arthur, &Alen, keybuf, 0);
      return(0);
      } else if (changed != 0) k = BTRV(3, P_B, &Arthur, &Alen, keybuf, 0);
    if ((k = refresh()) == 0) return(0);
    if (k == 1) return(1);
    w = 99;
    }
  return(0);
}

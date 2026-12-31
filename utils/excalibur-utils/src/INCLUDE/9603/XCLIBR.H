/*  XCLIBR.H : the player record of Excalibur!, a line of XCLPLYRS.DAT.

    The offline utilities include it from the source directory of the game
    module.  This is the version of 31 March 1996, C:\WGSERV\SRC, and of
    10 April 1996, C:\BBSV6\SRC, used by XCLPLEDT and the April programs:
    the first three of the spare characters became pktdest.

    The names of the members are those of the debug tables in the released
    programs.  272 bytes. */







struct userspecific {
   char userid[30];                 /* the user-ID of the BBS             */
   char location[3];                /* where on the map, "A0" to "Z9"     */
   long wealth;                     /* gold in the player's castle        */
   char title[9];                   /* Sir, Lady, Duke, ...               */
   char gamename[30];               /* the name in the game               */
   char date[9];                    /* the day last played                */
   unsigned int retinue;            /* knights that follow the player     */
   unsigned int potions; /* Potions in the player's inventory. */
   int gooddeeds; /* Good deeds credited to the player. */
   unsigned int flags; /* Packed player status flags. */
   unsigned int movestoday; /* Moves taken during the current day. */
   unsigned int jouststoday; /* Jousts entered during the current day. */
   unsigned int defeatstoday; /* Defeats incurred during the current day. */
   long purse;                      /* gold carried                       */
   int thugnum;                     /* thugs sent after the player,       */
   char thugsender[30];             /* by whom,                           */
   char thugtaunt[76];              /* and with what words                */
   long vault;                      /* gold in the bank                   */
   long map[10];                    /* the places seen, a bit each        */
   unsigned int flags2; /* Additional player status flags introduced in 2.1. */
   int temp1; /* Spare word in the player record. */
   unsigned int freejousts; /* Free jousts tracked by the player record. */
   char pktdest[3];                 /* a place on the map                 */
   char tempstr[8]; /* Spare character storage. */
   };

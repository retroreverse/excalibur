/*  XCLFIEFS.H : the records of the land and of the messages of Excalibur!
                                                             25 Dec 1995  */

enum landscape {City, Desert, Swamp, Forest, Plain, Mountain};

struct town {                       /* XCLCITYS.DAT: a city, 38 bytes     */
   char owner[30];                  /* the player who holds it            */
   int basetax;                     /* the rate                           */
   unsigned int tax;                /* what has piled up                  */
   int flags;                       /* 1  the King has collected          */
                                    /* 2  the leaders are alive           */
                                    /* 4  the owner refuses to pay        */
   int citynum;                     /* key 1; counties.citynum points here */
   };

/* XCLCNTYS.DAT: one place on the map, 32 bytes */
struct counties {
   char name[21]; /* +0x00 County name. */
   enum landscape terrain; /* Terrain classification used when displaying the map tile. */
   long knights;                    /* the garrison                       */
   int citynum;                     /* -1 when it is not a city           */
   char location[3];                /* key 0, "A0" to "Z9"                */
   };
/* XCLMSGS.DAT: a message waiting for a player, 479 bytes */
struct messages {
   char Toline[30]; /* +0x00 Recipient of the waiting message. */
   char Date[9]; /* +0x1E Date text saved with the message. */
   char Body[401]; /* +0x27 Message body. */
   char Fromtitle[9]; /* +0x1B8 Sender's title. */
   char Fromline[30]; /* +0x1C1 Sender's name. */
   };

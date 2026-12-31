/*  XCLFIEFS.H : the records of the land and of the messages of Excalibur!
                                                       as they were in 1995 */

enum landscape {City, Desert, Swamp, Forest, Plain, Mountain};

struct town {                       /* XCLCITYS.DAT: a city, 38 bytes     */
   char owner[30];                  /* the player who holds it            */
   int basetax;                     /* the rate                           */
   int tax;                         /* what has piled up                  */
   int flags;                       /* 1  the King has collected          */
                                    /* 2  the leaders are alive           */
                                    /* 4  the owner refuses to pay        */
   int citynum;                     /* key 1; counties.citynum points here */
   };

/* XCLCNTYS.DAT: one place on the map, 30 bytes */
struct counties {
   char name[21]; /* +0x00 County name. */
   enum landscape terrain; /* Terrain classification used when displaying the map tile. */
   int knights;                     /* the garrison                       */
   int citynum;                     /* -1 when it is not a city           */
   char location[3];                /* key 0, "A0" to "Z9"                */
   };

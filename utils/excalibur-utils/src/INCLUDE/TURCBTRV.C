/*  TURCBTRV.C : the C interface to the Btrieve record manager, single and
    multi user, for all memory models of Turbo C and Borland C++.

    Every program of this set includes this text instead of linking it.  The
    single-user manager answers on interrupt 7Bh, the multi-user one (BMULTI,
    WGSERV) on 2Fh.  The names are those of the programs' own debug tables. */

#include <dos.h>

#define BTR_ERR     20             /* status: record manager not loaded    */
#define BTR_INT     0x7B           /* single-user interrupt                */
#define BTR2_INT    0x2F           /* multi-user interrupt                 */
#define BTR_OFFSET  0x33           /* where the handler of 7Bh begins      */
#define VARIABLE_ID 0x6176         /* 'va': variable length records        */
#define _2FCODE     0xAB00         /* function code of the multi-user one  */
#define DOS_INT     0x21
#define TASK_INT    0x7F           /* gives the time slice away            */
#define false       0
#define true        (!false)

#if defined(__TINY__) || defined(__SMALL__) || defined(__MEDIUM__)
#define NEARDATA 1
#endif

/*  kept from call to call: the number the multi-user manager gave us, whether
    it is that one, and whether we have looked yet */




static unsigned int ProcId = 0;
static char MULTI = false;
static char VSet = false;

int BTRV(OP, POS_BLK, DATA_BUF, DATA_LEN, KEY_BUF, KEY_NUM)
int OP;
char *POS_BLK;
char *DATA_BUF;
int *DATA_LEN;
char *KEY_BUF;
int KEY_NUM;
{
/* for the interrupts */
union REGS b_regs;

struct SREGS b_sregs;

struct BTRIEVE_PARMS {             /* the block the record manager reads   */
   char *BUF_OFFSET;               /* the caller's data buffer             */
#if NEARDATA
   int BUF_SEG;
#endif
   int BUF_LEN;                    /* its length                           */
   char *CUR_OFFSET;               /* the currency block of the file       */
#if NEARDATA
   int CUR_SEG;
#endif
   char *FCB_OFFSET;               /* the file control block               */
#if NEARDATA
   int FCB_SEG;
#endif
   int FUNCTION;                   /* the operation                        */
   char *KEY_OFFSET;               /* the caller's key buffer              */
#if NEARDATA
   int KEY_SEG;
#endif
   char KEY_LENGTH;                /* its length                           */
   char KEY_NUMBER;                /* the key to use                       */
   int *STAT_OFFSET;               /* where the status goes                */
#if NEARDATA
   int STAT_SEG;
#endif
   int XFACE_ID;                   /* the language interface               */

   } XDATA;

int STAT = 0;

/*  Look for the multi-user manager on the first call: DOS 3 or later, and
    its answer to interrupt 2Fh is 'M'. */


if (!VSet)
   {
   VSet = true;
   b_regs.x.ax = 0x3000;
   int86x(DOS_INT, &b_regs, &b_regs, &b_sregs);
   if ((b_regs.x.ax & 0x00FF) >= 3)
      {
      b_regs.x.ax = _2FCODE;
      int86x(BTR2_INT, &b_regs, &b_regs, &b_sregs);
      MULTI = ((b_regs.x.ax & 0x00FF) == 'M');
      }
   }

if (!MULTI)
   {
   b_regs.x.ax = 0x3500 + BTR_INT;
   int86x(DOS_INT, &b_regs, &b_regs, &b_sregs);
   if (b_regs.x.bx != BTR_OFFSET)
      return(BTR_ERR);
   }

/*  The parameter block is built on the stack; the position block of
    the caller holds the file control block and, from its byte 38 on,
    the currency block. */

segread(&b_sregs);




/*  With 16-bit data pointers the block needs the segments as well. */
#if NEARDATA
XDATA.BUF_SEG = XDATA.CUR_SEG = XDATA.FCB_SEG = XDATA.KEY_SEG =
   XDATA.STAT_SEG = b_sregs.ss;
#endif
XDATA.FUNCTION = OP;
XDATA.STAT_OFFSET = &STAT;
XDATA.FCB_OFFSET = POS_BLK;
XDATA.CUR_OFFSET = POS_BLK + 38;
XDATA.BUF_OFFSET = DATA_BUF;
XDATA.BUF_LEN = *DATA_LEN;
XDATA.KEY_OFFSET = KEY_BUF;
XDATA.KEY_LENGTH = 255;
XDATA.KEY_NUMBER = KEY_NUM;
XDATA.XFACE_ID = VARIABLE_ID;

/*  Call the manager with ds:dx at the block.  The multi-user one may
    be busy: then give the time slice away and ask again. */



b_regs.x.dx = (int) &XDATA;
b_sregs.ds = b_sregs.ss;
if (!MULTI)
   int86x(BTR_INT, &b_regs, &b_regs, &b_sregs);
else
   {
   while (true)
      {
      b_regs.x.ax = 1;
      if ((b_regs.x.bx = ProcId) != 0)
         b_regs.x.ax = 2;
      b_regs.x.ax += _2FCODE;
      int86x(BTR2_INT, &b_regs, &b_regs, &b_sregs);
      if ((b_regs.x.ax & 0x00FF) == 0) break;

      b_regs.x.ax = 0x0200;
      int86x(TASK_INT, &b_regs, &b_regs, &b_sregs);
      }
   if (ProcId == 0) ProcId = b_regs.x.bx;
   }

*DATA_LEN = XDATA.BUF_LEN;
return(STAT);
}

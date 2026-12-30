/***************************************************************************
 *                                                                         *
 *   BTRV.C                                                                *
 *                                                                         *
 *   The C interface to the Btrieve record manager, the one function BTRV  *
 *   that every Btrieve call of the two utilities goes through: the        *
 *   player editor XCLPLEDT (open, stat, get, update, delete and close of  *
 *   the player file XCLPLYRS.DAT) and the message reader XCLRDMSG (open,  *
 *   stat, get, delete and close of the message file XCLMSGS.DAT) link     *
 *   this one text.  It talks to the single-user record manager through    *
 *   DOS interrupt 7Bh, or to the multi-user one through interrupt 2Fh,    *
 *   whichever is loaded.  The game module does not use it: it calls the   *
 *   Btrieve routines of the BBS.                                          *
 *                                                                         *
 *   The original's file name is not known; BTRV.C is a chosen name.       *
 *                                                                         *
 **************************************************************************/
#include <dos.h>
#include "btrv.h"

#define BTR_ERR 20         /* status: record manager not loaded    */
#define BTR_INT 0x7B       /* single-user record manager interrupt */
#define BTR2_INT 0x2F      /* multi-user record manager interrupt  */
#define BTR_OFFSET 0x33    /* offset its interrupt vector must have*/
#define VARIABLE_ID 0x6176 /* "va": variable-length record marker  */
#define _2FCODE 0xAB00     /* int 2Fh function: multi-user request */

/*
The interface's three variables are initialised to 0, so they stand in the
program's data segment (DGROUP 00AA-00AD in both programs), not in the
uninitialised part, and they are defined in this order, which is their
address order:

     00AA  proc_id      the process id the multi-user record manager gave
                        this program on its first call (0 until then)
     00AC  multi_user   1 when the multi-user record manager answered "M"
     00AD  checks_done  1 once the DOS version and the multi-user test ran
*/
static unsigned proc_id = 0; /* multi-user process id (0 = none yet)  */
static char multi_user = 0;  /* 1 = multi-user record manager         */
static char checks_done = 0; /* 1 = the one-time test has been done   */

/*
The Btrieve record manager's C interface.  Every Btrieve call of the program
goes through this one function: op is the operation (0 open, 1 close, 3
update, 4 delete, 6 get next, 12 get first, 15 stat, 22 get position, 23
get direct; the player editor uses 0, 1, 3, 4, 6, 12 and 15, the message
reader 0, 1, 4, 6, 12, 15, 22 and 23), posblk the file's
128-byte position block (the current-record part of it is 38 bytes in),
databuf the record buffer, datalen the length of that buffer (read on entry,
set to the length the record manager returns), keybuf the key buffer and
keynum the key number.  Returns the record manager's status (0 = good), or
20 when no record manager is loaded.
The first call finds out which record manager there is: from DOS 3 on it
asks the multi-user manager (interrupt 2Fh, function AB00h; the answer 'M'
in AL says it is there), otherwise the single-user manager must have set
interrupt 7Bh (its vector's offset is 0033h).  The call is then made
through a parameter block on the stack: with interrupt 7Bh for the
single-user manager, or with interrupt 2Fh for the multi-user one, which
is repeated (after a pause through interrupt 7Fh) until it accepts the
request and which hands out a process id on the first call.
Original address: XCLPLEDT 0000:02C2, XCLRDMSG 0000:02C2.
*/
int BTRV(                /* make one Btrieve call                */
         int op,         /*   the Btrieve operation              */
         char posblk[],  /*   the file's position block          */
         char databuf[], /*   the record buffer                  */
         int* datalen,   /*   its length (in and out)            */
         char keybuf[],  /*   the key buffer                     */
         int keynum)     /*   the key number                     */
{
  union REGS b_regs;
  struct SREGS b_sregs;
  struct BTRIEVE_PARMS { /* the record manager's parameter    */
    char* buf_offset;    /*   block, filled in on the stack   */
    int buf_seg;         /*   data buffer                     */
    int buf_len;         /*   its length                      */
    char* cur_offset;    /*   current-record part of the      */
    int cur_seg;         /*   position block                  */
    char* fcb_offset;    /*   position block                  */
    int fcb_seg;
    int function;     /*   the operation                   */
    char* key_offset; /*   key buffer                      */
    int key_seg;
    char key_length;  /*   255: the longest possible       */
    char key_number;  /*   the key number                  */
    int* stat_offset; /*   where the status is returned    */
    int stat_seg;
    int xface_id; /*   'va': variable-length records   */
  } xdata;
  int stat;

  stat = 0;
  if (!checks_done) { /* the first call only:              */
    checks_done = 1;
    b_regs.x.ax = 0x3000; /*   DOS version (AL = major)        */
    int86x(0x21, &b_regs, &b_regs, &b_sregs);
    if ((b_regs.x.ax & 0x00FF) >= 3) {
      b_regs.x.ax = _2FCODE; /*   is the multi-user manager there */
      int86x(BTR2_INT, &b_regs, &b_regs, &b_sregs);
      multi_user = ((b_regs.x.ax & 0xFF) == 'M');
    }
  }
  if (!multi_user) {                /* single-user: is interrupt 7Bh set */
    b_regs.x.ax = 0x3500 + BTR_INT; /*   get the vector                  */
    int86x(0x21, &b_regs, &b_regs, &b_sregs);
    if (b_regs.x.bx != BTR_OFFSET) {
      return (BTR_ERR); /*   no record manager loaded        */
    }
  }
  segread(&b_sregs);
  xdata.buf_seg = xdata.cur_seg = xdata.fcb_seg = xdata.key_seg =
      xdata.stat_seg = b_sregs.ss;
  xdata.function = op;
  xdata.stat_offset = &stat;
  xdata.fcb_offset = posblk;
  xdata.cur_offset = posblk + 38;
  xdata.buf_offset = databuf;
  xdata.buf_len = *datalen;
  xdata.key_offset = keybuf;
  xdata.key_length = 255;
  xdata.key_number = keynum;
  xdata.xface_id = VARIABLE_ID;
  b_regs.x.dx = (int)&xdata;
  b_sregs.ds = b_sregs.ss;
  if (!multi_user) {
    int86x(BTR_INT, &b_regs, &b_regs, &b_sregs);
  } else {
    while (1) {
      b_regs.x.ax = 1; /*   request 1: first call           */
      if ((b_regs.x.bx = proc_id) != 0) {
        b_regs.x.ax = 2; /*   request 2: with a process id    */
      }
      b_regs.x.ax += _2FCODE;
      int86x(BTR2_INT, &b_regs, &b_regs, &b_sregs);
      if ((b_regs.x.ax & 0x00FF) == 0) {
        break; /*   accepted                        */
      }
      b_regs.x.ax = 0x0200; /*   busy: pause, then try again     */
      int86x(0x7F, &b_regs, &b_regs, &b_sregs);
    }
    if (proc_id == 0) {
      proc_id = b_regs.x.bx; /*   keep the process id handed out  */
    }
  }
  *datalen = xdata.buf_len;
  return (stat);
}

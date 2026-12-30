/***************************************************************************
 *                                                                         *
 *   BTRV.H                                                                *
 *                                                                         *
 *   The Btrieve record manager's C interface of the two utilities (the    *
 *   function BTRV of BTRV.C, which the player editor XCLPLEDT and the     *
 *   message reader XCLRDMSG link): its prototype, and the layout of the   *
 *   stat buffer that both programs ask for with operation 15.             *
 *   XCLPLEDT.H and XCLRDMSG.H include it.                                 *
 *                                                                         *
 **************************************************************************/

#ifndef BTRV_H
#define BTRV_H

/*
What the Btrieve record manager returns for operation 15 (stat) in the
680-byte stat buffer.  Both utilities read three members of it: the record
length, the page size and the record count.  The member between them is
used by neither program (in Btrieve's description of the stat buffer it is
the number of keys).
*/
struct stat_buf {
  int reclen;       /* record length of the file (+0x00)         */
  int pagesize;     /* page size of the file (+0x02)             */
  int unused_nkeys; /* number of keys, not used (+0x04)          */
  long nrecs;       /* number of records in the file (+0x06)     */
  char rest[670];   /* the rest of the buffer, not used          */
};

int BTRV(int op, char* posblk, char* databuf, int* datalen, char* keybuf,
         int keynum);

#endif /* BTRV_H */

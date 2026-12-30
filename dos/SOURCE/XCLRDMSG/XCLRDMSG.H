/***************************************************************************
 *                                                                         *
 *   XCLRDMSG.H                                                            *
 *                                                                         *
 *   Excalibur! message reader: what the program's source file needs.      *
 *   XCLRDMSG.C is the reader, which shows every record of the game's      *
 *   message file XCLMSGS.DAT and lets the sysop delete it or keep it.     *
 *   The Btrieve record manager's C interface BTRV is ..\SHARED\BTRV.C,    *
 *   which the player editor XCLPLEDT links too; this header includes its  *
 *   prototype, ..\SHARED\BTRV.H.  The message record (struct xmsg) is the *
 *   game module's own layout, kept once for both programs in              *
 *   ..\SHARED\XCLRECS.H, which this header includes too.                  *
 *                                                                         *
 **************************************************************************/

#ifndef XCLRDMSG_H
#define XCLRDMSG_H

#include "btrv.h"    /* BTRV, the Btrieve interface (SHARED) */
#include "xclrecs.h" /* struct xmsg, the record (SHARED)     */

void main(void);

#endif /* XCLRDMSG_H */

/***************************************************************************
 *                                                                         *
 *   XCLPLEDT.H                                                            *
 *                                                                         *
 *   Excalibur! player editor: what XCLPLEDT.C needs.  XCLPLEDT.C is the   *
 *   editor, which reads every record of the player file XCLPLYRS.DAT,     *
 *   shows it and lets the sysop change, delete or keep it.  The Btrieve   *
 *   record manager's C interface BTRV is ..\SHARED\BTRV.C, which the      *
 *   message reader XCLRDMSG links too; this header includes its           *
 *   prototype, ..\SHARED\BTRV.H.  The player record (struct player) is    *
 *   the game module's own layout, kept once for both programs in          *
 *   ..\SHARED\XCLRECS.H, which this header includes too.                  *
 *                                                                         *
 **************************************************************************/

#ifndef XCLPLEDT_H
#define XCLPLEDT_H

#include "btrv.h"    /* BTRV, the Btrieve interface (SHARED) */
#include "xclrecs.h" /* struct player, the record (SHARED)   */

void main(void);

#endif /* XCLPLEDT_H */

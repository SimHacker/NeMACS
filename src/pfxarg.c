/* pfxarg.c	support for prefix arguments
 *
 *		Copyright(c) 1984,1987	Unipress Software, Inc.
 *		Copyright(c) 1981,1980	James Gosling
 */

#include <ctype.h>
#include "config.h"
#include "defs.h"
#include "messages.h"

#include "buffer.h"

#include "DspTextFrame.h"

#include "exob.h"

#include "keyboard.h"		/* for CMDlastKeyStruck */

/*********************  supplying prefix arguments  *************************/

hidden          ArgumentPrefixcnt;

hidden WiredFunction
WArgumentPrefix ()
{
    if (ArgState == NoArg) {
	PrefixArg = 4;

	ArgumentPrefixcnt = 1;
    } else {
	PrefixArg *= 4;

	ArgumentPrefixcnt++;
    }
    ArgState = PreparedArg;
    return (0);
}

hidden WiredFunction
WMinus ()
{
    if (ArgState == HaveArg && ArgumentPrefixcnt > 0) {
	PrefixArg = -PrefixArg;
	ArgumentPrefixcnt = -1;
	ArgState = PreparedArg;
	return (0);
    }
    (void) WSelfInsert (-1);
    return (0);
}

hidden WiredFunction
WDigit ()
{
    if (ArgState == HaveArg) {
	if (ArgumentPrefixcnt)
	    PrefixArg = 0;
	if (PrefixArg < 0 || ArgumentPrefixcnt < 0)
	    PrefixArg = PrefixArg * 10 - (CMDlastKeyStruck - '0');
	else
	    PrefixArg = PrefixArg * 10 + CMDlastKeyStruck - '0';
	ArgumentPrefixcnt = 0;
	ArgState = PreparedArg;
	return (0);
    }
    (void) WSelfInsert (-1);
    return (0);
}

hidden WiredFunction
WMetaMinus ()
{
    ArgumentPrefixcnt = -1;
    PrefixArg = -PrefixArg;
    ArgState = PreparedArg;
    return (0);
}

hidden WiredFunction
WMetaDigit ()
{
    if (ArgState == HaveArg) {
	if (ArgumentPrefixcnt)
	    PrefixArg = 0;
	if (PrefixArg < 0 || ArgumentPrefixcnt < 0)
	    PrefixArg = PrefixArg * 10 - (CMDlastKeyStruck - '0');
	else
	    PrefixArg = PrefixArg * 10 + CMDlastKeyStruck - '0';
	ArgumentPrefixcnt = 0;
	ArgState = PreparedArg;
	return (0);
    } else {
	PrefixArg = CMDlastKeyStruck - '0';
	ArgumentPrefixcnt = 0;
	ArgState = PreparedArg;
	return (0);
    }
}

/***********************************************************************\
* 								        *
* 			  module initialization			        *
* 								        *
\***********************************************************************/

visible
SymsOfPfxArg ()
{
    DefOperator ("argument-prefix",	WArgumentPrefix);
    DefOperator ("digit",		WDigit);
    DefOperator ("meta-digit",		WMetaDigit);
    DefOperator ("meta-minus",		WMetaMinus);
    DefOperator ("minus",		WMinus);

}

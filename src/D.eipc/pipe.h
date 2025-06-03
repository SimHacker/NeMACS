/* pipe.h	    header file for EIPC code using named pipes (fifos)
 *
 *		Copyright(c) 1988	Unipress Software, Inc.
 */

/* SessionAddr uniquely identifies an Emacs session.  Currently this is a
 * kludge to provide both local connections where the name of the terminal
 * device is known, and connections to other machines where the minor number
 * of the terminal device is known.  (Note that the minor number does not
 * necessarily uniquely identify a terminal on the remote system.)
 *
 * The port address corresponding to the given hostname, ttyname,
 * and portnum parameters as follows:
 *
 *		    host	ttyname	    portnum
 *		 |---------------------------------------
 * foreign host: |  hostname	dont-care   IPC port number
 *		 |
 * local host:	 |  NULL or	tty name    0
 *		 |  localhost
 */
typedef struct {
    char    *host;
    char    *ttyname;
    int	     portnum;
} SessionAddr;

#define DefaultSessionName	    "@localhost"
#define DefaultListenerName	    "@localhost"
#define SessionNameDescription	    "ttyname@host;port"

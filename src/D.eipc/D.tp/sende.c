#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <sys/file.h>
#include <sys/time.h>
#include <signal.h>
#include <errno.h>
#include <stdio.h>

#include "daemon.h"

main ()
{
    TABENT tabent;
    int the_socket;
    struct sockaddr_in sin;
    struct hostent *hp;
    char comnd;
    int	 entno;

    bzero (&tabent, sizeof(TABENT));
    
    printf("Comnds:");
    printf("\tLookup\n\tRemove\n\tInsert\n\tQuitXX\n\tDumpXX\n");
    printf("\tZero\n\tAck\n");
    printf("Comnd? (LRIQDZA):");
    scanf("%1s", &comnd);

    switch (comnd) {
	case 'Q':
	    tabent.u_comd[0] = QUITXX;
	    break;
	case 'D':
	    tabent.u_comd[0] = DUMPXX;
	    break;
	case 'I':
	    tabent.u_comd[0] = INSERT;
	    break;
	case 'R':
	    tabent.u_comd[0] = REMOVE;
	    break;
	case 'L':
	    tabent.u_comd[0] = LOOKUP;
	    break;
	case 'Z':
	    tabent.u_comd[0] = ZEROXX;
	    break;
	case 'A':
	    tabent.u_comd[0] = ACKXXX;
	    break;
	default:
	    fprintf(stderr,"Wrong\n");
	    exit(1);
	    break;
    }
    
    if (comnd == 'Q' || comnd == 'D' || comnd == 'Z' || comnd == 'A')
	goto Stuff;

    if (comnd == 'L') {
	printf("Entry #:");
	scanf("%d", tabent.u_data);
    }

    printf("Name:");
    scanf("%s", tabent.u_name);
    if (!strcmp(tabent.u_name,"NONE")) {
	strcpy(tabent.u_name, "");
    }
    printf("Host:");
    scanf("%s", tabent.u_host);
    if (!strcmp(tabent.u_host, "NONE")) {
	strcpy(tabent.u_host,"");
    }
    printf("Tty :");
    scanf("%s", tabent.u_ttyn);
    if (!strcmp(tabent.u_ttyn,"NONE")) {
	strcpy(tabent.u_ttyn,"");
    }
    printf("Pid :");
    scanf("%d", tabent.u_eipd);

Stuff:
    /* Now have the tabent struct filled, open the connection */
    /* and stuff it in there */

    if ((the_socket = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
	perror("socket");
	exit(1);
    }
    hp = gethostbyname ("localhost");
    sin.sin_port = EMACSPORT;
    sin.sin_family = hp->h_addrtype;
    bcopy(hp->h_addr, &sin.sin_addr, hp->h_length);

    if ((connect(the_socket, &sin, sizeof(struct sockaddr_in))) < 0) {
	perror("connect");
	exit(1);
    }
    
    if (sizeof(TABENT) != write(the_socket, &tabent, sizeof(TABENT))) {
	perror ("write");
	fprintf(stderr,"Write error on socket.\n");
    }

    if (comnd == 'L') {
	bzero(&tabent, sizeof(TABENT));
	read(the_socket, &tabent, sizeof(TABENT));

	printf("Ent#:\t%d\n",tabent.u_data[0]);
	printf("Name:\t%s\n",tabent.u_name);
	printf("Host:\t%s\n",tabent.u_host);
	printf("Tty :\t%s\n",tabent.u_ttyn);
	printf("Pid :\t%d\n",tabent.u_eipd[0]);
    }

    if (comnd == 'A') {
	read(the_socket, &tabent, sizeof(TABENT));
	printf("Responds %s\n", (tabent.u_comd[0] == ACKXXX)?("ok"):("error"));
    }

    close(the_socket);
}

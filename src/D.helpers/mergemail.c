/* mergemail.c    convert rmail snapshot folders into Unix mail files

SYNOPSIS
    mergemail [-d] [-c] emacs-mail-folder [unix-mail-folder]

DESCRIPTION
    Emacs-mail-folder is a directory that has been created by the Emacs
command rmail.  Unix-mail-folder is a file in Unix mail format, that is,
it contains many messages.  This tool merges the individual message files
found in the emacs-mail-folder with the unix-mail-folder.
(default:  $HOME/mbox).

    Unless given the -c option, mergemail simply appends the messages in the
emacs-mail-folder to the unix-mail-folder.

OPTIONS
    -d	    Delete the emacs-mail-folder after the merge.
    -c	    Check message collisions.  Messages in the unix-mail-folder
	    that are not in the emacs-mail-folder are preserved; otherwise,
	    the message in the unix-mail-folder is replaced by its version
	    from the emacs-mail-folder.  (Messages common to both folders are
	    determined by the Message-Id field.)
	    Messages contained only in the emacs-mail-folder are appended 
	    to the unix-mail-folder.

SEE ALSO
    collectmail.c
    rmail.ml	

FILES
    ~/mbox
    ~/Messages/<foldername>/*
*/

#include <stdio.h>
#include <ctype.h>
#include "config.h"	/* gives us system type */
#include "defs.h"

#include "SysTypes.h"	/* needed for struct stat members */
#include "SysError.h"	/* so we understand EBUSY error from exclusive-open */


#include "maildefs.h"
#include "SysTime.h"	    /* for time */
#include "stringdefs.h"
#include "SysDir.h"

#define mt_message_id	"<0000>"

FILE	    *mfp,	/*  global file pointers			*/
	    *newmfp;	/*      mfp - mailbox name file pointer         */
			/* 	newmfp - new mailbox name file pointer  */
			/*		 (the one being constructed)    */
			
char	    *mbdir,	    
		        /*  pointer to the message directory name array  */
	    *mbname,	
			/*  pointer to the mailbox name array  */
	    mbdirb[PATHLEN + 1],   
		        /*  The message directory name array  */
	    mbnameb[PATHLEN + 1];
		        /*  The mailbox name array  */

int	    chk_msg_collision_option;

struct N {
    char    mid[PATHLEN + 1],    /* message id */
    	    fname[PATHLEN + 1];  /* associated rmail file */
    struct N	*next;
};

main(argc, argv)
int argc;
char **argv;
{
    char    nunxmailf[PATHLEN + 1], 
	    letter[PATHLEN + 1],
	    command[2*PATHLEN + 4], 
	    messageid[DATELEN + 1];
    long    smfp, emfp;
    int	    replace 	  = FALSE, 
	    hasid   	  = FALSE, 
	    delete_option = FALSE, 
	    i;

    struct N	*idlist_h = NULL;
    struct N	*idlist_t = NULL;

    chk_msg_collision_option = FALSE;
    /*  Read command line arguments  */
    i = 1;
    while (i<argc && argv[i][0] == '-') {
	switch (argv[i][1]) {
	    case 'd':	
		delete_option = TRUE;
		++i;
		break;
	    case 'c':
		chk_msg_collision_option = TRUE;
		++i;
		break;
	}
    } /* while */
    
    /*  Read in value of emacs-mail-folder. It must be specified.
     */
    if (i >= argc) {
	Fprintf(stderr, "%s:  Missing argument 1\n", argv[0]);
	Fprintf(stderr, "Usage: %s [-d] [-c] ", argv[0]); 
	Fprintf(stderr, "emacs-mail-folder [unix-mail-folder]\n");
	quit(1);
    }
    mbdir = argv[i];
    /*  strip trailing slashes (taken from collectmail.c)  */
    {
	register char *p;
	for (p = mbdir; *p; p++);
	while (*--p == '/')
	    *p = 0;
    }

    if (argc <= i+1) {
	/*  Use default mail box name, ~/mbox  */
	Sprintf(mbnameb, "%s/mbox", getenv("HOME"));
	mbname = mbnameb;
    }
    else {
        mbname = argv[i+1];
    }

    if (list_ids(mbdir, &idlist_h, &idlist_t) == 1) quit(1);

    if (idlist_h == NULL) {
	Fprintf(stderr, "%s:  Rmail folder %s is empty.\n", argv[0],
			mbdir);
	if (delete_option) {
	    /*  Remove the directory, mbdir */
	    Sprintf(command, "rm -r %s", mbdir);
	    system(command);
	}
    	quit(0);
    }
/*{
    struct N	*temp;
    temp = idlist_h;
    while (temp) {
	Fprintf (stderr, "%s\n", temp->fname);
	temp = temp->next;
    }
}*/
    if (chk_msg_collision_option) {
        /*  Create the "construction" file for the new unix mail folder  */
	Sprintf(nunxmailf, "%s/newbox-%08x", getenv("HOME"), time(0));

        /*  Open files  */
    
	/*  Open the mail box for reading  */
	mfp = fopen(mbname, "r");

	newmfp = fopen(nunxmailf, "w");
	if (newmfp == NULL) {
	    Fprintf (stderr, "%s: Error %d encountered while trying to",
		     argv[0], errno);
	    Fprintf (stderr, " create the temporary file %s.\n", 
		     nunxmailf);
	    quit (1);
	}

	/*  Enter the following loop only if mbname exists  */
	while (mfp) {
	    smfp = ftell(mfp);
	    hasid = getnext(mfp, messageid, &emfp, sizeof messageid);
	    if (smfp == emfp) {
		/*  Then we've reached the end of file */
		break;
	    }
	    replace = FALSE;
	    if (hasid) {
		replace = searchid(messageid, &idlist_h, &idlist_t, letter);
	    }
	    /*  If the entry in the unix mail file contains a message id,
	     *  getnext returns 1, and the message id is stored in the array.
	     *  Otherwise, getnext returns 0.
	     *  The variable empf will contain the ending position of the
	     *  entry in the unix mail file.
	     *  Searchid looks for messageid in the idlist.  If it is there,
	     *  the function returns 1, and the associated rmail filename is
	     *  returned in letter.  
	     */

            if (replace) {
	        writenew(letter, newmfp);
	    }
	    else {
		fseek(mfp, smfp, 0L);
		writeold(mfp, newmfp, emfp);
	    }
	}  /* while */
    } 
    else { /* collision option off - open mbname for appending */
	mfp = fopen(mbname, "a");
	if (mfp == NULL) {
	    Fprintf (stderr, "%s: Error %d encountered while trying to",
		     argv[0], errno);
	    Fprintf (stderr, " open %s.\n", mbname);
	    quit (1);
	}
    }

    /*  IF CHECKING FOR MESSAGE COLLISIONS:
	At this point, the current contents of mbname (default: ~/mbox)
        have either been copied into the new version or replaced by a
        letter from mbdir.  What's left is to copy any remaining letters 
	from mbdir to the new version.  Since searchid deleted entries 
	that also existed in the current contents of mbname, any entries 
	still in the idlist are letters not originally contained in mbname.
	IF NOT CHECKING FOR MESSAGE COLLISIONS:
	Append messages from mbdir to mbname.
     */
    {
        struct N	*temp;
	while (idlist_h) {
	    if (chk_msg_collision_option)
		writenew(idlist_h->fname, newmfp);
	    else {
		writenew(idlist_h->fname, mfp);
	    }
	    temp = idlist_h;
	    idlist_h = idlist_h->next;
	    cfree(temp);
	}
    }
    if (mfp)
	(void) fclose(mfp);
    if (chk_msg_collision_option) {
        (void) fclose(newmfp);
	Sprintf(command, "mv %s %s", nunxmailf, mbname);
	system(command); 
    }
    if (delete_option) {
	/*  Remove the directory, mbdir */
	Sprintf(command, "rm -r %s", mbdir);
	system(command);
    }
    quit(0);
}


/**********     WRITEOLD     **********/
writeold(mfp, nmfp, endpos)
FILE	*mfp,	    /*  The unix mail file pointer  */	
	*nmfp;	    /*  File pointer for unix mail file under construction  */
long	endpos;
{
    int c;

    if (mfp == NULL || nmfp == NULL)
	return;

    for (c = fgetc (mfp); ftell (mfp) != endpos; c = fgetc (mfp)) {
	(void) fputc (c, nmfp);
    }
    (void) fputc (c, nmfp);   /* output the last character */
    return (0);
}


/**********     WRITENEW     **********/
writenew(letter, nmfp)
char	*letter;
FILE	*nmfp;	    /*  File pointer for unix mail file under construction  */
{
    FILE    *lptr;
    char    c;

    if (nmfp == NULL) return;
    
    lptr = fopen (letter, "r");
    if (lptr == NULL) {
        perror ("mergemail");
	Fprintf (stderr, "Unable to merge letter %s from the\n", 
	         letter);
	Fprintf (stderr, "%s directory to the unix mail file %s\n", 
		 mbdir, mbname);
	return;
    }
    for (c = fgetc(lptr); c != EOF; c = fgetc (lptr))
	(void) fputc (c, nmfp);
    (void) fclose (lptr);
    return(0);
}


/**********     GETNEXT     **********/
getnext(fp, messageid, endpos, bufsiz)
FILE	*fp;
char	*messageid;
long	*endpos;
int	bufsiz;		/*  size of the array messageid  */

/*  Function which delineates a message in a unix mail file pointed to by
 *  fp, and returns the message id, if it exists, in the array messageid.
 *  It returns the end position of the message in the variable endpos.
 *  If the message id exists, the function returns a value of 1, otherwise 0.
 */
{
    char    line[1000];
    int	    inheader = 0, 
	    pastheader = 0, 
	    RationalSeparators = 0;

    if (fp == NULL) return(0);

    messageid[0] = '\0';
    for(;;) {
	line[0]	= '\0';
	if (fgets(line, sizeof line, fp) == 0) {
	    break;
	}

	if (line[0] == '\n') {
	    if (!inheader) {
		continue;
	    }
	    /*  If we're in the header field, a blank line signifies
	     *  the end of it  */
	    inheader = 0;
	    pastheader = 1;
	    continue;
	}

	/* check for the start of a new message */
	if (!inheader
		&& !RationalSeparators
		&& strncmp(line, "From ", 5)==0
		|| strncmp (line, "\003\n", 2) == 0) {
	    if (pastheader) {
		break;
	    }
	    inheader++;
	    if (line[0] == CTRLC) {
		RationalSeparators++;
		continue;
	    }
         }  /* if !inheader ... */

        if (inheader && messageid[0] == '\0') {
	    extractfield(line, "message-id:", messageid, bufsiz);
	}
    } /* end for(;;) */

    *endpos = ftell(fp) - strlen(line);
    /*  Reset file pointer to the beginning of the line just
     *  read, because it is the start of the next header field  
     */
    fseek(fp, *endpos, 0L);
    return (messageid[0] == '\0') ? 0 : 1;
}



/**********      LIST_IDS     **********/
list_ids(mail_folder_directory, head, tail)
char	    *mail_folder_directory;
struct N    **head, 
	    **tail;
{
    FILE	    *lfp;
    char	    letter[PATHLEN + 1], 
		    messageid[100];
    struct direct   *lpr;
    DIR		    *dpr;        /*  directory pointer  */
    int		    hasid;

    /*  Open the message directory  */
    dpr = opendir(mail_folder_directory);
    if (dpr == NULL) {
	Fprintf (stderr,"Error encountered while trying to");
	Fprintf (stderr," scan\n directory %s\n",
			mail_folder_directory);
	Fprintf (stderr,
		    "Either the directory can not be opened for reading,");
	Fprintf (stderr, "or it contains too many letters\n");
	return(1);
    }

    for (lpr = readdir(dpr); lpr != NULL; lpr = readdir(dpr)) {
	if (isletter(lpr)) {
            /*  Open a letter for reading  */
	    Strcpy (letter, mail_folder_directory);
	    Strcat (letter, "/");
	    Strcat (letter, lpr->d_name);
	    if (chk_msg_collision_option) {
	        lfp = fopen(letter, "r");
		if (lfp == NULL) {
		    perror("list_ids");
		    closedir(dpr);
		    return(1);
		}
		/*  Extract the Message-Id field from the letter  */
		messageid[0] = '\0';
		{
		char line[1000];
		while (fgets(line, sizeof(line), lfp) != NULL) {
		    if (hasid = extractfield(line, "message-id:", 
				     messageid, sizeof messageid)) {
			break;
		    }
		}   
		}
		(void) fclose(lfp);
	    }
	    else /* not checking message collisions */
		hasid = FALSE;

	    insertlist(head, tail, 
			(hasid ? messageid : mt_message_id), letter);
	}
    }
    closedir(dpr);
    return(0);
}


/**********     INSERTLIST     **********/
insertlist(head, tail, id, name)
struct N    **head, 
	    **tail;
char	    *id,
	    *name;
/*  Inserts id at the end of the list */

{

    struct N	*n;
    extern char *calloc ();

    n = (struct N *) calloc(1, sizeof(struct N));
    Strcpy (n->mid, id);
    Strcpy (n->fname, name);
    if (*tail) {
	(*tail)->next = n;
	n->next = NULL;
	*tail = n;
	return(0);
    }
    else {
	n->next=NULL;
	*head = *tail = n;
	return(0);
    }
}


/**********     SEARCHID     **********/
searchid(id, head, tail, fname)
char	*id, 
	*fname;
struct N    **head, 
	    **tail;

{
/*	If the message id "id" is found,
 *	the filename string is stored in "fname", the node is
 *	is deleted from the list, and the function returns 1.
 *	Otherwise, the function returns 0, and a null is stored in "fname"
 */
    struct N	*prevn, 
		*p;

    fname[0] = '\0';
    prevn = NULL;
    p = *head;
    while (p) {
	if (strcmp (id, p->mid) == 0) {
	    Strcpy (fname, p->fname);
	    if (prevn) {
		prevn->next = p->next;
	    }
	    else {
		*head = p->next;
	    }
           if (p == *tail) 
	       *tail = prevn;
           cfree(p);
	   return(1);
	}
	else {
	    prevn = p;
	    p = p->next;
	}
    }
    return(0);
}


/**********     QUIT     **********/
quit(code)
int code;
{
    if (mfp != NULL)
	(void) fclose(mfp);
    if (newmfp != NULL)
	(void) fclose (newmfp);
    exit(code);
}


/**********     ISLETTER     **********/
int 
isletter(entry)
struct direct *entry;
{
    extern  PrependExtension, 
	    BackupExtension, 
	    ChkpntExtension;
    char *t;

    if (entry->d_name[0] == '.') return (0);
    if (strncmp("Directory", entry->d_name, 9) == 0) return (0);
#if 0
    if (PrependExtension) {
	
	if ( (strlen(BackupExtension) > 0 &&
	      strncmp(entry->d_name, BackupExtension,
		      strlen(BackupExtension)) == 0)
	    ||
	     (strlen(ChkpntExtension) > 0 &&
	      strncmp(entry->d_name, ChkpntExtension, 
		      strlen(ChkpntExtension)) == 0))
	    return(0);
    }
    else {
	t = srindex(entry->d_name, BackupExtension);
	if (t != NULL && strcmp(t, BackupExtension) == 0)
	    return(0);
	t = srindex(entry->d_name, ChkpntExtension);
	if (t != NULL && strcmp(t, ChkpntExtension) == 0)
	    return(0);
    }
#endif
    return(1);
}


/**********     EXTRACTFIELD     **********/
/*   Taken from collectmail.c  by  James Gosling   */
static int
extractfield(line, field, buf, bufsz)
/* extract a field from a text line into the given buffer */
register char  *line;		/* where to look for the field */
register char  *field;		/* the field name */
register char  *buf;		/* the receiving buffer */
int		bufsz;		/* size of the receiving buffer */
{
#ifdef	CTEST
    char    *obuf = buf;
    char    *ofield = field;
#endif	/* CTEST */

    /* if the receiving buffer is nonempty this field is already filled */
    if (strlen(buf) > 0)
        return(0);

    /* skip leading whitespace in both field name and text */
    while (isspace(*field)) field++;
    while (isspace(*line)) line++;

#ifdef	CTEST
    Printf ("mergemail: compare \"%s\", \"%s\".\n", field, line);
#endif /* CTEST */
    /* compare each letter caseblind */
    for (; *field && *line; line++, field++)
	if (*field != (isupper(*line) ? tolower(*line) : *line))
	    return(0);

    /* fail if we dropped out before the end of the field */
    if (*field)
	return(0);

    /* skip whitespace */
    while (isspace (*line)) line++;

    /* and copy the value of the header field to the receiving buffer */
    while (--bufsz > 0 && *line != '\n' && (*buf++ = *line++));

    /* we found it, cap the string and return success */
    *buf++ = 0;
    return(1);
}




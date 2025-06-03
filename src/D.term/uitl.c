/*
 * uitl.c -- utilities for integrating text applications with linksvc
 *
 */
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <nse/linklib.h>
#include "uitl.h"

#define	TEXTEDIT_LINK_ASK_CLASS	"Sun textedit text line"

struct db_rec {
  char *dbname;
  ask_node_ptr file_list;
  char *curr_file;
  ask_node_ptr curr_file_nodelist;
  ask_node_ptr (*addfn)(), (*delfn)();
};

static struct db_rec dbinfo;


    	    	/* Declarations */

/* imports */

extern int	nselink_register(), nselink_unregister(),
		nselink_set_seln(); 
extern void	nselink_fast_ack();

/* exports */

static int	nselink_get_current_ask(),
		nselink_display_ask(),
		nselink_added(),
		nselink_deleted(),
 		nselink_confirm_ask(), 
		nselink_current_database();

static Nselink_svc_ops_rec	linksvc_ops = {
		nselink_get_current_ask,
		nselink_display_ask,
		nselink_added,
		nselink_deleted,
 		nselink_confirm_ask, 
		nselink_current_database
};




struct uitl_ops_rec {
  int       (*SearchFn)();
  int       (*GotoNodeFn)();
  int       (*SwitchFileFn)();
  int       (*RedisplayFn)();
  int       (*PopWindowFn)();
  int       (*CompareFn)();
  char      *(*CurrentFileFn)();
  char      *(*CurrentSelectionFn)();
};
static struct uitl_ops_rec uitl_ops;



ask_node_ptr uitl_new_node();
char *malloc();


/*
 * First cut at an application-specific key for text applications
 *
 *	- filename, terminated by a semicolon.  There is no escaping, so
 *	  funny things will happen if the filename contains a semicolon.
 *	- text to search for, null-terminated.  Text may be arbitrary,
 *	  but will probably be one line in the file.  The search uses the
 *	  text-subwindow verbatim byte-matching.
 */
#define SEPARATOR ';'


int uitl_make_ask (ask, askclass, label, abspath, max_text_len, ask_text)
	char		*ask;		/* out */
	char		*askclass;	/* out */
	char		*label;		/* out */
	char		*abspath;	/* in */
	int		max_text_len;	/* in */
	char            *ask_text;
{
	register char	*p;
	register char	*ask_text_start;
	char		*filename;
	char            atxt[256];
	int		pathname_len;
	int		text_len;
	int		filename_len;

	pathname_len = strlen(abspath) + 2;	/* add SEPARATOR, \0 */
	if (max_text_len > NSELINK_MAX_CLASS_LEN - pathname_len) {
		/* Don't return the entire line(s).  Possible alternative */
		/*   policy: if we can't fit it all, return ASK_TOOBIG.  */
		max_text_len = NSELINK_MAX_CLASS_LEN - pathname_len;
		if (max_text_len <= 0) {
			return NSELINK_ASK_TOOBIG;
		}
	}

	/*
	 * Build the ASK
	 */
	bcopy(abspath, ask, pathname_len - 2);
	ask_text_start = ask + pathname_len - 1;
	ask_text_start[-1] = SEPARATOR;

	*ask_text_start = 0;
	sprintf(atxt,"%s\n", ask_text); /* 'cause textedit appends a \n */
	strcat(ask_text_start, atxt);
        
	/*
	 * Now build the label (which the user sees) from the last component
	 * of the pathname and the text.  We juggle things pretty arbitrarily
	 * to make them fit and to make them legible.
	 * We strip leading and trailing whitespace (including \n) from the
	 *   text.
	 */
	if (label == NULL) {
		return OK;
	}
	if ( (filename = strrchr(abspath,'/')) == NULL ) {
		filename = abspath;
	} else {
		filename++;
	}
	filename_len = strlen(filename);
	if (filename_len > NSELINK_MAX_LABEL_LEN / 2) {
		filename_len = NSELINK_MAX_LABEL_LEN / 2;
	} else if (filename_len < 20) {
		/* Align the colons after reasonable-length filenames */
		filename_len = 20;
	}
	/*
	sprintf(label, "%-*s: ", filename_len, filename);
	*/
	sprintf(label, "%s: ", filename);
	while (isspace(*ask_text_start)) {
		ask_text_start++;
	}
	strncat(label, ask_text_start,
		NSELINK_MAX_LABEL_LEN - 1 - strlen(label)); 
	for (p = label + strlen(label) - 1; isspace(*p); --p) {
		/* We'll stop when we get back to the colon if not before */
		*p = 0;
	}
	/*
	 * Now build the right ask class
	 */
	strcpy(askclass, uitl_ask_class());
	return OK;
}


int uitl_decipher_ask(ask, pathname, search_string)
	char	*ask;
	char	*pathname;	/* MAXPATHLEN  chars */
	char	*search_string;	/* NSELINK_MAX_ASK_LEN chars */
{
	char	*s;
	int	pathname_len;


	s = strchr(ask, SEPARATOR);
	if (s == 0) {
		return NSELINK_ASK_INVALID;	/* Garbled ask */
	}
	pathname_len = s - ask;
	strncpy(pathname, ask, pathname_len);
	pathname[pathname_len] = 0;
	strcpy(search_string, s+1);
	return OK;
}

/* 
 * Since there may be users who have link databases containing this
 * unfortunate choice for an application class (it should have been
 * something like "ascii text") we provide a function that returns the
 * ask class that applications using uitl should use. Well, it's 
 * better than having everyone memorize what TEXTEDIT_LINK_ASK_CLASS
 * is!
 */
char *uitl_ask_class()
{
  return(TEXTEDIT_LINK_ASK_CLASS);
}



/*
 * returns the nodelist associate with filename. If filename is NULL then
 * the current filename returned by uitl_current_file() is used.
 */
ask_node_ptr uitl_get_nodelist(filename)
     char *filename;
{
  ask_node_ptr flist;

  if (strcmp(filename,"") == 0) { /* use current file */
    if (dbinfo.curr_file_nodelist != NIL)
      return(dbinfo.curr_file_nodelist->aux);
    else
      return(NIL);
  }
  else { /* search for the filelist */
    for (flist = dbinfo.file_list;
	 (flist != NIL) && (strcmp(flist->filename, filename) != 0);
	 flist=flist->next)
      ;
    if (flist != NIL)
      return(flist->aux);
    else
      return(NIL);
  }
}


/*
 * sets the nodelist associated with filename, If filename is NULL then
 * the current filename returned by uitl_current_file() is used. If filename
 * is not NULL and an entry for it is not found in the list of filenames then
 * an entry is created.
 */
uitl_set_nodelist(filename, node_list)
     char *filename;
     ask_node_ptr node_list;
{
  ask_node_ptr flist, new_entry;

  if (filename == NULL)
    flist = dbinfo.curr_file_nodelist;
  else
    for (flist=dbinfo.file_list;
   	 (flist != NIL) && (strcmp(flist->filename, filename) != 0);
         flist = flist->next)
      ;

  if (flist == NIL) { /* create a new entry for this filename */
    new_entry = uitl_new_node("",filename,"");
    new_entry->next = dbinfo.file_list;
    dbinfo.file_list = new_entry;
    new_entry->aux = node_list;
  }
  else {
    new_entry = flist->aux;
    flist->aux = node_list;
  }
}


/*
 * returns the node associated with ask.
 */
ask_node_ptr uitl_get_node(ask)
     char *ask;
{
  char pathname[MAXPATHLEN];
  char search_string[NSELINK_MAX_ASK_LEN];
  ask_node_ptr node_list;

  if (uitl_decipher_ask(ask, pathname, search_string) != OK)
    return(NIL);

  for (node_list = uitl_get_nodelist(pathname);
       node_list != NIL;
       node_list = node_list->next) {
    if (strcmp(node_list->ask, ask) == 0)
      return(node_list);
  }
  return(NIL);
}



/*
 * build a list of nodes from a link database. Uses nselink_each_ask_of_class
 * to map a function which adds nodes for each entry in the database that is
 * of the same class as uitl_ask_class()
 */
uitl_make_asklist_from_db(dbname)
     char *dbname;
{
 int not_used = 0;
 static int uitl_add_node_from_db();
  
 uitl_set_currdb(dbname);
 nselink_each_ask_of_class(dbname,
			   uitl_ask_class(),
			   uitl_add_node_from_db,
			   &not_used);
}


/*
 * get the name of the current link database.
 */
char *uitl_get_currdb()
{
  return(dbinfo.dbname);
}


/*
 * set the name of the current link database.
 */
int uitl_set_currdb(name)
     char *name;
{
  	/* destroy previous information */
  	dbinfo.file_list = NIL;
  	if (name == NULL)    /* jcp */
		dbinfo.dbname = NULL;
  	else {
  		dbinfo.dbname = (char *)malloc(strlen(name) + 1);
  		strcpy(dbinfo.dbname, name);
	}
}



/*
 * a wrapper function used only for nselink_each_ask_of_class
 */
static int uitl_add_node_from_db(class, ask, not_used)
     char *class, *ask;
     int  *not_used;
{
  if (strcmp(class, uitl_ask_class()) != 0)
    return;
  uitl_add_node(ask, class, uitl_get_currdb(), NIL);
}




/*
 * return the current uitl file.
 */
char *uitl_current_file()
{
  return(dbinfo.curr_file);
}



/*
 * change uitl's idea of which file is of current interest.
 */
int uitl_set_current_file(full_pathname)
     char *full_pathname;
{
  ask_node_ptr flist;

  free(dbinfo.curr_file);
  dbinfo.curr_file = (char *)malloc(strlen(full_pathname)+1);
  strcpy(dbinfo.curr_file, full_pathname);
  for (flist=dbinfo.file_list;
       (flist != NIL) && (strcmp(flist->filename, full_pathname) != 0);
       flist = flist->next)
    ;
  dbinfo.curr_file_nodelist = flist;
}



/*
 * add a node to the lists of links. Deciphers the ask into its filename
 * and searchstring components and then adds the link to the filename's 
 * list of nodes. user_info is a pointer to an arbitrary structure that 
 * the user wants associated with this node. For example, this could be 
 * a pointer to a structure containing some display info.
 */
int uitl_add_node(ask)
     char *ask;
{
  char pathname[MAXPATHLEN];
  char search_string[NSELINK_MAX_ASK_LEN];
  int status;
  ask_node_ptr new_node, file_ask_list, new_head;

  if ((new_node = uitl_get_node(ask)) != NIL) {
    new_node->count++;
    if (dbinfo.addfn != NULL)
       (*dbinfo.addfn)(new_node, NIL);
    return(OK);
  }

  status = uitl_decipher_ask(ask, pathname, search_string);
  if (status != OK)
    return(status);

  new_node = uitl_new_node(ask, pathname, search_string);
  if (new_node == NIL)
    return(!OK);
  file_ask_list = uitl_get_nodelist(pathname);
  if (file_ask_list == NIL) {
    new_node->next = file_ask_list;
    new_head = new_node;
    if (dbinfo.addfn != NULL)
      (*dbinfo.addfn)(new_node, new_node);
  }
  else if ((dbinfo.addfn == NULL)  ||
	   ((new_head = (*dbinfo.addfn)(new_node, file_ask_list)) == NIL)) {
    new_node->next = file_ask_list;
    new_node->aux = new_node->next->aux;
    new_node->next->aux = new_node;
    new_head = new_node;
  }
  uitl_set_nodelist(pathname, new_head);
  return(OK);
}




/*
 * delete a node from the lists of links. 
 */
int uitl_delete_node(ask)
     char *ask;
{
  ask_node_ptr node = uitl_get_node(ask);
  int uitl_destroy_node();
  
  if (node != NIL) {
    if (--node->count > 0) { /* don't delete this node yet */
      if (dbinfo.delfn != NULL)
         (*dbinfo.delfn)(node);
      return;
    }
    if (node->aux != NIL)
      node->aux->next = node->next;
    else	
      uitl_set_nodelist(node->filename, node->next);
    if (node->next != NIL)
      node->next->aux = node->aux;
    if (dbinfo.delfn != NULL)
      (*dbinfo.delfn)(node);
    uitl_destroy_node(node);
  }
}





/*
 *  free up the space `node' was using up.
 */
static int uitl_destroy_node(node)
     ask_node_ptr node;
{
  free(node->ask);
  free(node->filename);
  free(node->search_string);
  free(node->user_info);
  free(node);
}



/*
 * return a new node initialized with the given information.
 */
ask_node_ptr uitl_new_node(ask, pathname, search_string)
     char *ask, *pathname, *search_string;
{
  ask_node_ptr new_node = (ask_node_ptr)malloc(sizeof(ask_node));

  if (new_node == NULL)
    return(NIL);

  new_node->ask = (char *)malloc(strlen(ask) + 1);
  strcpy(new_node->ask, ask);
  new_node->filename = (char *)malloc(strlen(pathname)+1);
  strcpy(new_node->filename, pathname);
  new_node->search_string = (char *)malloc(strlen(search_string)+1);
  strcpy(new_node->search_string, search_string);
  new_node->count = 1;
  new_node->next = NIL;
  new_node->aux = NIL;
  new_node->aux_count = 0;
  return(new_node);
}



/*
 * print out all then nodes in the current database.
 */
int uitl_print_db(stream, print_ui)
     FILE *stream;
     int  (*print_ui)();
{
  ask_node_ptr flist;
  ask_node_ptr nlist;

  fprintf(stream, "db: `%s', currfile: `%s' \n",
	  uitl_get_currdb(), uitl_current_file());
  
  for (flist = dbinfo.file_list;
       flist != NIL;
       flist = flist->next) {
    fprintf(stream, "file: `%s'\n", flist->filename);
    for (nlist = flist->aux; nlist != NIL; nlist=nlist->next) {
      fprintf(stream, "   ask: `%s'\n", nlist->ask);
      if (print_ui != NULL)
	 (*print_ui)(stream, nlist); 
    }
  }
}
  


/*
 *  set the function to be used when adding a node.
 */
int uitl_set_addfn(fun)
     ask_node_ptr (*fun)();
{
  dbinfo.addfn = fun;
}


/*
 * set the function to be used when deleting a node.
 */
int uitl_set_delfn(fun)
     ask_node_ptr (*fun)();
{
  dbinfo.delfn = fun;
}

static set_next(h, t)
     ask_node_ptr h,t;
{
  h->next = t;
  if (t != NIL)
    t->aux = h;
}

static ask_node_ptr next(s)
     ask_node_ptr s;
{
  if (s==NIL)
    return(s);
  else
    return(s->next);
}

ask_node_ptr uitl_sort_links(s, comparefn)
     ask_node_ptr s;
     int (*comparefn)();
{
  /* do a mergesort of the links */
  
  ask_node_ptr a,b,tmp;
  static ask_node_ptr next();
  static ask_node_ptr set_next();
  
  
  if ((s==NIL) || (s->next == NIL))
    return(s);
  
  /* partition s into a and b */
  
  a=s;
  b=next(s);
  while (s != NIL) {
    tmp=next(s);
    if (next(tmp) != NIL) {
      set_next(s, next(next(s)));
      set_next(tmp, next(next(tmp)));
    } else
      set_next(s, NIL);
    s = next(s);
  }
  
  /* sort a and b */
  
  
  a=uitl_sort_links(a, comparefn);
  b=uitl_sort_links(b, comparefn);
  
  /* merge sorted lists a and b into one list s */
  
  if ( ((*comparefn)(a,b)) <= 0) {
    s=tmp=a;
    a=next(a);
  } else {
    s=tmp=b;
    b=next(b);
  }
  while ((a != NIL) && (b != NIL)) {
    if ( ((*comparefn)(a, b)) <= 0) {  /* a <= b */
      set_next(tmp, a);
      a=next(a);
    } else { 			       /* a > b */
      set_next(tmp, b);
      b=next(b);
    }
    tmp=next(tmp);
  }
  
  /* if a or b is not NIL then add it to the end of tmp */
  
  if (a != NIL)
    set_next(tmp, a);
  else
    set_next(tmp, b);

  s->aux = NIL;		
  /* return sorted list s */
  return(s);
}


/*
 * functions for use by editors to integrate with the linksvc
 * and implement a standard interface.
 */

int uitl_set_ops(SearchFn, GotoNodeFn, CurrentFileFn,
		 CurrentSelectionFn, SwitchFileFn,
		 RedisplayFn, PopWindowFn, CompareFn)
     int (*SearchFn)(),
         (*GotoNodeFn)(),
         (*SwitchFileFn)(),
         (*RedisplayFn)(),
         (*PopWindowFn)(),
         (*CompareFn)();
     char   *(*CurrentFileFn)(), *(*CurrentSelectionFn)();
{
  uitl_ops.SearchFn = SearchFn;
  uitl_ops.GotoNodeFn = GotoNodeFn;
  uitl_ops.CurrentFileFn = CurrentFileFn;
  uitl_ops.CurrentSelectionFn = CurrentSelectionFn;
  uitl_ops.SwitchFileFn = SwitchFileFn;
  uitl_ops.RedisplayFn  = RedisplayFn;
  uitl_ops.PopWindowFn  = PopWindowFn;
  uitl_ops.CompareFn  = CompareFn;
}



int uitl_register(application_string)
     char *application_string;
{
/*
    Procedure: register with linksvc.
    Arguments: 'application_string' is the name of the application
    	       being registered.
    Method:
    	1. call up nselink_register.

	2. Any required initialization of uitl should occur here.

    Comment: this function should be called in the InitXxx and ResumeXxx
             functions.
*/
  return(nselink_register(&linksvc_ops,
			  application_string,
			  uitl_ask_class()));
}






int  uitl_unregister()
{
  /*
    Procedure: unregister with linksvc.
    Method:
    1. call nselink_unregister and if it succeeds set an appropiate flag.
    
    2. do any cleaning up of uitl data structures.
    
    Comment: this function should be called in the QuitXxx and SuspendXxx
    routines.
    */

  uitl_set_currdb("");
  return(nselink_unregister(uitl_ask_class()));
}



/*
 * Function used to compare two nodes during sorting of the nodelist.
 */
static int LinkCompare(a, b)
     ask_node_ptr a,b;
{
  if ((a == NIL) || (b == NIL)) {
    if ((a == NIL) && (b == NIL))
      return(0);
    else if (a==NIL)
      return(1);
    else if (b==NIL)
      return(-1);
  }

  /* Since emacs doesn't tell us when a node's search_string has moved */
  /* we have to search for it every time to determine its buffer       */
  /* position. This is unfortunate and a good scheme to avoid doing    */
  /* this would certainly be helpful.                                  */

  a->aux_count = (*uitl_ops.SearchFn)(a);
  b->aux_count = (*uitl_ops.SearchFn)(b);

  if (a->aux_count < b->aux_count)
    return(-1);
  else if (a->aux_count == b->aux_count)
    return(0);
  else
    return(1);
}






int  uitl_GotoNextOrPrevLink (next)
int next;
{
  /*
    Purpose: goto the next or previous link in the buffer relative to
    the current position.
    
    Method:
    1. Sort the links for the current file according to
    position in the buffer.
    2. Determine the current position in the buffer.
    3. Select the appropiate link to go to based on 2.
    4. Goto the link selected in 3 if any.
  */

  char    *buf_file = (*uitl_ops.CurrentFileFn)();
  int  askpos = -1;
  int  caskpos = -1;
  ask_node_ptr asknode = NIL;
  ask_node_ptr ask_list, cnode;
  
  if (buf_file == NULL)
    return(UITL_NO_FILE);

  if ((ask_list = uitl_get_nodelist(buf_file)) == NIL)
    return(UITL_NO_LINKS);


  /* Now we look for the first node whose aux_count is greater than */
  /* the current position in the buffer.                            */

  for (cnode = ask_list;(cnode != NIL); cnode=cnode->next) {
    caskpos = (*uitl_ops.SearchFn)(cnode);
    if (next) {
      if (((*uitl_ops.CompareFn)(NIL, cnode) < 0) &&
	  ((asknode == NIL) ||
	   ((*uitl_ops.CompareFn)(cnode, asknode) < 0))) {
	askpos = caskpos;
	asknode = cnode;
      }
    }
    else
      if (((*uitl_ops.CompareFn)(NIL,cnode) > 0) &&
	  ((asknode == NIL) ||
	   ((*uitl_ops.CompareFn)(cnode,asknode) > 0))) {
	askpos = caskpos;
	asknode = cnode;
      }
  }

  if ((asknode == NIL) || (askpos == -1))
    return(next ? UITL_NO_NEXT_LINK : UITL_NO_PREVIOUS_LINK);

  /* Everything worked out: set the cursor to the right position */
  /* and set the link to be the new sun selection.               */

  (*uitl_ops.GotoNodeFn)(asknode);
  return(UITL_OK);
}


     


/*
 * Linksvc callback procedures
 *
 * Routines all applications must write to respond to requests
 * from the linksvc: return the ASK for the currently selected
 * object, confirm the existence of an ASK you previously gave
 * to the linksvc, or to display such an ASK
 */



static int nselink_get_current_ask(ask, class, label)
     char	*ask, *class, *label;
{
  /*
    
    The linksvc thinks we have the current selection and is asking us
    to return the ask, class, and label to use for this selection.

   */

  int not_used;
  char *file, *sel;

  file = (*uitl_ops.CurrentFileFn)();
  if (file == NULL) /* no file being edited */
    return(NSELINK_APP_BUSY);

  sel = (*uitl_ops.CurrentSelectionFn)();
  if (sel == NULL) /* no selection */
    return(NSELINK_APP_BUSY);

  uitl_make_ask(ask, class, label, file, 256, sel);
  return(NSELINK_OK);
}


     



static int nselink_display_ask(ask, class)
char	*ask;
char	*class;
{
  /*
    Purpose: display the given ask in an appropiate buffer.
    Method:
    1. Find the ask node using uitl_get_node. This gives
    us a handle into the filename/search string for the
    ask.
    
    2. Find out if there is already a buffer viewing the
    needed file. If there is, make it visible. If not,
    open up a buffer on the file.
    
    3. Search the buffer for the given search string and
    position the cursor at the begining of the window.
    
   */

  int       askpos;
  ask_node_ptr node;
  

  if (strcmp(class, uitl_ask_class()) != 0) /* not our class? */
    return(NSELINK_ASK_INVALID);

  if ((node=uitl_get_node(ask)) == NIL) /* don't have a node for this ask? */
    return(NSELINK_ASK_INVALID);
  
  if (((*uitl_ops.SwitchFileFn)(node->filename)) != UITL_OK)
    return(NSELINK_ASK_INVALID);

  if ((askpos = (*uitl_ops.SearchFn)(node)) == -1)
    return(NSELINK_ASK_INVALID);
  else {
    nselink_fast_ack(NSELINK_OK);
    (void)(*uitl_ops.PopWindowFn)();
    (void)(*uitl_ops.GotoNodeFn)(node);
    (void)(*uitl_ops.RedisplayFn)();
    return(NSELINK_OK);
  }
}







static int nselink_confirm_ask(ask, class)
     char	*ask;
     char	*class;
{
/*
    Purpose: reassure the linksvc that we have this ask.
    Method:
    	1. find the node for this ask using uitl_get_node.
	2. If the node is found we search the file from disk
	using the findline function. We do this rather than
	search the buffer to insure that the ask is really
	there in the version of the file that other applications
	will see.
*/
  ask_node_ptr node = uitl_get_node(ask);
  static double  findline();

  if (node == NIL) /* we definitely don't have the node */
    return(NSELINK_ASK_INVALID);

  if (findline(node->filename, node->search_string) != -1)
    return(NSELINK_OK);
  else
    return(NSELINK_ASK_INVALID);
}




static double findline(file, search_string)
     char *file, *search_string;
{
  /*
    Searches 'file' for a line containing 'search_string'. If found,
    'search_string' is guaranteed to be the content of a single line
    of the file. In other words, the file contains "\nsearch_string\n"
    or "search_string\n" if it is the first line in the file.

    The character position where the search string was found is
    returned or -1 if it wasn't found. 
   */ 
  FILE *stream = fopen(file, "r");
  char c, *ss;
  double  pos = -1;
  int  discard_line = 0;
  
  if (stream == NULL)
    return(-1);

  ss = search_string;
  while (1) {
    c = fgetc(stream);
    if (++pos < 0)  /* if we overflow, reset to 0 */
      pos = 0;
    if (c == EOF) {
      fclose(stream);
      return(-1);
    }
    if (discard_line) {
      if (c == '\n') {
	discard_line = 0;
	ss = search_string;
      }
    }
    else {
      if (c == *ss) {
	ss++;
	if (c == '\n') {
	  fclose(stream);
	  return(pos);
	}
      }
      else {
	if (c != '\n')
	  discard_line = 1;
        else
	  ss = search_string;
      }
    }
  }
}





static int nselink_added(ask1, class1, ask2, class2)
     char *ask1, *class1, *ask2, *class2;
{

/*
    Purpose: the user of linksvc has added another link.
    Method:
    	1. use uitl_add_node to add the relevant halflinks.
	2. If any links were added then do a redisplay of
	   the buffer. 
*/
  int display = 0;

  nselink_fast_ack(NSELINK_OK);
  if (strcmp(class1, uitl_ask_class()) == 0) {
    uitl_add_node(ask1);
    display++;
  }
  if (strcmp(class2, uitl_ask_class()) == 0) {
    uitl_add_node(ask2);
    display++;
  }
  if (display > 0)
    (*uitl_ops.RedisplayFn)();
  return(NSELINK_OK);
}







static int nselink_deleted(ask1, class1, ask2, class2)
     char *ask1, *class1, *ask2, *class2;
{
/*
    Purpose: a link has been deleted.
    Method:
    	1. use uitl_delete_node to delete the relevant halflinks.
	2. If any links were deleted then do a redisplay of the
	   buffer.
*/
  int display = 0;

  nselink_fast_ack(NSELINK_OK);
  if (strcmp(class1, uitl_ask_class()) == 0) {
    uitl_delete_node(ask1);
    display++;
  }
  if (strcmp(class2, uitl_ask_class()) == 0) {
    uitl_delete_node(ask2);
    display++;
  }
  if (display > 0)
    (*uitl_ops.RedisplayFn)();
  return(NSELINK_OK);
}


static int nselink_current_database(name)
     char 	*name;
{
/*
    Purpose: the current database has been switched.
    Method:
    	1. DO NOT check to see that the database name is the same
	as the current one and if so abort. We don't know whether
	that database has changed (even if the name is the same).

	2. Use uitl_make_asklist_from_db to update our local data
	structure for the links.

	3. Redisplay the screen to update the glyphs showing.
*/
  nselink_fast_ack(NSELINK_OK);
  uitl_make_asklist_from_db(name);
  (*uitl_ops.RedisplayFn)();
  return(NSELINK_OK);
}



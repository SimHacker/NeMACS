/*
 *   uitl.h -- utilities for integrating text applications with linksvc
 *
 *
 *   code here is taken from textedit*.[ch] It is meant to be used
 *   by all applications wishing to follow the same policy and 
 *   conventions as textedit uses in order to integrate with the
 *   link service.
 *
 *   Note: the current implementation uses linked lists which is
 *         bad if there are going to be many links. Eventually,
 *         this code will use hash tables to speed up ask/node
 *         mapping.
 */
#ifdef SUN_LINKSVC 

#include <stdio.h>
#include <nse/linklib.h>


typedef struct node_rec {
        int             count;           /* reference count for this node  */
	int          aux_count;       /* handy integer field for ...    */
	char		*ask;            /* ask for this node              */
        char            *filename;       /* filename portion of ask        */
	char            *search_string;  /* searchstring portion of ask    */
	char            *user_info;      /* pointer to user-defined struct */
	struct node_rec	*next;           /* next link ...                  */
        struct node_rec *aux;            /* can be used as a back link or..*/
} ask_node, *ask_node_ptr;

#define NIL (ask_node_ptr)0

/* functions */

    /* construct an ask for the primary selection     */
int  uitl_make_ask();

    /* return the pathname,searchstring for an ask    */
int  uitl_decipher_ask();

    /* return ask class used by all uitl applications */
char *uitl_ask_class();

    /* return nodelist for given filename             */
ask_node_ptr  uitl_get_nodelist();

    /* set the nodelist for filename to given list    */
int  uitl_set_nodelist();

    /* return the node associated with the ask        */
ask_node_ptr  uitl_get_node();

    /* build a node db from a link database      */
int uitl_make_asklist_from_db(); 

    /* return name of current database           */
char *uitl_get_currdb(); 

    /* set current database to given name        */
int uitl_set_currdb();

    /* get name of current file                  */
char *uitl_current_file();

    /* set name of current file                  */
int uitl_set_current_file();

    /* add node to current database              */
int uitl_add_node();

   /* delete node from current database         */
int uitl_delete_node();

   /* print all nodes in current database       */
int uitl_print_db();

   /* set add node function hook.               */
int uitl_set_addfn();

   /* set del node function hook.               */
int uitl_set_delfn();
   
   /* do a mergesort of the links */
ask_node_ptr uitl_sort_links();


/* 
 * functions for use by standard editors
 */

/* error numbers */
#define UITL_OK               0
#define UITL_NO_FILE          1
#define UITL_NO_LINKS         2
#define UITL_NO_NEXT_LINK     3
#define UITL_NO_PREVIOUS_LINK 4


/*
   int uitl_register(application_string)
       char *application_string;
       
*/
int uitl_register();    


/*
   int uitl_unregister();
*/
int uitl_unregister();


/*
  int uitl_GotoNextOrPrevLink(next)
       boolean next;
*/
int uitl_GotoNextOrPrevLink();


/*
  int uitl_set_ops(SearchFn,
		   GotoNodeFn,
		   CurrentFileFn,
		   CurrentSelectionFn,
		   SwitchFileFn,
		   RedisplayFn,
		   PopWindowFn,
		   CompareFn)
   int    SearchFn();             args: ask_node_ptr node
   int    GotoNodeFn();           args: ask_node_ptr node
   char   *CurrentFileFn();       args: *none*
   char   *CurrentSelectionFn();  args: *none*
   int    SwitchFileFn();         args: char *file_to_switch_to
   int    RedisplayFn();          args: *none*
   int    PopWindowFn();          args: *none*
   int    CompareFn();            args: ask_node_ptr a, b
*/
int uitl_set_ops();

#endif /* SUN_LINKSVC */

/*-
  
	Copyright (C) 1976
		by the
	Board of Trustees
		of the
	University of Illinois
  
	All rights reserved
  
NAME:
indent main program
  
FUNCTION:
This is the main program of the indent program.  Indent will take a C
program source and reformat it into a semi-reasonable form.
  
ALGORITHM:
The routine lexi scans tokens and passes them back one at a time to the
main routine.  The subroutine parse takes care of much of the work of
figuring indentation level.  
  
1) Call lexi
2) Enter a monster switch statement on the code returned by lexi.  If 
the indentation level for the line yet to be printed should be 
changed, set the variable ps.ind_level.  If the indentation level for
the following line should be changed, set the variable ps.i_l_follow.
  
*/
#include "indent_globs.h"
#include "indent_codes.h"

#ifndef MAXPATHLEN
#   define MAXPATHLEN 140
#endif

struct templ {			/* this is a template for the list of command
				 * line args */
	char           *str;	/* pointer to string which is a valid command
				 * line arg */
	int             code;	/* code to be used in switch for processing
				 * this arg */
};


struct templ    options[] =
{				/* warning - because of the way that this
				 * table is scanned, if one entry is an
				 * initial substring of another, then the
				 * longer entry should occur first */
 
 "-cdb", 27,			/* enables the placement of comment delimiters on blank lines */
 "-cd", 4,
 "-ce", 29,			/* cuddle elses */
 "-ci", 31,			/* set continuation indent amount */
 "-c", 2,
 "-lc", 49,
 "-l", 1,
 "-ip", 36,			/* enables the indentation of params from left margin */
 "-i", 3,
 "-v", 5,
 "-nv", 6,
 "-dj", 7,
 "-d", 13,			/* controls indentation of comments */
 "-ndj", 8,
 "-bc", 10,			/* break after command in decl */
 "-nbc", 9,			/* dont break after comma */
 "-br", 14,			/* put brace on right of stmt */
 "-bl", 15,			/* put brace on left by itself */
 "-st", 16,			/* use the standard input and output files */
 "-ei", 17,			/* handle "else if" differently */
 "-nei", 18,
 "-bw", 19,			/* use Whitesmiths-style indent conventions */
 "-nbw", 20,			/* dont */
 "-bap", 21,			/* force a blank line after procedure bodies */
 "-nbap", 22,			/* dont */
 "-badp", 53,
 "-bad", 23,			/* force a blank line after each body of declarations */
 "-nbad", 24,			/* dont */
 "-bbb", 25,			/* force a blank line before eack block comment */
 "-nbbb", 26,			/* dont */    
 "-ncdb", 28,			/* disables -cdb */
 "-nce", 30,			/* dont cuddle elses */
 "-cli", 32,			/* set case label indent amount */
 "-di", 33,			/* set indent from type to varname in a declaration */
 "-fc1", 34,			/* enables comment formating in column 1 */
 "-nfc1", 35,			/* disables the above */
 "-nip", 37,			/* disables -ip */
 "-lp", 38,			
 "-nlp", 39,
 "-pcs", 40,			/* things look like "foo(bar)" rather than "foo (bar)" */
 "-npcs", 41,			/* reverse of above */
 "-psl", 42,			/* place names of procedures being defined in column 1 */
 "-npsl", 43,			/* dont */
 "-sc", 44,			/* comments should start with a star */
 "-nsc", 45,			/* comments shouldnt start with a star */ 
 "-sob", 46,			/* swallow optional blank lines */
 "-nsob", 47,			/* dont */
 "-troff", 48,
 "-npro", 50,
 "-bs", 51,
 "-nbs", 52,
 "-nbadp", 54,
0, 0
};


char           *in_name = "Standard Input";	/* will always point to name
						 * of input file */
char           *out_name = "Standard Output";	/* will always point to name
						 * of output file */
char            bakfile[MAXPATHLEN] = "";

/*
 * token buffer structures.  Used by indent.c, pr_comments.c. 
 */

struct token_buffer name, lab, code, com;

main(argc, argv)
	int             argc;
	char          **argv;
{

	int             dec_ind;/* current indentation for declarations */
	int             di_stack[20];	/* a stack of structure indentation
					 * levels */
	int             flushed_nl;	/* used when buffering up comments to
					 * remember that a newline was passed
					 * over */
	int             force_nl;	/* when true, code must be broken */
	int             hd_type;/* used to store type of stmt for if (...),
				 * for (...), etc */
	register int    i;	/* local loop counter */
	register int    j;	/* local loop counter */
	int             scase;	/* set to true when we see a case, so we will
				 * know what to do with the following colon */
	int             sp_sw;	/* when true, we are in the expressin of
				 * if(...), while(...), etc. */
	int             squest;	/* when this is positive, we have seen a ?
				 * without the matching : in a <c>?<s>:<s>
				 * construct */
	register char  *t_ptr;	/* used for copying tokens */
	int             type_code;	/* the type of token, returned by
					 * lexi */

	int             last_else = 0;	/* true iff last keyword was an else */


	/*-----------------------------------------------*\
	|	      INITIALIZATION			  |
	\*-----------------------------------------------*/


	ps.p_stack[0] = stmt;	/* this is the parser's stack */
	ps.last_nl = true;	/* this is true if the last thing scanned was
				 * a newline */
	ps.last_token = semicolon;
	com.buf = (char *) malloc(bufsize);
	lab.buf = (char *) malloc(bufsize);
	code.buf = (char *) malloc(bufsize);
	com.limit = com.buf + bufsize - 5;
	lab.limit = lab.buf + bufsize - 5;
	code.limit = code.buf + bufsize - 5;
	com.buf[0] = code.buf[0] = lab.buf[0] = ' ';	/* set up code, label,
							 * and comment buffers */
	com.buf[1] = code.buf[1] = lab.buf[1] = '\0';
	ps.else_if = 1;		/* Default else-if special processing to on */
	lab.start = lab.end = lab.buf + 1;
	code.start = code.end = code.buf + 1;
	com.start = com.end = com.buf + 1;

	buf_ptr = buf_end = in_buffer;
	line_no = 1;
	had_eof = ps.in_decl = ps.decl_on_line = break_comma = false;
	sp_sw = force_nl = false;
	ps.in_or_st = false;
	ps.bl_line = true;
	dec_ind = 0;
	di_stack[ps.dec_nest = 0] = 0;
	ps.want_blank = ps.in_stmt = ps.ind_stmt = false;


	scase = ps.pcase = false;
	squest = 0;
	sc_end = 0;
	bp_save = 0;
	be_save = 0;

#ifdef CPLUS  /* AJB 12-Sept-1988 */
	comment_type = NOTCOMMENT;
#endif
	output = 0;



	/*--------------------------------------------------*\
	|   COMMAND LINE SCAN				     |
	\*--------------------------------------------------*/

	max_col = 78;		/* -l78 */
	lineup_to_parens = 1;	/* -lp */
	ps.ljust_decl = 0;	/* -ndj */
	ps.com_ind = 33;	/* -c33 */
	star_comment_cont = 1;	/* -sc */
	ps.ind_size = 8;	/* -i8 */
	verbose = 0;
	ps.decl_indent = 16;	/* -di16 */
	ps.indent_parameters = 1;	/* -ip */
	ps.decl_com_ind = 0;	/* if this is not set to some positive value
				 * by an arg, we will set this equal to
				 * ps.com_ind */
	btype_2 = 1;		/* -br */
	btype_w = 0;		/* turn off whitesmith-style braces */
	cuddle_else = 1;	/* -ce */
	ps.unindent_displace = 0;	/* -d0 */
	ps.case_indent = 0;	/* -cli0 */
	format_col1_comments = 1;	/* -fc1 */
	procnames_start_line = 1;	/* -psl */
	proc_calls_space = 0;	/* -npcs */
	comment_delimiter_on_blankline = 1;	/* -cdb */
	ps.leave_comma = 1;	/* -nbc */

	for (i = 1; i < argc; ++i)
		if (strcmp(argv[i], "-npro") == 0)
			break;
	if (i >= argc)
		set_profile();

	for (i = 1; i < argc; ++i) {

		/*
		 * look thru args (if any) for changes to defaults 
		 */
		if (argv[i][0] != '-') {	/* no flag on parameter */
			if (input == 0) {	/* we must have the input
						 * file */
				in_name = argv[i];	/* remember name of
							 * input file */
				input = fopen(in_name, "r");
				if (input == 0) {	/* check for open error */
					printf("Can't open %s\n", argv[i]);
					exit();
				}
				continue;
			} else if (output == 0) {	/* we have the output
							 * file */
				out_name = argv[i];	/* remember name of
							 * output file */
				if (strcmp(in_name, out_name) == 0) {	
/* attempt to overwrite
					printf("Input and output files must be different\n");
					exit();
				}
				output = fopen(out_name, "w");
				if (output == 0) {	/* check for create
							 * error */
					printf("Can't create %s\n", argv[i]);
					exit();
				}
				continue;
			}
			printf("Unknown parameter: %s\n", argv[i]);
			exit();
		} else
			set_option(argv[i]);

	}			/* end of for */
	if (input == 0) {
		printf("Usage: indent file [ outfile ] [ options ]\n");
		exit();
	}
	if (output == 0)
		if (troff)
			output = stdout;
		else {
			out_name = in_name;
			bakcopy();
		}
	if (ps.com_ind <= 1)
		ps.com_ind = 2;	/* dont put normal comments before column 2 */
	if (block_comment_max_col <= 0)
		block_comment_max_col = max_col;
	if (ps.decl_com_ind <= 0)	/* if not specified by user, set this */
		ps.decl_com_ind = ps.ljust_decl ? (ps.com_ind <= 10 ? 2 : ps.com_ind - 8) : ps.com_ind;
	if (continuation_indent == 0)
		continuation_indent = ps.ind_size;
	fill_buffer();		/* get first batch of stuff into input buffer */

	parse(semicolon);
	{
		register char  *p = buf_ptr;
		register        col = 1;

		while (1) {
			if (*p == ' ')
				col++;
			else if (*p == '\t')
				col = ((col - 1) & ~7) + 9;
			else
				break;
			p++;
		};
		/* now col is the identation of the next non-blank char in the input buffer */
		if (col > ps.ind_size)
			ps.ind_level = ps.i_l_follow = col / ps.ind_size;
	}
	if (troff) {
		register char  *p = in_name, *beg = in_name;

		while (*p)
			if (*p++ == '/')
				beg = p;
		fprintf(output, ".Fn \"%s\"\n", beg);
	}
	/*
	 * START OF MAIN LOOP 
	 */

	while (1) {		/* this is the main loop.  it will go until
				 * we reach eof */
		int             is_procname;

		type_code = lexi();	/* lexi reads one token.  The actual
					 * characters read are stored in
					 * "token". lexi returns a code
					 * indicating the type of token */
		is_procname = ps.procname[0];

		/*
		 * The following code moves everything following an if (),
		 * while (), else, etc. up to the start of the following stmt
		 * to a buffer.  This allows proper handling of both kinds of
		 * brace placement. 
		 */

		flushed_nl = false;
		while (ps.search_brace) {	/* if we scanned an if(),
						 * while(), etc., we might
						 * need to copy stuff into a
						 * buffer we must loop,
						 * copying stuff into
						 * save_com, until we find
						 * the start of the stmt
						 * which follows the if, or
						 * whatever */
			switch (type_code) {
			case newline:
				++line_no;
				flushed_nl = true;
			case form_feed:
				break;	/* form feeds and newlines found here
					 * will be ignored */

			case lbrace:	/* this is a brace that starts the
					 * compound stmt */
				if (sc_end == 0) {	/* ignore buffering if a
							 * comment wasnt stored
							 * up */
					ps.search_brace = false;
					goto check_type;
				}
				if (btype_2) {
					save_com[0] = '{';	/* we either want to put
								 * the brace right after
								 * the if */
					goto sw_buffer;	/* go to common code to
							 * get out of this loop */
				}
			case comment:	/* we have a comment, so we must copy
					 * it into the buffer */
				if (!flushed_nl) {
					if (sc_end == 0) {	/* if this is the first
								 * comment, we must set
								 * up the buffer */
						save_com[0] = save_com[1] = ' ';
						sc_end = &(save_com[2]);
					} else {
						*sc_end++ = '\n';	/* add newline between
									 * comments */
						*sc_end++ = ' ';
						--line_no;
#ifndef CPLUS
					}
					*sc_end++ = '/';	/* copy in start of
								 * comment */
					*sc_end++ = '*';
#else
					} /* end else */
#endif

#ifdef CPLUS
			    		*sc_end++ = '/';	/* copy in start of
								 * comment */
					if (comment_type == SLASHSTAR) 
					   *sc_end++ = '*';
					if (comment_type == SLASHSLASH)
					   *sc_end++ = '/';
#endif
					for (;;) {	/* loop until we get to
							 * the end of the
							 * comment */

						*sc_end = *buf_ptr++;
						if (buf_ptr >= buf_end)
							fill_buffer();
#ifndef CPLUS

						if (*sc_end++ == '*' && *buf_ptr == '/')
							break;	/* we are at end of
								 * comment */

						if (sc_end >= &(save_com[sc_size])) {	/* check for temp buffer
											 * overflow */
#else
						if (comment_type == SLASHSTAR && *sc_end++ == '*' && *buf_ptr == '/')
							break;
						if (comment_type == SLASHSLASH && *sc_end++ == '\n')
							break;
						  /* we are at the end of a comment */
						if (sc_end >= &(save_com[sc_size])) {	
							/* check for temp buffer
							 * overflow */
#endif
							diag(1, "Internal buffer overflow - Move big comment from right after if, while, or whatever.");
							fflush(output);
							exit();
						} /* end if */
					} /* end for */
#ifdef CPLUS /* AJB 12-Sept-1988 */
			if (comment_type == SLASHSTAR) {
					*sc_end++ = '/';	/* add ending slash */
					buf_ptr++;
					if (buf_ptr >= buf_end)	/* get past / in buffer */
						fill_buffer();
					break;
				} /* end if */
#endif
			}; /* end if flushed_nl */
			
			default:	/* it is the start of a normal
					 * statment */
				if (flushed_nl)	/* if we flushed a newline,
						 * make sure it is put back */
					force_nl = true;
				if (type_code == sp_paren && *token == 'i'
				    && last_else && ps.else_if
				  || type_code == sp_nparen && *token == 'e'
				    && code.end != code.start && code.end[-1] == '}')
					force_nl = false;

				if (sc_end == 0) {	/* ignore buffering if
							 * comment wasnt saved
							 * up */
					ps.search_brace = false;
					goto check_type;
				}
				if (force_nl) {	/* if we should insert a nl
						 * here, put it into the
						 * buffer */
					force_nl = false;
					--line_no;	/* this will be
							 * re-increased when the
							 * nl is read from the
							 * buffer */
					*sc_end++ = '\n';
					*sc_end++ = ' ';
					if (verbose && !flushed_nl)	/* print error msg if
									 * the line was not
									 * already broken */
						diag(0, "Line broken");
					flushed_nl = false;
				}
				for (t_ptr = token; *t_ptr; ++t_ptr)
					*sc_end++ = *t_ptr;	/* copy token into temp
								 * buffer */

		sw_buffer:
				ps.search_brace = false;	/* stop looking for
								 * start of stmt */
				bp_save = buf_ptr;	/* save current input
							 * buffer */
				be_save = buf_end;
				buf_ptr = save_com;	/* fix so that
							 * subsequent calls to
							 * lexi will take tokens
							 * out of save_com */
				*sc_end++ = ' ';	/* add trailing blank,
							 * just in case */
				buf_end = sc_end;
				sc_end = 0;
				break;
			}	/* end of switch */
			if (type_code != 0)	/* we must make this check,
						 * just in case there was an
						 * unexpected EOF */
				type_code = lexi();	/* read another token */
			is_procname = ps.procname[0];
		}		/* end of while (search_brace) */
		last_else = 0;
check_type:
		if (type_code == 0) {	/* we got eof */
			if (lab.start != lab.end || code.start != code.end
			    || com.start != com.end)	/* must dump end of line */
				dump_line();
			if (ps.tos > 1)	/* check for balanced braces */
				diag(1, "Stuff missing from end of file.");

			if (verbose) {
				printf("There were %d output lines and %d comments\n",
				       ps.out_lines, ps.out_coms);
				printf("(Lines with comments)/(Lines with code): %6.3f\n",
				       (1.0 * ps.com_lines) / code_lines);
			}
			fflush(output);
			exit();
		}
		if (
		    (type_code != comment) &&
		    (type_code != newline) &&
		    (type_code != preesc) &&
		    (type_code != form_feed)) {
			if (
			    force_nl
			    &&
			    (type_code != semicolon) &&
			    (
			     type_code != lbrace
			     ||
			     !btype_2
			     )) {	/* we should force a broken line here */
				if (verbose && !flushed_nl)
					diag(0, "Line broken");
				flushed_nl = false;
				dump_line();
				ps.want_blank = false;	/* dont insert blank at
							 * line start */
				force_nl = false;
			}
			ps.in_stmt = true;	/* turn on flag which causes
						 * an extra level of
						 * indentation. this is
						 * turned off by a ; or '}' */
			if (com.start != com.end) {	/* the turkey has
							 * embedded a comment in
							 * a line. fix it */
				*code.end++ = ' ';
				for (t_ptr = com.start; *t_ptr; ++t_ptr) {
					check_size(code);
					*code.end++ = *t_ptr;
				}
				*code.end++ = ' ';
				*code.end = '\0';	/* null terminate code
							 * sect */
				ps.want_blank = false;
				com.end = com.start;
			}
		} else if (type_code != comment)	/* preserve force_nl
							 * thru a comment */
			force_nl = false;	/* cancel forced newline
						 * after newline, form feed,
						 * etc */



		/*-----------------------------------------------------*\
		|	   do switch on type of token scanned		|
		\*-----------------------------------------------------*/
		check_size(code);
		switch (type_code) {	/* now, decide what to do with the
					 * token */

		case form_feed:/* found a form feed in line */
			ps.use_ff = true;	/* a form feed is treated
						 * much like a newline */
			dump_line();
			ps.want_blank = false;
			break;

		case newline:
			if (ps.last_token != comma || ps.p_l_follow > 0
			    || !ps.leave_comma || !break_comma || com.start != com.end) {
				dump_line();
				ps.want_blank = false;
			}
			++line_no;	/* keep track of input line number */
			break;

		case lparen:	/* got a '(' or '[' */
			++ps.p_l_follow;	/* count parens to make Healy
						 * happy */
		    if (!ps.in_decl)  /* JMP : This is new.  It fixes 
					 two bugs in the program */
			if (ps.want_blank && *token != '[' &&
			    (ps.last_token != ident || proc_calls_space
			     || (ps.its_a_keyword && (!ps.sizeof_keyword || Bill_Shannon))))
				*code.end++ = ' ';
			if (ps.in_decl && !ps.block_init)
				if (troff && !ps.dumped_decl_indent) {
					ps.dumped_decl_indent = 1;
					sprintf(code.end, "\\c\n.Du %dp+\200p \"%s\"\n", dec_ind * 7, token);
					code.end += strlen(code.end);
				} else {
					while ((code.end - code.start) < dec_ind) {
						check_size(code);
					*code.end++ = ' ';
					}
					*code.end++ = token[0];
			} else
				*code.end++ = token[0];
			ps.paren_indents[ps.p_l_follow - 1] = code.end - code.start;
			ps.want_blank = false;
			if (ps.in_or_st && *token == '(') {

				/*
				 * this is a kluge to make sure that
				 * declarations will be aligned right if proc
				 * decl has an explicit type on it, i.e. "int
				 * a(x) {..." 
				 */
				parse(semicolon);	/* I said this was a
							 * kluge... */
				ps.in_or_st = false;	/* turn off flag for
							 * structure decl or
							 * initialization */
			}
			if (ps.sizeof_keyword)
				ps.sizeof_mask |= 1 << ps.p_l_follow;
			break;

		case rparen:	/* got a ')' or ']' */
			if (ps.cast_mask & (1 << ps.p_l_follow) & ~ps.sizeof_mask) {
				ps.last_u_d = true;
				ps.cast_mask &= (1 << ps.p_l_follow) - 1;
			}
			ps.sizeof_mask &= (1 << ps.p_l_follow) - 1;
			if (--ps.p_l_follow < 0) {
				ps.p_l_follow = 0;
				diag(0, "Extra %c", *token);
			}
			if (code.end == code.start)	/* if the paren starts
							 * the line */
				ps.paren_level = ps.p_l_follow;	/* then indent it */

			*code.end++ = token[0];
			ps.want_blank = true;

			if (sp_sw && (ps.p_l_follow == 0)) {	/* check for end of if
								 * (...), or some such */
				sp_sw = false;
				force_nl = true;	/* must force newline
							 * after if */
				ps.last_u_d = true;	/* inform lexi that a
							 * following operator is
							 * unary */
				ps.in_stmt = false;	/* dont use stmt
							 * continuation
							 * indentation */

				parse(hd_type);	/* let parser worry about if,
						 * or whatever */
			}
			ps.search_brace = btype_2;	/* this should insure
							 * that constructs such
							 * as main(){...} and
							 * int[]{...} have their
							 * braces put in the
							 * right place */
			break;

		case unary_op:	/* this could be any unary operation */
			if (ps.want_blank)
				*code.end++ = ' ';

			if (troff && !ps.dumped_decl_indent && ps.in_decl) {
				sprintf(code.end, "\\c\n.Du %dp+\200p \"%s\"\n", dec_ind * 7, token);
				ps.dumped_decl_indent = 1;
				code.end += strlen(code.end);
			} else {
				char           *res = token;

				if (ps.in_decl && !ps.block_init) {	/* if this is a unary op
									 * in a declaration, we
									 * should indent this
									 * token */
					for (i = 0; token[i]; ++i);	/* find length of token */
					while ((code.end - code.start) < (dec_ind - i)) {
						check_size(code);
						*code.end++ = ' ';	/* pad it */
					} /* end while */
				} /* end if */
				if (troff && token[0] == '-' && token[1] == '>')
					res = "\\(->";
				for (t_ptr = res; *t_ptr; ++t_ptr) {
					check_size(code);
					*code.end++ = *t_ptr;
				} /* end for */
			} /* end else */
			ps.want_blank = false;
			break;

		case binary_op:/* any binary operation */
	do_binary:
			if (ps.want_blank)
				*code.end++ = ' ';
			{
				char           *res = token;

				if (troff)
					switch (token[0]) {
					case '<':
						if (token[1] == '=')
							res = "\\(<=";
						break;
					case '>':
						if (token[1] == '=')
							res = "\\(>=";
						break;
					case '!':
						if (token[1] == '=')
							res = "\\(!=";
						break;
					case '|':
						if (token[1] == '|')
							res = "\\(br\\(br";
						else if (token[1] == 0)
							res = "\\(br";
						break;
					}
				for (t_ptr = res; *t_ptr; ++t_ptr) {
					check_size(code);
					*code.end++ = *t_ptr;	/* move the operator */
				}
			}
			ps.want_blank = true;
			break;

		case postop:	/* got a trailing ++ or -- */
			*code.end++ = token[0];
			*code.end++ = token[1];
			ps.want_blank = true;
			break;

		case question:	/* got a ? */
			squest++;	/* this will be used when a later
					 * colon appears so we can
					 * distinguish the <c>?<n>:<n>
					 * construct */
			if (ps.want_blank)
				*code.end++ = ' ';
			*code.end++ = '?';
			ps.want_blank = true;
			break;

		case casestmt:	/* got word 'case' or 'default' */
			scase = true;	/* so we can process the later colon
					 * properly */
			goto copy_id;

		case colon:	/* got a ':' */
			if (squest > 0) {	/* it is part of the <c>?<n>:
						 * <n> construct */
				--squest;
				if (ps.want_blank)
					*code.end++ = ' ';
				*code.end++ = ':';
				ps.want_blank = true;
				break;
			}
			if (ps.in_decl) {
				*code.end++ = ':';
				ps.want_blank = false;
				break;
			}
			ps.in_stmt = false;	/* seeing a label does not
						 * imply we are in a stmt */
			for (t_ptr = code.start; *t_ptr; ++t_ptr)
				*lab.end++ = *t_ptr;	/* turn everything so
							 * far into a label */
			code.end = code.start;
			*lab.end++ = ':';
			*lab.end++ = ' ';
			*lab.end = '\0';

			force_nl = ps.pcase = scase;	/* ps.pcase will be used
							 * by dump_line to
							 * decide how to indent
							 * the label. force_nl
							 * will force a case n:
							 * to be on a line by
							 * itself */
			scase = false;
			ps.want_blank = false;
			break;

		case semicolon:/* got a ';' */
			ps.in_or_st = false;	/* we are not in an
						 * initialization or
						 * structure declaration */
			scase = false;	/* these will only need resetting in
					 * a error */
			squest = 0;
			if (ps.last_token == rparen)
				ps.in_parameter_declaration = 0;
			ps.cast_mask = 0;
			ps.sizeof_mask = 0;
			ps.block_init = 0;
			ps.just_saw_decl--;

			if (ps.in_decl && code.start == code.end && !ps.block_init)
				while ((code.end - code.start) < (dec_ind - 1)) {
					check_size(code);
					*code.end++ = ' ';
				}

			ps.in_decl = (ps.dec_nest > 0);	/* if we were in a first
							 * level structure
							 * declaration, we arent
							 * any more */

			if ((!sp_sw || hd_type != forstmt) && ps.p_l_follow > 0) {

				/*
				 * This should be true iff there were
				 * unbalanced parens in the stmt.  It is a
				 * bit complicated, because the semicolon
				 * might be in a for stmt 
				 */
				diag(1, "Unbalanced parens");
				ps.p_l_follow = 0;
				if (sp_sw) {	/* this is a check for a if,
						 * while, etc. with
						 * unbalanced parens */
					sp_sw = false;
					parse(hd_type);	/* dont lose the if, or
							 * whatever */
				}
			}
			*code.end++ = ';';
			ps.want_blank = true;
			ps.in_stmt = (ps.p_l_follow > 0);	/* we are no longer in
								 * the middle of a stmt */

			if (!sp_sw) {	/* if not if for (;;) */
				parse(semicolon);	/* let parser know about
							 * end of stmt */
				force_nl = true;	/* force newline after a
							 * end of stmt */
			}
			break;

		case lbrace:	/* got a '{' */
			ps.in_stmt = false;	/* don't indent the {} */
			if (!ps.block_init)
				force_nl = true;	/* force other stuff on
							 * same line as '{' onto
							 * new line */

			if (code.start != code.end && !ps.block_init) {
				if (!btype_2) {
					dump_line();
					ps.want_blank = false;
				} else if (ps.in_parameter_declaration && !ps.in_or_st) {
					ps.i_l_follow = 0;
					dump_line();
					ps.want_blank = false;
				}
			}
			if (ps.in_parameter_declaration)
				prefix_blankline_requested = 0;

			if (ps.p_l_follow > 0) {	/* check for preceeding
							 * unbalanced parens */
				diag(1, "Unbalanced parens");
				ps.p_l_follow = 0;
				if (sp_sw) {	/* check for unclosed if,
						 * for, etc. */
					sp_sw = false;
					parse(hd_type);
					ps.ind_level = ps.i_l_follow;
				}
			}
			if (code.start == code.end)
				ps.ind_stmt = btype_w;	/* dont put extra
							 * indentation on line
							 * with '{' */
			if (ps.in_decl && ps.in_or_st) {	/* this is either a
								 * structure declaration
								 * or an init */
				di_stack[ps.dec_nest++] = dec_ind;
				dec_ind = 0;
			} else {
				ps.decl_on_line = false;	/* we cant be in the
								 * middle of a
								 * declaration, so dont
								 * do special
								 * indentation of
								 * comments */
				if (blanklines_after_declarations_at_proctop
				    && ps.in_parameter_declaration)
					postfix_blankline_requested = 1;
				ps.in_parameter_declaration = 0;
			}
			parse(lbrace);	/* let parser know about this */
			if (ps.want_blank)	/* put a blank before '{' if
						 * '{' is not at start of
						 * line */
				*code.end++ = ' ';
			ps.want_blank = false;
			*code.end++ = '{';
			ps.just_saw_decl = 0;
			break;

		case rbrace:	/* got a '}' */
			if (ps.p_l_follow) {	/* check for unclosed if,
						 * for, else. */
				diag(1, "Unbalanced parens");
				ps.p_l_follow = 0;
				sp_sw = false;
			}
			ps.just_saw_decl = 0;
			if (code.start != code.end && !ps.block_init) {	/* '}' must be first on
									 * line */
				if (verbose)
					diag(0, "Line broken");
				dump_line();
			}
			*code.end++ = '}';
			ps.want_blank = true;
			ps.in_stmt = false;
			ps.ind_stmt = btype_w;
			if (ps.dec_nest > 0) {	/* we are in multi-level
						 * structure declaration */
				dec_ind = di_stack[--ps.dec_nest];
				if (ps.dec_nest == 0 && !ps.in_parameter_declaration)
					ps.just_saw_decl = 2;
				ps.in_decl = true;
			}
			prefix_blankline_requested = 0;
			parse(rbrace);	/* let parser know about this */
			ps.search_brace = cuddle_else && ps.p_stack[ps.tos] == ifhead && ps.il[ps.tos] >= ps.ind_level;
			if (ps.tos <= 1 && blanklines_after_procs && ps.dec_nest <= 0)
				postfix_blankline_requested = 1;
			break;

		case swstmt:	/* got keyword "switch" */
			sp_sw = true;
			hd_type = swstmt;	/* keep this for when we have
						 * seen the expression */
			goto copy_id;	/* go move the token into buffer */

		case sp_paren:	/* token is if, while, for */
			sp_sw = true;	/* the interesting stuff is done
					 * after the expression is scanned */
			hd_type = (*token == 'i' ? ifstmt :
				   (*token == 'w' ? whilestmt : forstmt));

			/*
			 * remember the type of header for later use by
			 * parser 
			 */
			goto copy_id;	/* copy the token into line */

		case sp_nparen:/* got else, do */
			ps.in_stmt = false;
			if (*token == 'e') {
				if (code.end != code.start && (!cuddle_else || code.end[-1] != '}')) {
					if (verbose)
						diag(0, "Line broken");
					dump_line();	/* make sure this starts
							 * a line */
					ps.want_blank = false;
				}
				force_nl = true;	/* also, following stuff
							 * must go onto new line */
				last_else = 1;
				parse(elselit);
			} else {
				if (code.end != code.start) {	/* make sure this starts
								 * a line */
					if (verbose)
						diag(0, "Line broken");
					dump_line();
					ps.want_blank = false;
				}
				force_nl = true;	/* also, following stuff
							 * must go onto new line */
				last_else = 0;
				parse(dolit);
			}
			goto copy_id;	/* move the token into line */

		case decl:	/* we have a declaration type (int, register,
				 * etc.) */
			parse(decl);	/* let parser worry about indentation */
			if (ps.last_token == rparen && ps.tos <= 1) {
				ps.in_parameter_declaration = 1;
				if (code.start != code.end) {
					dump_line();
					ps.want_blank = 0;
				}
			}
			if (ps.in_parameter_declaration && ps.indent_parameters && ps.dec_nest == 0) {
				ps.ind_level = ps.i_l_follow = 1;
				ps.ind_stmt = 0;
			}
			ps.in_or_st = true;	/* this might be a structure
						 * or initialization
						 * declaration */
			ps.in_decl = ps.decl_on_line = true;
			if ( /* !ps.in_or_st && */ ps.dec_nest <= 0)
				ps.just_saw_decl = 2;
			prefix_blankline_requested = 0;
			for (i = 0; token[i++];);	/* get length of token */

			/*
			 * dec_ind = code.end - code.start +
			 * (ps.decl_indent>i ? ps.decl_indent : i); 
			 */
			dec_ind = ps.decl_indent > 0 ? ps.decl_indent : i;
			goto copy_id;

		case ident:	/* got an identifier or constant */
			if (ps.in_decl) {	/* if we are in a
						 * declaration, we must
						 * indent identifier */
				if (ps.want_blank)
					*code.end++ = ' ';
				ps.want_blank = false;
				if (is_procname == 0 || !procnames_start_line) {
					if (!ps.block_init)
						if (troff && !ps.dumped_decl_indent) {
							sprintf(code.end, "\\c\n.De %dp+\200p\n", dec_ind * 7);
							ps.dumped_decl_indent = 1;
							code.end += strlen(code.end);
						} else
							while ((code.end - code.start) < dec_ind) {
								check_size(code);
								*code.end++ = ' ';
							}
				} else { /* JMP : Deleting this line defeats
					    another bug.
					if (dec_ind && code.start != code.end)
						dump_line(); */
					dec_ind = 0;
					ps.want_blank = false;
				}
			} else if (sp_sw && ps.p_l_follow == 0) {
				sp_sw = false;
				force_nl = true;
				ps.last_u_d = true;
				ps.in_stmt = false;
				parse(hd_type);
			}
	copy_id:
			if (ps.want_blank)
				*code.end++ = ' ';
			if (troff && ps.its_a_keyword) {
				*code.end++ = BACKSLASH;
				*code.end++ = 'f';
				*code.end++ = 'B';
			}
			for (t_ptr = token; *t_ptr; ++t_ptr) {
				check_size(code);
				*code.end++ = *t_ptr;
			}
			if (troff && ps.its_a_keyword) {
				*code.end++ = BACKSLASH;
				*code.end++ = 'f';
				*code.end++ = 'R';
			}
			ps.want_blank = true;
			break;

		case period:	/* treat a period kind of like a binary
				 * operation */
			*code.end++ = '.';	/* move the period into line */
			ps.want_blank = false;	/* dont put a blank after a
						 * period */
			break;

		case comma:
			ps.want_blank = (code.start != code.end);	/* only put blank after
									 * comma if comma does
									 * not start the line */
			if (ps.in_decl && is_procname == 0 && !ps.block_init)
				while ((code.end - code.start) < (dec_ind - 1)) {
					check_size(code);
					*code.end++ = ' ';
				}

			*code.end++ = ',';
			if (ps.p_l_follow == 0) {
				ps.block_init = 0;
				if (break_comma && !ps.leave_comma)
					force_nl = true;
			}
			break;

		case preesc:	/* got the character '#' */
			if ((com.start != com.end) ||
			    (lab.start != lab.end) ||
			    (code.start != code.end))
				dump_line();
			*lab.end++ = '#';	/* move whole line to 'label'
						 * buffer */
			{
				int             in_comment = 0;
				int             com_start = 0;
				char            quote = 0;
				int             com_end = 0;
#ifndef CPLUS

				while (*buf_ptr != '\n' || in_comment) {
#else
				
				while (*buf_ptr != '\n' || (in_comment &&
					comment_type == SLASHSTAR)) {
#endif
					check_size(lab);
					*lab.end = *buf_ptr++;
					if (buf_ptr >= buf_end)
						fill_buffer();
					switch (*lab.end++) {
					case BACKSLASH:
						if (troff)
							*lab.end++ = BACKSLASH;
						if (!in_comment) {
							*lab.end++ = *buf_ptr++;
							if (buf_ptr >= buf_end)
								fill_buffer();
						}
						break;
					case '/':
#ifndef CPLUS
						if (*buf_ptr == '*' && !in_comment && !quote) {
#else
						if (*buf_ptr == '*' && !in_comment && !quote)
						  {	
#endif
							in_comment = 1;
#ifdef CPLUS
							comment_type = SLASHSTAR;
#endif
							*lab.end++ = *buf_ptr++;
							com_start = lab.end - lab.start - 2;
#ifndef CPLUS
						}
#else
						  }; /* end if */
						if (*buf_ptr == '/' && !in_comment && !quote)
						  {
							in_comment = 1;
							comment_type = SLASHSLASH;
							*lab.end++ = *buf_ptr++;
							com_start = lab.end - lab.start - 2;
						  } /* end if */ 
#endif
						break;
					case '"':
						if (quote == '"')
							quote = 0;
						break;
					case '\'':
						if (quote == '\'')
							quote = 0;
						break;
					case '*':
						if (*buf_ptr == '/' && in_comment) {
							in_comment = 0;
#ifdef CPLUS
			/* Could be trouble */		comment_type = NOTCOMMENT;
#endif
							*lab.end++ = *buf_ptr++;
							com_end = lab.end - lab.start;
						}
						break;
					} /* end switch */
				} /* end while */
#ifdef CPLUS
				if (in_comment && comment_type == SLASHSLASH)
				  { 
				    in_comment = 0;
				    comment_type = NOTCOMMENT; 
				    com_end = lab.end - lab.start;
				  };
#endif
				while (lab.end > lab.start && (lab.end[-1] == ' ' || lab.end[-1] == '\t'))
					lab.end--;
				if (lab.end - lab.start == com_end && bp_save == 0) {	/* comment on
											 * preprocessor line */
					if (sc_end == 0)	/* if this is the first
								 * comment, we must set
								 * up the buffer */
						sc_end = &(save_com[0]);
					else {
						*sc_end++ = '\n';	/* add newline between
									 * comments */
						*sc_end++ = ' ';
						--line_no;
					}
					bcopy(lab.start + com_start, sc_end, com_end - com_start);
					sc_end += com_end - com_start;
					if (sc_end >= &save_com[sc_size])
						abort();
					lab.end = lab.start + com_start;
					while (lab.end > lab.start && (lab.end[-1] == ' ' || lab.end[-1] == '\t'))
						lab.end--;
					bp_save = buf_ptr;	/* save current input
								 * buffer */
					be_save = buf_end;
					buf_ptr = save_com;	/* fix so that
								 * subsequent calls to
								 * lexi will take tokens
								 * out of save_com */
					*sc_end++ = ' ';	/* add trailing blank,
								 * just in case */
					buf_end = sc_end;
					sc_end = 0;
				}
				*lab.end = '\0';	/* null terminate line */
				ps.pcase = false;
			}
			if (strncmp(lab.start, "#if", 3) == 0)
				if (ifdef_level < sizeof state_stack / sizeof state_stack[0]) {
					match_state[ifdef_level].tos = -1;
					state_stack[ifdef_level++] = ps;
				} else
					diag(1, "#if stack overflow");
			else if (strncmp(lab.start, "#else", 5) == 0)
				if (ifdef_level <= 0)
					diag(1, "Unmatched #else");
				else {
					match_state[ifdef_level - 1] = ps;
					ps = state_stack[ifdef_level - 1];
			} else if (strncmp(lab.start, "#endif", 6) == 0)
				if (ifdef_level <= 0)
					diag(1, "Unmatched #endif");
				else {
					ifdef_level--;
#ifdef undef

					/*
					 * This match needs to be more
					 * intelligent before the message is
					 * useful 
					 */
					if (match_state[ifdef_level].tos >= 0
					    && bcmp(&ps, &match_state[ifdef_level], sizeof ps))
						diag(0, "Syntactically inconsistant #ifdef alternatives.");
#endif
				}
			break;	/* subsequent processing of the newline
				 * character will cause the line to be
				 * printed */

		case comment:	/* we have gotten a /* or a //, this is a biggie */
	proc_comment:

/* AJB was here and re-arranged this code. 12-Sept-1988 */

#ifndef CPLUS
	if (flushed_nl) {	/* we should force a broken line here */

   /* a missing comment terminator is what caused indent.c to not compile.
   AJB: [12-Sept-1988]. It occurred on the line above.  Maybe a line got
   deleted?  Why is this #ifdef here at all?  They do the same thing. */

#else
	if (flushed_nl) {	/* we should force a broken line here */
#endif
				flushed_nl = false;
				dump_line();
				ps.want_blank = false;	/* dont insert blank at
							 * line start */
				force_nl = false;
			}
			pr_comment();
			break;
		}		/* end of big switch stmt */
		*code.end = '\0';	/* make sure code section is null
					 * terminated */
		if (type_code != comment && type_code != newline && type_code != preesc)
			ps.last_token = type_code;
	}			/* end of main while (1) loop */
}

/*
 * copy input file to backup file if in_name is /blah/blah/blah/file, then
 * backup file will be ".Bfile" then make the backup file the input and
 * original input file the output 
 */
bakcopy()
{
	int             n, bakchn;
	char            buff[512];
	register char  *p;

	/* construct file name .Bfile */
	for (p = in_name; *p; p++);	/* skip to end of string */
	while (p > in_name && *p != '/')	/* find last '/' */
		p--;
	if (*p == '/')
		p++;
	sprintf(bakfile, "%s.BAK", p);

	/* copy in_name to backup file */
	bakchn = creat(bakfile, 0600);
	if (bakchn < 0) {
		printf("can't create backup file \"%s\"\n", bakfile);
		exit();
	}
	while (n = read(fileno(input), buff, 512))
	if (write(bakchn, buff, n) != n) {
	    printf(stderr, "indent: error writing backup file \"%s\"\n",
		bakfile);
	    exit();
	}
        if (n < 0) {
	    printf(stderr, "indent: error reading input file \"%s\"\n", in_name);
	    exit();
	}
	close(bakchn);
	fclose(input);

	/* re-open backup file as the input file */
	input = fopen(bakfile, "r");
	if (input == NULL) {
		printf("can't re-open backup file\n");
		exit();
	}
	/* now the original input file will be the output */
	output = fopen(in_name, "w");
	if (output == 0) {
		printf("can't create %s\n", in_name);
		unlink(bakfile);
		exit();
	}
} /* end bakcopy */

char           *param_start;

eqin(s1, s2)
	register char  *s1;
	register char  *s2;
{
	while (*s1) {
		if (*s1++ != *s2++)
			return (false);
	}
	param_start = s2;
	return (true);
}


set_option(arg)
	char           *arg;
{
	register        j = 0;

	if (arg[0] == '-' && arg[1] == 'T')	/* -Ttypename */
		addkey(arg + 2, 4);
	else for (j = 0; options[j].str != 0; ++j) {
		/* look thru list of possible options */
		if (eqin(options[j].str, arg)) {
			set_var(j, arg);
			break;	/* get out of for loop */
		}
	};

	if (options[j].str == 0) {	/* illegal arg given */
		printf("Unknown parameter: %s\n", arg);
		exit();
	}
}


set_var(j, arg)
	char           *arg;
{
        if (options[j].code != 50)  
	switch (options[j].code) {
	case 1:		/* -lnnn */
		max_col = atoi(&arg[2]);
		break;
	case 2:		/* -cnnn */
		ps.com_ind = atoi(&arg[2]);
		break;
	case 3:		/* -innn */
		ps.ind_size = atoi(&arg[2]);
		break;
	case 4:		/* -cdnnn */
		ps.decl_com_ind = atoi(&arg[3]);
		break;
	case 5:		/* -v */
		verbose = true;
		break;
	case 6:		/* -nv */
		verbose = false;
		break;
	case 7:		/* -dj */
		ps.ljust_decl = true;
		break;
	case 8:		/* -ndj */
		ps.ljust_decl = false;
		break;
	case 9:		/* -nbc */
		ps.leave_comma = true;
		break;
	case 10:		/* -bc */
		ps.leave_comma = false;
		break;
	case 13:		/* -dnnn */
		ps.unindent_displace = atoi(&arg[2]);
		break;
	case 14:		/* -br */
		btype_2 = true;
		break;
	case 15:		/* -bl */
		btype_2 = false;
		break;
	case 16:		/* -st */
		if (input == 0)
			input = stdin;
		if (output == 0)
			output = stdout;
		break;
	case 17:		/* -ei */
		ps.else_if = true;
		break;
	case 18:		/* -nei */
		ps.else_if = false;
		break;
	case 19:		/* -bw */
		btype_w = true;
		btype_2 = false;
		break;
        case 20:		/* -nbw */
		btype_w = false;
		btype_2 = true;
		break;
	case 21:		/* -bap */
		blanklines_after_procs = 1;
		break;
	case 22:		/* -nbap */
		blanklines_after_procs = 0;
		break;
	case 23:		/* -bad */
		blanklines_after_declarations = 1;
		break;
	case 24:		/* -nbad */
		blanklines_after_declarations = 0;
		break;
	case 25:		/* -bbb */
		blanklines_before_blockcomments = 1;
		break;
	case 26:		/* -nbbb */
		blanklines_before_blockcomments = 0;	
		break;
	case 27:		/* -cdb */
		comment_delimiter_on_blankline = 1;	
		break;
	case 28:		/* -ncdb */
		comment_delimiter_on_blankline = 0;	
		break;
	case 29:		/* -ce */
		cuddle_else = 1;	
		break;
	case 30:		/* -nce */
		cuddle_else = 0;	
		break;
	case 31:		/* -ci */
		continuation_indent = atoi(param_start);	
		break;
	case 32:		/* -cli */
		{	extern float    atof();
			ps.case_indent = atof(param_start); }
		break;
	case 33:		/* -di */
		ps.decl_indent = atoi(param_start);
		break;
	case 34:		/* -fc1 */
		format_col1_comments = 1;
		break;
	case 35:		/* -nfc1 */
		format_col1_comments = 0;
		break;
	case 36:		/* -ip */
		ps.indent_parameters = 1;	
		break;
	case 37:		/* -nip */
		ps.indent_parameters = 0;
		break;
	case 38:		/* -lp */
		lineup_to_parens = 1;
		break;
	case 39:		/* -nlp */
		lineup_to_parens = 0;
		break;
	case 40:		/* -pcs */
		proc_calls_space = 1;
		break;
	case 41:		/* -npcs */
		proc_calls_space = 0;
		break;
	case 42:		/* -psl */
		procnames_start_line = 1;
		break;
	case 43:		/* -npsl */
		procnames_start_line = 0;
		break;
	case 44:		/* -sc */
		star_comment_cont = 1;
		break;
	case 45:		/* -nsc */
		star_comment_cont = 0;
		break;
	case 46:		/* -sob */
		swallow_optional_blanklines = 1;
		break;
	case 47:		/* -nsob */
		swallow_optional_blanklines = 0;
		break;
	case 48:		/* -troff */
		troff = 1;
		break;
	case 49:		/* -lc */
		block_comment_max_col = atoi(param_start);
	break;
	case 51:		/* -bs */
		Bill_Shannon = true;
	break;
	case 52:		/* -nbs */
		Bill_Shannon = false;
	break;
	case 53:		/* -badp */
		blanklines_after_declarations_at_proctop = 1;
	break;
	case 54:		/* -nbadp */
		blanklines_after_declarations_at_proctop = 0;
	break;
	}
}



/* GETPRO - get profile file.  Profile file is max 127 characters */ 
 
getpro(buf, len)
char           *buf;	/* will receive contents of .pro file */
{
    register        chn, n;

    if ((chn = open(".indent.pro", 0)) < 0) {
	char            file[MAXPATHLEN];

	sprintf(file, "%s/.indent.pro", getenv("HOME"));
	chn = open(file, 0);
    }
    if (chn < 0)
	return (-1);
    n = read(chn, buf, len);
    if (n < 0)
	return (-1);
    buf[n--] = 0;	/* null terminate line */
    if (buf[n] == '\n')
	buf[n] = 0;
	close(chn);
	return (0);
}

/* strip of arguments in a string: p is address of a character pointer * 
   nextchr returns pointer to front of first arg arg is null terminated.
   p is reset to after arg for subsequent calls */

char	  *nxtarg(p)
char      **p;
{
    register char  *f, *b;

    f = *p;
    while (*f && *f <= ' ')
	f++;
    b = f;
    while (*b > ' ')
	b++;
    if (*b != 0)
	*b++ = 0;
    *p = b;
    return (f);
}


set_profile ()
{
    char            line[1000], *b;
    register char  *f;
    extern char    *nxtarg();

    if (getpro(line, sizeof line) < 0)
	return;
    b = line;
    if (verbose)
	printf("profile: %s\n", b);												
    while (*(f = nxtarg(&b)))
	set_option(f);																	
}

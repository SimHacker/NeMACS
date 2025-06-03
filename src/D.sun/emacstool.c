/*
 * UniPress Software Inc.
 */

#include <suntool/tool_hs.h>
#include <suntool/ttysw.h>
#include <stdio.h>

#include "unicorn.icon"

mpr_static(emacsic_mpr, 64, 64, 1, icon_data);

static	struct icon icon = {64, 64, (struct pixrect *)NULL, 0, 0, 64, 64,
	    &emacsic_mpr, 0, 0, 0, 0, (char *)NULL, (struct pixfont *)NULL,
	    ICON_BKGRDGRY};

static	sigwinchcatcher(), sigchldcatcher();

static	struct tool *tool;

static	char *normalname = "Unipress Emacs";

emacstool_main(argc, argv)
int    argc;
char **argv;
{
struct toolsw *ttysw;
char          *toolname = normalname;

	/*
	 * Create tool window
	 */
	tool = tool_create(toolname, TOOL_NAMESTRIPE, (struct rect *)0, &icon);
	if (tool == (struct tool *)NULL)
		exit(1);
	/*
	 * Create tty subwindow
	 */
	ttysw = ttysw_createtoolsubwindow(tool, "ttysw", TOOL_SWEXTENDTOEDGE,
	    TOOL_SWEXTENDTOEDGE);
	if (ttysw == (struct toolsw *)NULL)
		exit(1);
	/*
	 * Install tool in tree of windows
	 */
	(void) signal (SIGWINCH, sigwinchcatcher);
	tool_install(tool);
	/*
	 * Start tty process
	 */
	(void) signal (SIGCHLD, sigchldcatcher);

	argv[0] = "/usr/emacs/master/bin/emacs";
	argv[1] = NULL;
	if (ttysw_fork((struct ttyswubwindow *)ttysw->ts_data,
            argv,
	    &ttysw->ts_io.tio_inputmask,
	    &ttysw->ts_io.tio_outputmask,
	    &ttysw->ts_io.tio_exceptmask) == -1) {
		perror("emacstool");
		exit(1);
	}
	/*
	 * Handle input
	 */
	tool_select(tool, 1 /* means wait for child process to die*/);
	/*
	 * Cleanup
	 */
	tool_destroy(tool);
	exit(0);
}

static
sigchldcatcher()
{
	tool_sigchld(tool);
}

static
sigwinchcatcher()
{
	tool_sigwinch(tool);
}


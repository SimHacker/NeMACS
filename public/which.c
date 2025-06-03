#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
char *getenv();

#define	FAIL	-1

#if M_XENIX
#define	PATHDELIM	':'
#define PATHSEP		'/'
#else
#define	PATHDELIM	';'
#define PATHSEP		'\'
#endif

main(argc,argv)
char **argv;
{
    char dir[400], *path = getenv("PATH");
    struct stat st;
    while (--argc) {
	char *file = *++argv;
	char *p = path;
	int found = 0;
	while ( *p ) {
	    char *d = dir;
	    while (*p && *p != PATHDELIM) {
		*d++ = *p++;
	    }
	    if (*p) p++;
	    if (d == dir) *d++ = '.';
	    *d++ = PATHSEP;
	    strcpy(d,file);
	    if (stat(dir, &st) != FAIL) {
		found = 1;
		break;
	    }
	}
	if (found)
	    printf("%s\n",dir);
	else
	    printf("%s not found in %s\n", file, path);
    }
}  /* main */


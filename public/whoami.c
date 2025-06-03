#include <stdio.h>
#include <pwd.h>

int getuid(), geteuid(), getruid();

main(argc,argv)
char **argv;
{
    char *o;
    int uid, numeric = 0;
    uid = geteuid();
    while (--argc) {
	o = *++argv;
	while (*o)
	    switch (*o++) {
		case 'r':
		    uid = getuid();
		    *o = 0;
		    break;
		case 'e':
		    uid = geteuid();
		    *o = 0;
		    break;
		case 'n':
		    numeric = 1;
		    break;
		default:
		    fprintf(stderr, "You are a pinhead!\n");
		    exit(1);
            }
    }
    if (numeric)
	printf("%d\n",uid);
    else
	plogin(uid);
}

plogin(uid)
{
	extern struct passwd *getpwuid();
	struct passwd *pw = getpwuid(uid);
	puts(pw->pw_name);
	endpwent();
}


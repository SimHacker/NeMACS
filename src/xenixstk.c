#include <stdio.h>
#include <fcntl.h>	/* for O_RDONLY, O_RDWR */
#include <a.out.h>

struct xexec exec;
struct xext ext;
main (argc, argv)
char *argv[];
{
	int fd = open ("temacs", (argc > 1) ? O_RDWR : O_RDONLY);

	if (fd < 0) {
		perror ("cant open temacs");
		exit (1);
	}
	read_hdr (fd);

	if (argc > 1)
	{
		long stksize;
		(void) sscanf (argv[1], "%lx", &stksize);
		ext.xe_stksize = stksize;
	}
	Printf ("stack size of temacs = %lx\n", ext.xe_stksize);

	if (argc > 1)
		write_hdr (fd);
	exit (0);
}

read_hdr (fd)
{
	int	cc;

	(void) lseek (fd, 0L, 0); 
	cc = read (fd, &exec, sizeof (struct xexec));
	if (cc != sizeof (struct xexec)) {
		perror ("could not read exec header");
		exit (1);
	}
	cc = read (fd, &ext, sizeof (struct xext));
	if (cc != sizeof (struct xext)) {
		perror ("could not read ext header");
		exit (1);
	}
}

write_hdr (fd)
{
	int cc;

	(void) lseek (fd, 0L, 0); 
	cc = write (fd, &exec, sizeof (struct xexec));
	if (cc != sizeof (struct xexec)) {
		perror ("could not write exec header");
		exit (1);
	}
	cc = write (fd, &ext, sizeof (struct xext));
	if (cc != sizeof (struct xext)) {
		perror ("could not write ext header");
		exit (1);
	}
}

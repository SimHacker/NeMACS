dbadd printcap "printcapwords:af" <<"GEEB"
Node: af

af  str	  NULL	    name of accounting file
GEEB
dbadd printcap "printcapwords:br" <<"GEEB"
Node: br

br  num	  none	    if lp is a tty, set the baud rate  (ioctl call)
GEEB
dbadd printcap "printcapwords:cf" <<"GEEB"
Node: cf

cf  str	  NULL	    cifplot data filter
GEEB
dbadd printcap "printcapwords:df" <<"GEEB"
Node: df

df  str	  NULL	    tex data filter (DVI format)
GEEB
dbadd printcap "printcapwords:fc" <<"GEEB"
Node: fc

fc  num	  0	    if lp is a tty, clear flag bits (sgtty.h)
GEEB
dbadd printcap "printcapwords:ff" <<"GEEB"
Node: ff

ff  str	  "\f"	    string to send for a form feed
GEEB
dbadd printcap "printcapwords:fo" <<"GEEB"
Node: fo

fo  bool  false	    print a form feed	when device is opened
GEEB
dbadd printcap "printcapwords:fs" <<"GEEB"
Node: fs

fs  num	  0	    like `fc'	but set	bits
GEEB
dbadd printcap "printcapwords:gf" <<"GEEB"
Node: gf

gf  str	  NULL	    graph data filter	(plot (3X) format)
GEEB
dbadd printcap "printcapwords:ic" <<"GEEB"
Node: ic

ic  bool  false	    driver supports (nonstandard) ioctl to indent printout
GEEB
dbadd printcap "printcapwords:if" <<"GEEB"
Node: if

if  str	  NULL	    name of text filter which	does accounting
GEEB
dbadd printcap "printcapwords:lf" <<"GEEB"
Node: lf

lf  str	  "/dev/console"    error logging file name
GEEB
dbadd printcap "printcapwords:lo" <<"GEEB"
Node: lo

lo  str	  "lock"    name of lock file
GEEB
dbadd printcap "printcapwords:lp" <<"GEEB"
Node: lp

lp  str	  "/dev/lp0"  device name to open for output
GEEB
dbadd printcap "printcapwords:mx" <<"GEEB"
Node: mx

mx  num	  1000	    maximum file size (in BUFSIZ blocks), zero = unlimited
GEEB
dbadd printcap "printcapwords:nd" <<"GEEB"
Node: nd

nd  str	  NULL	    next directory for list of queues	(unimplemented)
GEEB
dbadd printcap "printcapwords:nf" <<"GEEB"
Node: nf

nf  str	  NULL	    ditroff data filter (device independent troff)
GEEB
dbadd printcap "printcapwords:of" <<"GEEB"
Node: of

of  str	  NULL	    name of output filtering program
GEEB
dbadd printcap "printcapwords:pl" <<"GEEB"
Node: pl

pl  num	  66	    page length (in lines)
GEEB
dbadd printcap "printcapwords:pw" <<"GEEB"
Node: pw

pw  num	  132	    page width (in characters)
GEEB
dbadd printcap "printcapwords:px" <<"GEEB"
Node: px

px  num	  0	    page width in pixels (horizontal)
GEEB
dbadd printcap "printcapwords:py" <<"GEEB"
Node: py

py  num	  0	    page length in pixels (vertical)
GEEB
dbadd printcap "printcapwords:rf" <<"GEEB"
Node: rf

rf  str	  NULL	    filter for printing FORTRAN style	text files
GEEB
dbadd printcap "printcapwords:rm" <<"GEEB"
Node: rm

rm  str	  NULL	    machine name for remote printer
GEEB
dbadd printcap "printcapwords:rp" <<"GEEB"
Node: rp

rp  str	  "lp"	    remote printer name argument
GEEB
dbadd printcap "printcapwords:rs" <<"GEEB"
Node: rs

rs  bool  false	    restrict remote users to those with local	accounts
GEEB
dbadd printcap "printcapwords:rw" <<"GEEB"
Node: rw

rw  bool  false	    open the printer device for reading and writing
GEEB
dbadd printcap "printcapwords:sb" <<"GEEB"
Node: sb

sb  bool  false	    short banner (one	line only)
GEEB
dbadd printcap "printcapwords:sc" <<"GEEB"
Node: sc

sc  bool  false	    suppress multiple	copies
GEEB
dbadd printcap "printcapwords:sd" <<"GEEB"
Node: sd

sd  str   "/usr/spool/lpd"  spool directory
GEEB
dbadd printcap "printcapwords:sf" <<"GEEB"
Node: sf

sf  bool  false	    suppress form feeds
GEEB
dbadd printcap "printcapwords:sh" <<"GEEB"
Node: sh

sh  bool  false	    suppress printing	of burst page header
GEEB
dbadd printcap "printcapwords:st" <<"GEEB"
Node: st

st  str	  "status"  status file name
GEEB
dbadd printcap "printcapwords:tf" <<"GEEB"
Node: tf

tf  str	  NULL	    troff data filter	(cat phototypesetter)
GEEB
dbadd printcap "printcapwords:tr" <<"GEEB"
Node: tr

tr  str	  NULL	    trailer string to	print when queue empties
GEEB
dbadd printcap "printcapwords:vf" <<"GEEB"
Node: vf

vf  str	  NULL	    raster image filter
GEEB
dbadd printcap "printcapwords:xc" <<"GEEB"
Node: xc

xc  num	  0	    if lp is a tty, clear local mode bits (tty (4))
GEEB
dbadd printcap "printcapwords:xs" <<"GEEB"
Node: xs

xs  num	  0	    like `xc'	but set	bits
GEEB

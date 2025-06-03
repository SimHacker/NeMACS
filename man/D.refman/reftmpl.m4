define(condflag, `FEEGENSKORG')
define(condif, condflag `$1')
define(condend, condflag-end`
')
define(cond, condif(`$1')
$2$3$4$5$6$7$8$9
condend)
define(nroff, `$1
')
define(ispresent, `_|_?`$1'_|_')
define(contentsofnl, `_|_`$1'_|_
')
define(contentsof, `_|_`$1'_|_')
define(ifpresent, cond(ispresent(`$1'), $2$3$4$5$6$7$8$9))
define(section, `.SC 2 "$1"
$2$3$4$5$6$7$8$9.SE 2
')
define(para, `.LP
'$1$2$3$4$5$6$7$8$9`
')
define(nofill, `.nf
'$1$2$3$4$5$6$7$8$9`
.fi
')
define(nofillpara, para(nofill($1,$2,$3,$4,$5,$6,$7,$8,$9)))

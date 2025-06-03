if (-f /usr/NeWS/bin/init.csh) then
    source /usr/NeWS/bin/init.csh
endif
alias mail	Mail
alias sps	'setenv NEWSSERVER `setnewshost \!*`'	
alias ce	'cd $src'
alias cr	'cd $ref'
alias cl	'set nonomatch; rm -f .[BC]* *.CKP *.BAK .emacs_[0-9][0-9]*; set nomatch'
alias cs	'cd $sun'
alias ct	'cd $t'
alias cx	'cd $x'
alias env	printenv
alias h		history
alias pwd	'echo $cwd'
alias tl	"tail \!* /usr/spool/uucp/LOGFILE"
alias wr	"write \!* <<"
alias vd	'ls -lgs \!*|more'

set history=100 time=15 mail=30
if (! $?user) then
    if (-f /bin/whoami) then
	set user=`whoami`
    else
        set user=mg
    endif
endif
if ($?prompt) then
    if ($user == root) then
	set prompt=`hostname`' \!$ '
    else
	set prompt=`hostname`' \!% '
    endif
    if ( $?Xstartup ) then
	    ( uwm & xload =350x120+790+0& ) >& /dev/null
	    unsetenv Xstartup
    endif
endif

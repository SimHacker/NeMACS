#source ~/.ttyrc
setenv NAME "required by law"
setenv PATH ":/usr/local/bin:$HOME/bin:/usr/bsd:/usr/ucb:/bin:/usr/bin:/usr/NeWS/bin:/usr/NeWS/hosts:/usr/new/X:/etc:/usr/etc:/usr/suntool"
setenv EPATH ':/usr/local/lib/emacs/maclib:~/maclib'
setenv ESHELL /bin/sh
setenv ISHELL /bin/csh
setenv root /usr/emacs/master
setenv bin  ${root}/bin 
setenv doc  ${root}/doc 
setenv src  ${root}/src 
setenv ps   ${root}/ps 
setenv cps  ${root}/c2ps 
setenv demo ${root}/demo 
setenv man  ${root}/man 
setenv mac  ${root}/maclib 
setenv dat  ${root}/databases 
setenv upd  ${root}/update
setenv cnf  ${root}/config
setenv x    ${root}/src.mg
setenv err  ~em/errata
setenv fix  $err/D.fixes
setenv rel  $doc/D.relnotes
setenv ins  $doc/D.install
setenv ref  $man/D.refman
setenv lus  $man/D.lusersguide

setenv uup "/usr/spool/uucppublic"
setenv us  "/usr/spool/uucp"
setenv ul  "/usr/lib/uucp"
setenv nsrc "/usr/local/src/news/src"
setenv ns  "/usr/spool/news"
setenv nl  "/usr/lib/news"
set ignoreeof
umask 2

#if ( `tty` == /dev/console ) then
#    echo -n "Use X? "
#    if ( $< == "y" ) then
#	setenv Xstartup yes
#	echo -n Starting X... && sleep 5 && echo '' && exec xinit =80x65+1+25
#	unsetenv Xstartup
#    endif
#endif

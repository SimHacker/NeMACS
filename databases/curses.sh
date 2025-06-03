dbadd quickinfo "describewords:addch" << OORN
Node: addch

     addch(ch)                          add a character to stdscr
OORN
dbadd quickinfo "describewords:addstr" << OORN
Node: addstr

     addstr(str)                        add a string to stdscr
OORN
dbadd quickinfo "describewords:box" << OORN
Node: box

     box(win,vert,hor)                  draw a box around a  window
OORN
dbadd quickinfo "describewords:cbreak" << OORN
Node: cbreak

     cbreak()                           set cbreak mode
OORN
dbadd quickinfo "describewords:clear" << OORN
Node: clear

     clear()                            clear stdscr
OORN
dbadd quickinfo "describewords:clearok" << OORN
Node: clearok

     clearok(scr,boolf)                 set clear flag for scr
OORN
dbadd quickinfo "describewords:clrtobot" << OORN
Node: clrtobot

     clrtobot()                         clear to bottom on stdscr
OORN
dbadd quickinfo "describewords:clrtoeol" << OORN
Node: clrtoeol

     clrtoeol()                         clear to end of  line  on stdscr
OORN
dbadd quickinfo "describewords:delch" << OORN
Node: delch

     delch()                            delete a character
OORN
dbadd quickinfo "describewords:deleteln" << OORN
Node: deleteln

     deleteln()                         delete a line
OORN
dbadd quickinfo "describewords:delwin" << OORN
Node: delwin

     delwin(win)                        delete win
OORN
dbadd quickinfo "describewords:echo" << OORN
Node: echo

     echo()                             set echo mode
OORN
dbadd quickinfo "describewords:endwin" << OORN
Node: endwin

     endwin()                           end window modes
OORN
dbadd quickinfo "describewords:erase" << OORN
Node: erase

     erase()                            erase stdscr
OORN
dbadd quickinfo "describewords:flusok" << OORN
Node: flusok

     flusok(win,boolf)                  set flush-on-refresh flag for win
OORN
dbadd quickinfo "describewords:getch" << OORN
Node: getch

     getch()                            get a char through stdscr
OORN
dbadd quickinfo "describewords:getcap" << OORN
Node: getcap

     getcap(name)                       get terminal capability name
OORN
dbadd quickinfo "describewords:getstr" << OORN
Node: getstr

     getstr(str)                        get a string through stdscr
OORN
dbadd quickinfo "describewords:gettmode" << OORN
Node: gettmode

     gettmode()                         get tty modes
OORN
dbadd quickinfo "describewords:getyx" << OORN
Node: getyx

     getyx(win,y,x)                     get (y,x) coordinates
OORN
dbadd quickinfo "describewords:inch" << OORN
Node: inch

     inch()                             get char at current (y,x) coordinates
OORN
dbadd quickinfo "describewords:initscr" << OORN
Node: initscr

     initscr()                          initialize screens
OORN
dbadd quickinfo "describewords:insch" << OORN
Node: insch

     insch(c)                           insert a char
OORN
dbadd quickinfo "describewords:insertln" << OORN
Node: insertln

     insertln()                         insert a line
OORN
dbadd quickinfo "describewords:leaveok" << OORN
Node: leaveok

     leaveok(win,boolf)                 set leave flag for win
OORN
dbadd quickinfo "describewords:longname" << OORN
Node: longname

     longname(termbuf,name)             get long name from  termbuf
OORN
dbadd quickinfo "describewords:move" << OORN
Node: move

     move(y,x)                          move to (y,x) on stdscr
OORN
dbadd quickinfo "describewords:mvcur" << OORN
Node: mvcur

     mvcur(lasty,lastx,newy,newx)       actually move cursor
OORN
dbadd quickinfo "describewords:newwin" << OORN
Node: newwin

     newwin(lines,cols,begin_y,begin_x) create a new window
OORN
dbadd quickinfo "describewords:nl" << OORN
Node: nl

     nl()                               set NEWLINE mapping
OORN
dbadd quickinfo "describewords:nocbreak" << OORN
Node: nocbreak

     nocbreak()                         unset cbreak mode
OORN
dbadd quickinfo "describewords:noecho" << OORN
Node: noecho

     noecho()                           unset echo mode
OORN
dbadd quickinfo "describewords:nonl" << OORN
Node: nonl

     nonl()                             unset NEWLINE mapping
OORN
dbadd quickinfo "describewords:noraw" << OORN
Node: noraw

     noraw()                            unset raw mode
OORN
dbadd quickinfo "describewords:overlay" << OORN
Node: overlay

     overlay(win1,win2)                 overlay win1 on win2
OORN
dbadd quickinfo "describewords:overwrite" << OORN
Node: overwrite

     overwrite(win1,win2)               overwrite win1 on top of win2
OORN
dbadd quickinfo "describewords:printw" << OORN
Node: printw

     printw(fmt,arg1,arg2,...)          printf on stdscr
OORN
dbadd quickinfo "describewords:raw" << OORN
Node: raw

     raw()                              set raw mode
OORN
dbadd quickinfo "describewords:refresh" << OORN
Node: refresh

     refresh()                          make current screen look like stdscr
OORN
dbadd quickinfo "describewords:resetty" << OORN
Node: resetty

     resetty()                          reset tty flags to stored value
OORN
dbadd quickinfo "describewords:savetty" << OORN
Node: savetty

     savetty()                          stored current tty flags
OORN
dbadd quickinfo "describewords:scanw" << OORN
Node: scanw

     scanw(fmt,arg1,arg2,...)           scanf through stdscr
OORN
dbadd quickinfo "describewords:scroll" << OORN
Node: scroll

     scroll(win)                        scroll win one line
OORN
dbadd quickinfo "describewords:scrollok" << OORN
Node: scrollok

     scrollok(win,boolf)                set scroll flag
OORN
dbadd quickinfo "describewords:setterm" << OORN
Node: setterm

     setterm(name)                      set term variables for name
OORN
dbadd quickinfo "describewords:standend" << OORN
Node: standend

     standend()                         end standout mode
OORN
dbadd quickinfo "describewords:standout" << OORN
Node: standout

     standout()                         start standout mode
OORN
dbadd quickinfo "describewords:subwin" << OORN
Node: subwin

     subwin(win,lines,cols,beg_y,beg_x) create a subwindow
OORN
dbadd quickinfo "describewords:touchline" << OORN
Node: touchline

     touchline(win,y,sx,ex)             mark line y sx through sy as changed
OORN
dbadd quickinfo "describewords:touchoverlap" << OORN
Node: touchoverlap

     touchoverlap(win1,win2)            mark overlap of win1 on win2 as changed
OORN
dbadd quickinfo "describewords:touchwin" << OORN
Node: touchwin

     touchwin(win)                      "change" all of win
OORN
dbadd quickinfo "describewords:unctrl" << OORN
Node: unctrl

     unctrl(ch)                         printable version of ch
OORN
dbadd quickinfo "describewords:waddch" << OORN
Node: waddch

     waddch(win,ch)                     add char to win
OORN
dbadd quickinfo "describewords:waddstr" << OORN
Node: waddstr

     waddstr(win,str)                   add string to win
OORN
dbadd quickinfo "describewords:wclear" << OORN
Node: wclear

     wclear(win)                        clear win
OORN
dbadd quickinfo "describewords:wclrtobot" << OORN
Node: wclrtobot

     wclrtobot(win)                     clear to bottom of win
OORN
dbadd quickinfo "describewords:wclrtoeol" << OORN
Node: wclrtoeol

     wclrtoeol(win)                     clear to end of line on win
OORN
dbadd quickinfo "describewords:wdelch" << OORN
Node: wdelch

     wdelch (win,c)                     delete char from win
OORN
dbadd quickinfo "describewords:wdeleteln" << OORN
Node: wdeleteln

     wdeleteln(win)                     delete line from win
OORN
dbadd quickinfo "describewords:werase" << OORN
Node: werase

     werase(win)                        erase win
OORN
dbadd quickinfo "describewords:wgetch" << OORN
Node: wgetch

     wgetch(win)                        get a char through win
OORN
dbadd quickinfo "describewords:wgetstr" << OORN
Node: wgetstr

     wgetstr (win,str)                  get a string through win
OORN
dbadd quickinfo "describewords:winch" << OORN
Node: winch

     winch(win)                         get char at current (y,x) in win
OORN
dbadd quickinfo "describewords:winsch" << OORN
Node: winsch

     winsch (win,c)                     insert character into win
OORN
dbadd quickinfo "describewords:winsertln" << OORN
Node: winsertln

     winsertln(win)                     insert line into win
OORN
dbadd quickinfo "describewords:wmove" << OORN
Node: wmove

     wmove(win,y,x)                     set current (y,x) coordinates on win
OORN
dbadd quickinfo "describewords:wprintw" << OORN
Node: wprintw

     wprintw(win,fmt,arg1,arg2,...)     printf on win
OORN
dbadd quickinfo "describewords:wrefresh" << OORN
Node: wrefresh

     wrefresh(win)                      make screen look like win
OORN
dbadd quickinfo "describewords:wscanw" << OORN
Node: wscanw

     wscanw(win,fmt,arg1,arg2,...)      scanf through win
OORN
dbadd quickinfo "describewords:wstandend" << OORN
Node: wstandend

     wstandend(win)                     end standout mode on win
OORN
dbadd quickinfo "describewords:wstandout" << OORN
Node: wstandout

     wstandout(win)                     start standout mode on win
OORN

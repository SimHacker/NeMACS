dbadd terminfo "bw" <<"OORST"
bw      bw  auto_left_margin	  B cub1 wraps from column 0 to last column
OORST
dbadd terminfo "am" <<"OORST"
am      am  auto_right_margin     B Terminal has automatic margins
OORST
dbadd terminfo "xsb" <<"OORST"
xsb     xb  beehive_glitch	  B Beehive (f1=escape, f2=ctrl C)
OORST
dbadd terminfo "xhp" <<"OORST"
xhp     xs  ceol_standout_glitch  B Standout not erased by overwriting (hp)
OORST
dbadd terminfo "xenl" <<"OORST"
xenl    xn  eat_newline_glitch	  B newline ignored after 80 cols (Concept)
OORST
dbadd terminfo "eo" <<"OORST"
eo      eo  erase_overstrike	  B Can erase overstrikes with a blank
OORST
dbadd terminfo "gn" <<"OORST"
gn      gn  generic_type	  B Generic line type (e.g., dialup, switch).
OORST
dbadd terminfo "hc" <<"OORST"
hc      hc  hard_copy		  B Hardcopy terminal
OORST
dbadd terminfo "km" <<"OORST"
km      km  has_meta_key	  B Has a meta key (shift, sets parity bit)
OORST
dbadd terminfo "hs" <<"OORST"
hs      hs  has_status_line	  B Has extra "status line"
OORST
dbadd terminfo "in" <<"OORST"
in      in  insert_null_glitch	  B Insert mode distinguishes nulls
OORST
dbadd terminfo "da" <<"OORST"
da      da  memory_above	  B Display may be retained above the screen
OORST
dbadd terminfo "db" <<"OORST"
db      db  memory_below	  B Display may be retained below the screen
OORST
dbadd terminfo "mir" <<"OORST"
mir     mi  move_insert_mode	  B Safe to move while in insert mode
OORST
dbadd terminfo "msgr" <<"OORST"
msgr    ms  move_standout_mode	  B Safe to move in standout modes
OORST
dbadd terminfo "os" <<"OORST"
os      os  over_strike		  B Terminal overstrikes
OORST
dbadd terminfo "eslok" <<"OORST"
eslok   es  status_line_esc_ok	  B Escape can be used on the status line
OORST
dbadd terminfo "xt" <<"OORST"
xt      xt  teleray_glitch	  B Tabs ruin, magic so char (Teleray 1061)
OORST
dbadd terminfo "hz" <<"OORST"
hz      hz  tilde_glitch	  B Hazeltine; can not print ~'s
OORST
dbadd terminfo "ul" <<"OORST"
ul      ul  transparent_underline B underline character overstrikes
OORST
dbadd terminfo "xon" <<"OORST"
xon     xo  xon_xoff		  B Terminal uses xon/xoff handshaking
OORST
dbadd terminfo "cols" <<"OORST"
cols    co  columns		  N Number of columns in a line
OORST
dbadd terminfo "it" <<"OORST"
it      it  init_tabs		  N Tabs initially every # spaces
OORST
dbadd terminfo "lines" <<"OORST"
lines   li  lines		  N Number of lines on screen or page
OORST
dbadd terminfo "lm" <<"OORST"
lm      lm  lines_of_memory	  N Lines of memory if > lines.  0 means varies
OORST
dbadd terminfo "xmc" <<"OORST"
xmc     sg  magic_cookie_glitch	  N Number of blank chars left by smso or rmso
OORST
dbadd terminfo "pb" <<"OORST"
pb      pb  padding_baud_rate	  N Lowest baud where cr/nl padding is needed
OORST
dbadd terminfo "vt" <<"OORST"
vt      vt  virtual_terminal	  N Virtual terminal number (UNIX system)
OORST
dbadd terminfo "wsl" <<"OORST"
wsl     ws  width_status_line     N No. columns in status line
OORST
dbadd terminfo "cbt" <<"OORST"
cbt     bt  back_tab		  S Back tab (P)
OORST
dbadd terminfo "bel" <<"OORST"
bel     bl  bell		  S Audible signal (bell) (P)
OORST
dbadd terminfo "cr" <<"OORST"
cr      cr  carriage_return	  S Carriage return (P*)
OORST
dbadd terminfo "csr" <<"OORST"
csr     cs  change_scroll_region  S change to lines #1 through #2 (vt100)(PG)
OORST
dbadd terminfo "tbc" <<"OORST"
tbc     ct  clear_all_tabs	  S Clear all tab stops (P)
OORST
dbadd terminfo "clear" <<"OORST"
clear   cl  clear_screen	  S Clear screen and home cursor (P*)
OORST
dbadd terminfo "el" <<"OORST"
el      ce  clr_eol		  S Clear to end of line (P)
OORST
dbadd terminfo "ed" <<"OORST"
ed      cd  clr_eos		  S Clear to end of display (P*)
OORST
dbadd terminfo "hpa" <<"OORST"
hpa     ch  column_address	  S Set cursor column (PG)
OORST
dbadd terminfo "cmdch" <<"OORST"
cmdch   CC  command_character	  S Term. settable cmd char in prototype
OORST
dbadd terminfo "cup" <<"OORST"
cup     cm  cursor_address	  S Screen rel. cursor motion row#1 col#2 (PG)
OORST
dbadd terminfo "cud1" <<"OORST"
cud1    do  cursor_down		  S Down one line
OORST
dbadd terminfo "home" <<"OORST"
home    ho  cursor_home		  S Home cursor (if no cup)
OORST
dbadd terminfo "civis" <<"OORST"
civis   vi  cursor_invisible	  S Make cursor invisible
OORST
dbadd terminfo "cub1" <<"OORST"
cub1    le  cursor_left		  S Move cursor left one space
OORST
dbadd terminfo "mrcup" <<"OORST"
mrcup   CM  cursor_mem_address	  S Memory relative cursor addressing
OORST
dbadd terminfo "cnorm" <<"OORST"
cnorm   ve  cursor_normal	  S Make cursor appear normal (undo vs/vi)
OORST
dbadd terminfo "cuf1" <<"OORST"
cuf1    nd  cursor_right	  S Non-destructive space (cursor right)
OORST
dbadd terminfo "ll" <<"OORST"
ll      ll  cursor_to_ll	  S Last line, first column (if no cup)
OORST
dbadd terminfo "cuu1" <<"OORST"
cuu1    up  cursor_up		  S Upline (cursor up)
OORST
dbadd terminfo "cvvis" <<"OORST"
cvvis   vs  cursor_visible	  S Make cursor very visible
OORST
dbadd terminfo "dch1" <<"OORST"
dch1    dc  delete_character	  S Delete character (P*)
OORST
dbadd terminfo "dl1" <<"OORST"
dl1     dl  delete_line		  S Delete line (P*)
OORST
dbadd terminfo "dsl" <<"OORST"
dsl     ds  dis_status_line	  S Disable status line
OORST
dbadd terminfo "hd" <<"OORST"
hd      hd  down_half_line	  S Half-line down (forward 1/2 linefeed)
OORST
dbadd terminfo "smacs" <<"OORST"
smacs   as  enter_alt_charset_mode S Start alternate character set (P)
OORST
dbadd terminfo "blink" <<"OORST"
blink   mb  enter_blink_mode	  S Turn on blinking
OORST
dbadd terminfo "bold" <<"OORST"
bold    md  enter_bold_mode	  S Turn on bold (extra bright) mode
OORST
dbadd terminfo "smcup" <<"OORST"
smcup   ti  enter_ca_mode	  S String to begin programs that use cup
OORST
dbadd terminfo "smdc" <<"OORST"
smdc    dm  enter_delete_mode	  S Delete mode (enter)
OORST
dbadd terminfo "dim" <<"OORST"
dim     mh  enter_dim_mode	  S Turn on half-bright mode
OORST
dbadd terminfo "smir" <<"OORST"
smir    im  enter_insert_mode	  S Insert mode (enter);
OORST
dbadd terminfo "prot" <<"OORST"
prot    mp  enter_protected_mode  S Turn on protected mode
OORST
dbadd terminfo "rev" <<"OORST"
rev     mr  enter_reverse_mode	  S Turn on reverse video mode
OORST
dbadd terminfo "invis" <<"OORST"
invis   mk  enter_secure_mode	  S Turn on blank mode (chars invisible)
OORST
dbadd terminfo "smso" <<"OORST"
smso    so  enter_standout_mode	  S Begin stand out mode
OORST
dbadd terminfo "smul" <<"OORST"
smul    us  enter_underline_mode  S Start underscore mode
OORST
dbadd terminfo "ech" <<"OORST"
ech     ec  erase_chars		  S Erase #1 characters (PG)
OORST
dbadd terminfo "rmacs" <<"OORST"
rmacs   ae  exit_alt_charset_mode S End alternate character set (P)
OORST
dbadd terminfo "sgr0" <<"OORST"
sgr0    me  exit_attribute_mode	  S Turn off all attributes
OORST
dbadd terminfo "rmcup" <<"OORST"
rmcup   te  exit_ca_mode	  S String to end programs that use cup
OORST
dbadd terminfo "rmdc" <<"OORST"
rmdc    ed  exit_delete_mode	  S End delete mode
OORST
dbadd terminfo "rmir" <<"OORST"
rmir    ei  exit_insert_mode	  S End insert mode
OORST
dbadd terminfo "rmso" <<"OORST"
rmso    se  exit_standout_mode	  S End stand out mode
OORST
dbadd terminfo "rmul" <<"OORST"
rmul    ue  exit_underline_mode	  S End underscore mode
OORST
dbadd terminfo "flash" <<"OORST"
flash   vb  flash_screen	  S Visible bell (may not move cursor)
OORST
dbadd terminfo "ff" <<"OORST"
ff      ff  form_feed		  S Hardcopy terminal page eject (P*)
OORST
dbadd terminfo "fsl" <<"OORST"
fsl     fs  from_status_line	  S Return from status line
OORST
dbadd terminfo "is1" <<"OORST"
is1     i1  init_1string	  S Terminal initialization string
OORST
dbadd terminfo "is2" <<"OORST"
is2     i2  init_2string	  S Terminal initialization string
OORST
dbadd terminfo "is3" <<"OORST"
is3     i3  init_3string	  S Terminal initialization string
OORST
dbadd terminfo "if" <<"OORST"
if      if  init_file		  S Name of file containing is
OORST
dbadd terminfo "ich1" <<"OORST"
ich1    ic  insert_character	  S Insert character (P)
OORST
dbadd terminfo "il1" <<"OORST"
il1     al  insert_line		  S Add new blank line (P*)
OORST
dbadd terminfo "ip" <<"OORST"
ip      ip  insert_padding	  S Insert pad after character inserted (p*)
OORST
dbadd terminfo "kbs" <<"OORST"
kbs     kb  key_backspace	  S Sent by backspace key
OORST
dbadd terminfo "ktbc" <<"OORST"
ktbc    ka  key_catab		  S Sent by clear-all-tabs key
OORST
dbadd terminfo "kclr" <<"OORST"
kclr    kC  key_clear		  S Sent by clear screen or erase key
OORST
dbadd terminfo "kctab" <<"OORST"
kctab   kt  key_ctab		  S Sent by clear-tab key
OORST
dbadd terminfo "kdch1" <<"OORST"
kdch1   kD  key_dc		  S Sent by delete character key
OORST
dbadd terminfo "kdl1" <<"OORST"
kdl1    kL  key_dl		  S Sent by delete line key
OORST
dbadd terminfo "kcud1" <<"OORST"
kcud1   kd  key_down		  S Sent by terminal down arrow key
OORST
dbadd terminfo "krmir" <<"OORST"
krmir   kM  key_eic		  S Sent by rmir or smir in insert mode
OORST
dbadd terminfo "kel" <<"OORST"
kel     kE  key_eol		  S Sent by clear-to-end-of-line key
OORST
dbadd terminfo "ked" <<"OORST"
ked     kS  key_eos		  S Sent by clear-to-end-of-screen key
OORST
dbadd terminfo "kf0" <<"OORST"
kf0     k0  key_f0		  S Sent by function key f0
OORST
dbadd terminfo "kf1" <<"OORST"
kf1     k1  key_f1		  S Sent by function key f1
OORST
dbadd terminfo "kf10" <<"OORST"
kf10    k   key_f10		  S Sent by function key f10
OORST
dbadd terminfo "kf2" <<"OORST"
kf2     k2  key_f2		  S Sent by function key f2
OORST
dbadd terminfo "kf3" <<"OORST"
kf3     k3  key_f3		  S Sent by function key f3
OORST
dbadd terminfo "kf4" <<"OORST"
kf4     k4  key_f4		  S Sent by function key f4
OORST
dbadd terminfo "kf5" <<"OORST"
kf5     k5  key_f5		  S Sent by function key f5
OORST
dbadd terminfo "kf6" <<"OORST"
kf6     k6  key_f6		  S Sent by function key f6
OORST
dbadd terminfo "kf7" <<"OORST"
kf7     k7  key_f7		  S Sent by function key f7
OORST
dbadd terminfo "kf8" <<"OORST"
kf8     k8  key_f8		  S Sent by function key f8
OORST
dbadd terminfo "kf9" <<"OORST"
kf9     k9  key_f9		  S Sent by function key f9
OORST
dbadd terminfo "khome" <<"OORST"
khome   kh  key_home		  S Sent by home key
OORST
dbadd terminfo "kich1" <<"OORST"
kich1   kI  key_ic		  S Sent by ins char/enter ins mode key
OORST
dbadd terminfo "kil1" <<"OORST"
kil1    kA  key_il		  S Sent by insert line
OORST
dbadd terminfo "kcub1" <<"OORST"
kcub1   kl  key_left		  S Sent by terminal left arrow key
OORST
dbadd terminfo "kll" <<"OORST"
kll     kH  key_ll		  S Sent by home-down key
OORST
dbadd terminfo "knp" <<"OORST"
knp     kN  key_npage		  S Sent by next-page key
OORST
dbadd terminfo "kpp" <<"OORST"
kpp     kP  key_ppage		  S Sent by previous-page key
OORST
dbadd terminfo "kcuf1" <<"OORST"
kcuf1   kr  key_right		  S Sent by terminal right arrow key
OORST
dbadd terminfo "kind" <<"OORST"
kind    kF  key_sf		  S Sent by scroll-forward/down key
OORST
dbadd terminfo "kri" <<"OORST"
kri     kR  key_sr		  S Sent by scroll-backward/up key
OORST
dbadd terminfo "khts" <<"OORST"
khts    kT  key_stab		  S Sent by set-tab key
OORST
dbadd terminfo "kcuu1" <<"OORST"
kcuu1   ku  key_up		  S Sent by terminal up arrow key
OORST
dbadd terminfo "rmkx" <<"OORST"
rmkx    ke  keypad_local	  S Out of "keypad transmit" mode
OORST
dbadd terminfo "smkx" <<"OORST"
smkx    ks  keypad_xmit		  S Put terminal in "keypad transmit" mode
OORST
dbadd terminfo "lf0" <<"OORST"
lf0     l0  lab_f0		  S Labels on function key f0 if not f0
OORST
dbadd terminfo "lf1" <<"OORST"
lf1     l1  lab_f1		  S Labels on function key f1 if not f1
OORST
dbadd terminfo "lf10" <<"OORST"
lf10    la  lab_f10		  S Labels on function key f10 if not f10
OORST
dbadd terminfo "lf2" <<"OORST"
lf2     l2  lab_f2		  S Labels on function key f2 if not f2
OORST
dbadd terminfo "lf3" <<"OORST"
lf3     l3  lab_f3		  S Labels on function key f3 if not f3
OORST
dbadd terminfo "lf4" <<"OORST"
lf4     l4  lab_f4		  S Labels on function key f4 if not f4
OORST
dbadd terminfo "lf5" <<"OORST"
lf5     l5  lab_f5		  S Labels on function key f5 if not f5
OORST
dbadd terminfo "lf6" <<"OORST"
lf6     l6  lab_f6		  S Labels on function key f6 if not f6
OORST
dbadd terminfo "lf7" <<"OORST"
lf7     l7  lab_f7		  S Labels on function key f7 if not f7
OORST
dbadd terminfo "lf8" <<"OORST"
lf8     l8  lab_f8		  S Labels on function key f8 if not f8
OORST
dbadd terminfo "lf9" <<"OORST"
lf9     l9  lab_f9		  S Labels on function key f9 if not f9
OORST
dbadd terminfo "smm" <<"OORST"
smm     mm  meta_on		  S Turn on "meta mode" (8th bit)
OORST
dbadd terminfo "meml" <<"OORST"
meml    ml  memory_lock		  S Enable memory lock
OORST
dbadd terminfo "memu" <<"OORST"
memu    mu  memory_unlock 	  S Disable memory lock
OORST
dbadd terminfo "rmm" <<"OORST"
rmm     mo  meta_off		  S Turn off "meta mode"
OORST
dbadd terminfo "nel" <<"OORST"
nel     nw  newline		  S Newline (behaves like cr followed by lf)
OORST
dbadd terminfo "pad" <<"OORST"
pad     pc  pad_char		  S Pad character (rather than null)
OORST
dbadd terminfo "dch" <<"OORST"
dch     DC  parm_dch		  S Delete #1 chars (PG*)
OORST
dbadd terminfo "dl" <<"OORST"
dl      DL  parm_delete_line	  S Delete #1 lines (PG*)
OORST
dbadd terminfo "cud" <<"OORST"
cud     DO  parm_down_cursor	  S Move cursor down #1 lines (PG*)
OORST
dbadd terminfo "ich" <<"OORST"
ich     IC  parm_ich		  S Insert #1 blank chars (PG*)
OORST
dbadd terminfo "indn" <<"OORST"
indn    SF  parm_index		  S Scroll forward #1 lines (PG)
OORST
dbadd terminfo "il" <<"OORST"
il      AL  parm_insert_line	  S Add #1 new blank lines (PG*)
OORST
dbadd terminfo "cub" <<"OORST"
cub     LE  parm_left_cursor	  S Move cursor left #1 spaces (PG)
OORST
dbadd terminfo "cuf" <<"OORST"
cuf     RI  parm_right_cursor	  S Move cursor right #1 spaces (PG*)
OORST
dbadd terminfo "rin" <<"OORST"
rin     SR  parm_rindex		  S Scroll backward #1 lines (PG)
OORST
dbadd terminfo "cuu" <<"OORST"
cuu     UP  parm_up_cursor	  S Move cursor up #1 lines (PG*)
OORST
dbadd terminfo "pfkey" <<"OORST"
pfkey   pk  pkey_key		  S Prog funct key #1 to type string #2
OORST
dbadd terminfo "pfloc" <<"OORST"
pfloc   pl  pkey_local		  S Prog funct key #1 to execute string #2
OORST
dbadd terminfo "pfx" <<"OORST"
pfx     px  pkey_xmit		  S Prog funct key #1 to xmit string #2
OORST
dbadd terminfo "mc0" <<"OORST"
mc0     ps  print_screen	  S Print contents of the screen
OORST
dbadd terminfo "mc4" <<"OORST"
mc4     pf  prtr_off		  S Turn off the printer
OORST
dbadd terminfo "mc5" <<"OORST"
mc5     po  prtr_on		  S Turn on the printer
OORST
dbadd terminfo "rep" <<"OORST"
rep     rp  repeat_char		  S Repeat char #1 #2 times. (PG*)
OORST
dbadd terminfo "rs1" <<"OORST"
rs1     r1  reset_1string	  S Reset terminal completely to sane modes.
OORST
dbadd terminfo "rs2" <<"OORST"
rs2     r2  reset_2string	  S Reset terminal completely to sane modes.
OORST
dbadd terminfo "rs3" <<"OORST"
rs3     r3  reset_3string	  S Reset terminal completely to sane modes.
OORST
dbadd terminfo "rf" <<"OORST"
rf      rf  reset_file		  S Name of file containing reset string
OORST
dbadd terminfo "rc" <<"OORST"
rc      rc  restore_cursor	  S Restore cursor to position of last sc
OORST
dbadd terminfo "vpa" <<"OORST"
vpa     cv  row_address		  S Vertical position absolute (set row) (PG)
OORST
dbadd terminfo "sc" <<"OORST"
sc      sc  save_cursor		  S Save cursor position (P)
OORST
dbadd terminfo "ind" <<"OORST"
ind     sf  scroll_forward	  S Scroll text up (P)
OORST
dbadd terminfo "ri" <<"OORST"
ri      sr  scroll_reverse	  S Scroll text down (P)
OORST
dbadd terminfo "sgr" <<"OORST"
sgr     sa  set_attributes	  S Define the video attributes (PG9)
OORST
dbadd terminfo "hts" <<"OORST"
hts     st  set_tab		  S Set a tab in all rows, current column
OORST
dbadd terminfo "wind" <<"OORST"
wind    wi  set_window		  S Current window is lines #1-#2 cols #3-#4
OORST
dbadd terminfo "ht" <<"OORST"
ht      ta  tab			  S Tab to next 8 space hardware tab stop
OORST
dbadd terminfo "tsl" <<"OORST"
tsl     ts  to_status_line	  S Go to status line, column #1
OORST
dbadd terminfo "uc" <<"OORST"
uc      uc  underline_char	  S Underscore one char and move past it
OORST
dbadd terminfo "hu" <<"OORST"
hu      hu  up_half_line	  S Half-line up (reverse 1/2 linefeed)
OORST
dbadd terminfo "iprog" <<"OORST"
iprog   iP  init_prog		  S Path name of program for init
OORST
dbadd terminfo "ka1" <<"OORST"
ka1     K1  key_a1		  S Upper left of keypad
OORST
dbadd terminfo "ka3" <<"OORST"
ka3     K3  key_a3		  S Upper right of keypad
OORST
dbadd terminfo "kb2" <<"OORST"
kb2     K2  key_b2		  S Center of keypad
OORST
dbadd terminfo "kc1" <<"OORST"
kc1     K4  key_c1		  S Lower left of keypad
OORST
dbadd terminfo "kc3" <<"OORST"
kc3     K5  key_c3		  S Lower right of keypad
OORST
dbadd terminfo "mc5p" <<"OORST"
mc5p    pO  prtr_non		  S Turn on the printer for #1 bytes
OORST

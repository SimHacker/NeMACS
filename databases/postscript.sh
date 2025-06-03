dbadd postscript "postscriptwords:dictstackunderflow" <<"</FoO ThE bAr/>"
Node: dictstackunderflow

		dictstackunderflow	    too many ends
</FoO ThE bAr/>
dbadd postscript "postscriptwords:execstackoverflow" <<"</FoO ThE bAr/>"
Node: execstackoverflow

		execstackoverflow	    exec nesting too deep
</FoO ThE bAr/>
dbadd postscript "postscriptwords:dictstackoverflow" <<"</FoO ThE bAr/>"
Node: dictstackoverflow

		dictstackoverflow	    too many begins
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentlinewidth" <<"</FoO ThE bAr/>"
Node: currentlinewidth

--		currentlinewidth  num	    return current line width
</FoO ThE bAr/>
dbadd postscript "postscriptwords:StandardEncoding" <<"</FoO ThE bAr/>"
Node: StandardEncoding

--		StandardEncoding  array	    standard font encoding vector
</FoO ThE bAr/>
dbadd postscript "postscriptwords:undefinedresult" <<"</FoO ThE bAr/>"
Node: undefinedresult

		undefinedresult		over/underflow or meaningless result
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentrgbcolor" <<"</FoO ThE bAr/>"
Node: currentrgbcolor

--	currentrgbcolor  red green blue  return current color red, green, blue
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currenthsbcolor" <<"</FoO ThE bAr/>"
Node: currenthsbcolor

--	currenthsbcolor  hue sat brt	return current color hue, saturation
						    brightness
</FoO ThE bAr/>
dbadd postscript "postscriptwords:stackunderflow" <<"</FoO ThE bAr/>"
Node: stackunderflow

		stackunderflow		    operand stack underflow
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setcachedevice" <<"</FoO ThE bAr/>"
Node: setcachedevice

wx wy ||x ||y urx ury	setcachedevice  --  declare cached character metrics
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentlinecap" <<"</FoO ThE bAr/>"
Node: currentlinecap

--		currentlinecap  int	    return current line cap
</FoO ThE bAr/>
dbadd postscript "postscriptwords:countexecstack" <<"</FoO ThE bAr/>"
Node: countexecstack

--		countexecstack  int	    count elements on execstack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:bytesavailable" <<"</FoO ThE bAr/>"
Node: bytesavailable

file		bytesavailable  int	    number of bytes available to read
</FoO ThE bAr/>
dbadd postscript "postscriptwords:FontDictionary" <<"</FoO ThE bAr/>"
Node: FontDictionary

--		FontDictionary  dict	    dictionary of fonts
</FoO ThE bAr/>
dbadd postscript "postscriptwords:stackoverflow" <<"</FoO ThE bAr/>"
Node: stackoverflow

		stackoverflow		    operand stack overflow
</FoO ThE bAr/>
dbadd postscript "postscriptwords:invalidaccess" <<"</FoO ThE bAr/>"
Node: invalidaccess

		invalidaccess	    attempt to violate access attribute
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setlinewidth" <<"</FoO ThE bAr/>"
Node: setlinewidth

num		setlinewidth  --	    set line width
</FoO ThE bAr/>
dbadd postscript "postscriptwords:initgraphics" <<"</FoO ThE bAr/>"
Node: initgraphics

--		initgraphics  --	    reset graphics state parameters
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentpoint" <<"</FoO ThE bAr/>"
Node: currentpoint

--		currentpoint x y	    return current point coordinate
</FoO ThE bAr/>
dbadd postscript "postscriptwords:writestring" <<"</FoO ThE bAr/>"
Node: writestring

file string	writestring  --		    write characters of string to file
</FoO ThE bAr/>
dbadd postscript "postscriptwords:syntaxerror" <<"</FoO ThE bAr/>"
Node: syntaxerror

	syntaxerror		    syntax error in PostScript program text
</FoO ThE bAr/>
dbadd postscript "postscriptwords:settransfer" <<"</FoO ThE bAr/>"
Node: settransfer

proc		settransfer  --		    set gray transfer function
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setrgbcolor" <<"</FoO ThE bAr/>"
Node: setrgbcolor

red green blue	setrgbcolor  --		    set color given red, green, blue
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setlinejoin" <<"</FoO ThE bAr/>"
Node: setlinejoin

int		setlinejoin  --		    set shape of corners for stroke
					    (0=miter, 1=round, 2=bevel)
</FoO ThE bAr/>
dbadd postscript "postscriptwords:sethsbcolor" <<"</FoO ThE bAr/>"
Node: sethsbcolor

hue sat brt	sethsbcolor --	   set color given hue, saturation, brightness
</FoO ThE bAr/>
dbadd postscript "postscriptwords:renderbands" <<"</FoO ThE bAr/>"
Node: renderbands

proc		renderbands	    enumerate bands for output to device
</FoO ThE bAr/>
dbadd postscript "postscriptwords:invalidfont" <<"</FoO ThE bAr/>"
Node: invalidfont

		invalidfont		    invalid font name or dict
</FoO ThE bAr/>
dbadd postscript "postscriptwords:identmatrix" <<"</FoO ThE bAr/>"
Node: identmatrix

matrix		identmatrix  matrix    fill matrix with identity transform
</FoO ThE bAr/>
dbadd postscript "postscriptwords:handleerror" <<"</FoO ThE bAr/>"
Node: handleerror

		handleerror		    called to report error information
</FoO ThE bAr/>
dbadd postscript "postscriptwords:getinterval" <<"</FoO ThE bAr/>"
Node: getinterval

str index count	    getinterval  substring	substring of str starting
						at index for count elements
array index count   getinterval  subarray	subarray of array starting
						at index for count elements
</FoO ThE bAr/>
dbadd postscript "postscriptwords:flattenpath" <<"</FoO ThE bAr/>"
Node: flattenpath

--	flattenpath  --		convert curves to sequence of straight lines
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentfont" <<"</FoO ThE bAr/>"
Node: currentfont

--	currentfont  font	    return current font dictionary
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentfile" <<"</FoO ThE bAr/>"
Node: currentfile

--	currentfile  file	    return file currently being executed
</FoO ThE bAr/>
dbadd postscript "postscriptwords:counttomark" <<"</FoO ThE bAr/>"
Node: counttomark

 mark obj[1]..obj[n]	 counttomark  mark obj[1]..obj[n] n
					    count elements down to mark
</FoO ThE bAr/>
dbadd postscript "postscriptwords:cleartomark" <<"</FoO ThE bAr/>"
Node: cleartomark

 mark obj[1]..obj[n]	 cleartomark  --	    discard elements down
						    through mark
</FoO ThE bAr/>
dbadd postscript "postscriptwords:cachestatus" <<"</FoO ThE bAr/>"
Node: cachestatus

--  cachestatus  bsize bmax msixe mmax csize cmax blimit
					    return cache status and parameters
</FoO ThE bAr/>
dbadd postscript "postscriptwords:pathforall" <<"</FoO ThE bAr/>"
Node: pathforall

move line curve close	pathforall  --		    enumerate current path
</FoO ThE bAr/>
dbadd postscript "postscriptwords:limitcheck" <<"</FoO ThE bAr/>"
Node: limitcheck

		limitcheck		    implementation limit exceeded
</FoO ThE bAr/>
dbadd postscript "postscriptwords:banddevice" <<"</FoO ThE bAr/>"
Node: banddevice

matrix width height proc    banddevice  --	    install band buffer device
</FoO ThE bAr/>
dbadd postscript "postscriptwords:awidthshow" <<"</FoO ThE bAr/>"
Node: awidthshow

cx cy char ax ay string	awidthshow  -- combined effects of ashow and widthshow
</FoO ThE bAr/>
dbadd postscript "postscriptwords:typecheck" <<"</FoO ThE bAr/>"
Node: typecheck

		typecheck		    operand of wrong type
</FoO ThE bAr/>
dbadd postscript "postscriptwords:translate" <<"</FoO ThE bAr/>"
Node: translate

tx ty		translate  --		    translate user space by (tx, ty)
tx ty matrix	translate  matrix	    define translation by (tx, ty)
</FoO ThE bAr/>
dbadd postscript "postscriptwords:transform" <<"</FoO ThE bAr/>"
Node: transform

x y			transform  x' y'	    transform (x, y) by CTM
x y matrix		transform  x' y'	    transform (x, y) by matrix
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setmatrix" <<"</FoO ThE bAr/>"
Node: setmatrix

matrix			setmatrix  --		    replace CTM by matrix
</FoO ThE bAr/>
dbadd postscript "postscriptwords:resetfile" <<"</FoO ThE bAr/>"
Node: resetfile

file		resetfile  --		    discard buffered characters
</FoO ThE bAr/>
dbadd postscript "postscriptwords:interrupt" <<"</FoO ThE bAr/>"
Node: interrupt

		interrupt		    external interrupt request
</FoO ThE bAr/>
dbadd postscript "postscriptwords:imagemask" <<"</FoO ThE bAr/>"
Node: imagemask

width height invert matrix proc	imagemask  --    render mask onto current page
</FoO ThE bAr/>
dbadd postscript "postscriptwords:errordict" <<"</FoO ThE bAr/>"
Node: errordict

 --			 errordict  dict	    push errordict onto stack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:dictstack" <<"</FoO ThE bAr/>"
Node: dictstack

 array			 dictstack  subarray	    copy dictstack into array
</FoO ThE bAr/>
dbadd postscript "postscriptwords:closefile" <<"</FoO ThE bAr/>"
Node: closefile

file			closefile  --		    close file
</FoO ThE bAr/>
dbadd postscript "postscriptwords:vmstatus" <<"</FoO ThE bAr/>"
Node: vmstatus

--			vmstatus  level used max    report VM status
</FoO ThE bAr/>
dbadd postscript "postscriptwords:usertime" <<"</FoO ThE bAr/>"
Node: usertime

--		usertime int		    return time in milliseconds
</FoO ThE bAr/>
dbadd postscript "postscriptwords:truncate" <<"</FoO ThE bAr/>"
Node: truncate

 num[1]			 truncate  num[2]	    remove fractional part
						    of num[1]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:readline" <<"</FoO ThE bAr/>"
Node: readline

file string	readline  substring bool    read line from file into string
</FoO ThE bAr/>
dbadd postscript "postscriptwords:rcurveto" <<"</FoO ThE bAr/>"
Node: rcurveto

dx1 dy1 dx2 dy2 dx3 dy3	rcurveto  --		    relative curveto
</FoO ThE bAr/>
dbadd postscript "postscriptwords:makefont" <<"</FoO ThE bAr/>"
Node: makefont

font matrix	makefont  font'	  
				transform font by matrix to produce new font'
</FoO ThE bAr/>
dbadd postscript "postscriptwords:findfont" <<"</FoO ThE bAr/>"
Node: findfont

key		findfont  font		    return font dict identified by key
</FoO ThE bAr/>
dbadd postscript "postscriptwords:clippath" <<"</FoO ThE bAr/>"
Node: clippath

--		clippath  --		    set current path to clipping path
</FoO ThE bAr/>
dbadd postscript "postscriptwords:version" <<"</FoO ThE bAr/>"
Node: version

--			version  string		    interpreter version
</FoO ThE bAr/>
dbadd postscript "postscriptwords:stopped" <<"</FoO ThE bAr/>"
Node: stopped

 any			 stopped  bool		    establish context for
						    catching stop
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setfont" <<"</FoO ThE bAr/>"
Node: setfont

font			setfont  --		    set font dictionary
</FoO ThE bAr/>
dbadd postscript "postscriptwords:restore" <<"</FoO ThE bAr/>"
Node: restore

save			restore  --		    restore VM snapshot
</FoO ThE bAr/>
dbadd postscript "postscriptwords:xcheck" <<"</FoO ThE bAr/>"
Node: xcheck

any			xcheck bool		    text executable attribute
</FoO ThE bAr/>
dbadd postscript "postscriptwords:wcheck" <<"</FoO ThE bAr/>"
Node: wcheck

array|dict|file|string	wcheck bool		    test write access
</FoO ThE bAr/>
dbadd postscript "postscriptwords:search" <<"</FoO ThE bAr/>"
Node: search

 str seek		 search  post match pre true
			 	    or str false    search for seek in str
</FoO ThE bAr/>
dbadd postscript "postscriptwords:repeat" <<"</FoO ThE bAr/>"
Node: repeat

 int proc		 repeat  --		    execute proc int times
</FoO ThE bAr/>
dbadd postscript "postscriptwords:rcheck" <<"</FoO ThE bAr/>"
Node: rcheck

array|dict|file|string	rcheck  bool		    test read access
</FoO ThE bAr/>
dbadd postscript "postscriptwords:prompt" <<"</FoO ThE bAr/>"
Node: prompt

--	prompt  --		    executed when ready for interactive input
</FoO ThE bAr/>
dbadd postscript "postscriptwords:moveto" <<"</FoO ThE bAr/>"
Node: moveto

x y		moveto  --		    set current point to (x, y)
</FoO ThE bAr/>
dbadd postscript "postscriptwords:lineto" <<"</FoO ThE bAr/>"
Node: lineto

x y		lineto  --		    append straight line to (x, y)
</FoO ThE bAr/>
dbadd postscript "postscriptwords:length" <<"</FoO ThE bAr/>"
Node: length

 array		 length  int		    number of elements in array
 string		 length	 int		    count of elements in string
 dict		 length  int		    number of key-value pairs in dict
</FoO ThE bAr/>
dbadd postscript "postscriptwords:eofill" <<"</FoO ThE bAr/>"
Node: eofill

--			eofill  --		    fill using even-odd rule
</FoO ThE bAr/>
dbadd postscript "postscriptwords:concat" <<"</FoO ThE bAr/>"
Node: concat

matrix		concat --		    replace CTM by (matrix X CTM)
</FoO ThE bAr/>
dbadd postscript "postscriptwords:write" <<"</FoO ThE bAr/>"
Node: write

file int	write  --		    write one character to file
</FoO ThE bAr/>
dbadd postscript "postscriptwords:where" <<"</FoO ThE bAr/>"
Node: where

 key			 where  dict true	    find dict in which key
			     or false		    is defined
</FoO ThE bAr/>
dbadd postscript "postscriptwords:token" <<"</FoO ThE bAr/>"
Node: token

file			token  token true or false  read token from file
</FoO ThE bAr/>
dbadd postscript "postscriptwords:scale" <<"</FoO ThE bAr/>"
Node: scale

sx sy		scale  --		    scale user space by sx and sy
sx sy matrix	scale  matrix		    define scaling by sx and sy
</FoO ThE bAr/>
dbadd postscript "postscriptwords:rrand" <<"</FoO ThE bAr/>"
Node: rrand

 --			 rrand  int		    return random number seed
</FoO ThE bAr/>
dbadd postscript "postscriptwords:image" <<"</FoO ThE bAr/>"
Node: image

width height bits/sample matrix proc	image   --
				render sampled image onto current page
</FoO ThE bAr/>
dbadd postscript "postscriptwords:gsave" <<"</FoO ThE bAr/>"
Node: gsave

--			gsave  --		    save graphics state
</FoO ThE bAr/>
dbadd postscript "postscriptwords:flush" <<"</FoO ThE bAr/>"
Node: flush

--	flush  --		    send buffered data to standard output file
</FoO ThE bAr/>
dbadd postscript "postscriptwords:cvlit" <<"</FoO ThE bAr/>"
Node: cvlit

any			cvlit any		    make object be literal
</FoO ThE bAr/>
dbadd postscript "postscriptwords:clear" <<"</FoO ThE bAr/>"
Node: clear

 |- any[1]..any[n]	 clear  |-		    discard all elements
</FoO ThE bAr/>
dbadd postscript "postscriptwords:array" <<"</FoO ThE bAr/>"
Node: array

 int			 array  array		    create array of length int
</FoO ThE bAr/>
dbadd postscript "postscriptwords:type" <<"</FoO ThE bAr/>"
Node: type

any			type  name	            return name identifying 
						    any's type
</FoO ThE bAr/>
dbadd postscript "postscriptwords:true" <<"</FoO ThE bAr/>"
Node: true

 --			 true  true		    push boolean value true
</FoO ThE bAr/>
dbadd postscript "postscriptwords:stop" <<"</FoO ThE bAr/>"
Node: stop

 --			 stop  --		    terminate stopped context
</FoO ThE bAr/>
dbadd postscript "postscriptwords:sqrt" <<"</FoO ThE bAr/>"
Node: sqrt

 num			 sqrt  real		    square root of num
</FoO ThE bAr/>
dbadd postscript "postscriptwords:save" <<"</FoO ThE bAr/>"
Node: save

--			save  save		    create VM snapshot
</FoO ThE bAr/>
dbadd postscript "postscriptwords:roll" <<"</FoO ThE bAr/>"
Node: roll

 a[n-1]..a[0] n j	 roll  a[(j-1) mod n]..a[0] a[n-1]..a[j mod n]
						    roll n elements up j times
</FoO ThE bAr/>
dbadd postscript "postscriptwords:rand" <<"</FoO ThE bAr/>"
Node: rand

 --			 rand  int		    generate pseudo-random int
</FoO ThE bAr/>
dbadd postscript "postscriptwords:quit" <<"</FoO ThE bAr/>"
Node: quit

 --			 quit  --		    terminate interpreter
</FoO ThE bAr/>
dbadd postscript "postscriptwords:null" <<"</FoO ThE bAr/>"
Node: null

--			null  null		    push null on operand stack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:loop" <<"</FoO ThE bAr/>"
Node: loop

 proc			 loop  --		    execute proc an indefinite
						    number of times
</FoO ThE bAr/>
dbadd postscript "postscriptwords:load" <<"</FoO ThE bAr/>"
Node: load

 key		 load  value		    search dict stack for key
					    and return associated value
</FoO ThE bAr/>
dbadd postscript "postscriptwords:idiv" <<"</FoO ThE bAr/>"
Node: idiv

 int[1] int[2]		 idiv  quotient		    integer divide
</FoO ThE bAr/>
dbadd postscript "postscriptwords:fill" <<"</FoO ThE bAr/>"
Node: fill

--	fill  --		    fill current path with current color
</FoO ThE bAr/>
dbadd postscript "postscriptwords:exit" <<"</FoO ThE bAr/>"
Node: exit

 --			 exit  --		    exit innermost active loop
</FoO ThE bAr/>
dbadd postscript "postscriptwords:echo" <<"</FoO ThE bAr/>"
Node: echo

bool			echo --			    turn on/off echoing
</FoO ThE bAr/>
dbadd postscript "postscriptwords:clip" <<"</FoO ThE bAr/>"
Node: clip

--		clip  --		    establish new clipping path
</FoO ThE bAr/>
dbadd postscript "postscriptwords:bind" <<"</FoO ThE bAr/>"
Node: bind

proc		bind  proc		replace operator names in proc by
					operators
</FoO ThE bAr/>
dbadd postscript "postscriptwords:arcn" <<"</FoO ThE bAr/>"
Node: arcn

x y r ang1 ang2		arcn  --		    append clockwise arc
</FoO ThE bAr/>
dbadd postscript "postscriptwords:xor" <<"</FoO ThE bAr/>"
Node: xor

 bool|int[1] bool|int[2] xor  bool|int[3]	    logical | bitwise xor
</FoO ThE bAr/>
dbadd postscript "postscriptwords:sub" <<"</FoO ThE bAr/>"
Node: sub

 num[1] num[2]		 sub  difference	    num[1] minus num[2]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:put" <<"</FoO ThE bAr/>"
Node: put

 array index any	 put  --	put any into array at index
 str index int		 put  --	put int into str at index
 dict key value		 put  --	associate key with value in dict
</FoO ThE bAr/>
dbadd postscript "postscriptwords:pop" <<"</FoO ThE bAr/>"
Node: pop

 any			 pop  --		    discard top element
</FoO ThE bAr/>
dbadd postscript "postscriptwords:not" <<"</FoO ThE bAr/>"
Node: not

 bool|int[1]		 not  bool|int[2]	    logical | bitwise not
</FoO ThE bAr/>
dbadd postscript "postscriptwords:mul" <<"</FoO ThE bAr/>"
Node: mul

 num[1] num[2]		 mul  product		    num[1] times num[2]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:mod" <<"</FoO ThE bAr/>"
Node: mod

 int[1] int[2]		 mod  remainder		    int[1] mod int[2]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:log" <<"</FoO ThE bAr/>"
Node: log

 num			 log  real		    logarithm (base 10)
</FoO ThE bAr/>
dbadd postscript "postscriptwords:get" <<"</FoO ThE bAr/>"
Node: get

 string index		 get  int		    get string element indexed
						    by index
 array index		 get  any		    get array element indexed
						    by index
 dict key		 get  any		    get value associated with
						    key in dict
</FoO ThE bAr/>
dbadd postscript "postscriptwords:exp" <<"</FoO ThE bAr/>"
Node: exp

 base exponent		 exp  real		    raise base to exponent
</FoO ThE bAr/>
dbadd postscript "postscriptwords:end" <<"</FoO ThE bAr/>"
Node: end

 --			 end --			    pop dict stack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:dup" <<"</FoO ThE bAr/>"
Node: dup

 any			 dup  any any		    duplicate top element
</FoO ThE bAr/>
dbadd postscript "postscriptwords:cvx" <<"</FoO ThE bAr/>"
Node: cvx

any			cvx any			    make object be executable
</FoO ThE bAr/>
dbadd postscript "postscriptwords:cvr" <<"</FoO ThE bAr/>"
Node: cvr

num|string		cvr  real		    convert to real
</FoO ThE bAr/>
dbadd postscript "postscriptwords:cvn" <<"</FoO ThE bAr/>"
Node: cvn

string			cvn  name		    convert to name
</FoO ThE bAr/>
dbadd postscript "postscriptwords:cos" <<"</FoO ThE bAr/>"
Node: cos

 angle			 cos  real		    cosine of angle (degrees)
</FoO ThE bAr/>
dbadd postscript "postscriptwords:abs" <<"</FoO ThE bAr/>"
Node: abs

 num[1]			 abs  num[2]		    absolute value of num[1]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:or" <<"</FoO ThE bAr/>"
Node: or

 bool|int[1] bool|int[2] or  bool|int[3]	    logical | bitwise or
</FoO ThE bAr/>
dbadd postscript "postscriptwords:lt" <<"</FoO ThE bAr/>"
Node: lt

 num|str[1] num|str[2]	 lt  bool		    test less than
</FoO ThE bAr/>
dbadd postscript "postscriptwords:ln" <<"</FoO ThE bAr/>"
Node: ln

 num			 ln  real		    natural logarithm (base e)
</FoO ThE bAr/>
dbadd postscript "postscriptwords:le" <<"</FoO ThE bAr/>"
Node: le

 num|str[1] num|str[2]	 le  bool		    test less than or equal
</FoO ThE bAr/>
dbadd postscript "postscriptwords:gt" <<"</FoO ThE bAr/>"
Node: gt

 num|str[1] num|str[2]	 gt  bool		    test greater than
</FoO ThE bAr/>
dbadd postscript "postscriptwords:==" <<"</FoO ThE bAr/>"
Node: ==

any		==  --			write syntactic representation
					of any to standard output file
</FoO ThE bAr/>
dbadd postscript "postscriptwords:[" <<"</FoO ThE bAr/>"
Node: [

 --			 [  mark		    start array construction
</FoO ThE bAr/>
dbadd postscript "postscriptwords:undefinedfilename" <<"</FoO ThE bAr/>"
Node: undefinedfilename

			undefinedfilename	    file not found
</FoO ThE bAr/>
dbadd postscript "postscriptwords:invalidfileaccess" <<"</FoO ThE bAr/>"
Node: invalidfileaccess

		invalidfileaccess	    unacceptable access string
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currenttransfer" <<"</FoO ThE bAr/>"
Node: currenttransfer

--		currenttransfer  proc	    return current transfer function
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentlinejoin" <<"</FoO ThE bAr/>"
Node: currentlinejoin

--		currentlinejoin  int	    return current line join
</FoO ThE bAr/>
dbadd postscript "postscriptwords:writehexstring" <<"</FoO ThE bAr/>"
Node: writehexstring

file string	writehexstring --	    write string to file as hex
</FoO ThE bAr/>
dbadd postscript "postscriptwords:nocurrentpoint" <<"</FoO ThE bAr/>"
Node: nocurrentpoint

		nocurrentpoint		    currentpoint is undefined

This error is raised whenever an operation is attempted that requires
that a current point be defined, but when none has in fact been defined.
This commonly happens after fill or stroke has consumed the current path,
but the program tries to continue defining a path anyway.
</FoO ThE bAr/>
dbadd postscript "postscriptwords:invalidrestore" <<"</FoO ThE bAr/>"
Node: invalidrestore

		invalidrestore		    improper restore
</FoO ThE bAr/>
dbadd postscript "postscriptwords:countdictstack" <<"</FoO ThE bAr/>"
Node: countdictstack

 --		 countdictstack  int	    count elements onto stack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:unmatchedmark" <<"</FoO ThE bAr/>"
Node: unmatchedmark

		unmatchedmark		    expected mark not on stack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setmiterlimit" <<"</FoO ThE bAr/>"
Node: setmiterlimit

num		setmiterlimit  num	    return current miter limit
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setcachelimit" <<"</FoO ThE bAr/>"
Node: setcachelimit

num		setcachelimit  --	    set max bytes in cached character
</FoO ThE bAr/>
dbadd postscript "postscriptwords:readhexstring" <<"</FoO ThE bAr/>"
Node: readhexstring

file string	readhexstring  substring bool	read hex from file into string
</FoO ThE bAr/>
dbadd postscript "postscriptwords:defaultmatrix" <<"</FoO ThE bAr/>"
Node: defaultmatrix

matrix	  defaultmatrix  matrix	    fill matrix with device default matrix
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentscreen" <<"</FoO ThE bAr/>"
Node: currentscreen

--		currentscreen  freq angle proc	return current halftone screen
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentmatrix" <<"</FoO ThE bAr/>"
Node: currentmatrix

matrix			currentmatrix  matrix	    fill matrix with CTM
</FoO ThE bAr/>
dbadd postscript "postscriptwords:unregistered" <<"</FoO ThE bAr/>"
Node: unregistered

			unregistered		    internal error
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setcharwidth" <<"</FoO ThE bAr/>"
Node: setcharwidth

wx wy		setcharwidth  --	    declare uncached character metrics
</FoO ThE bAr/>
dbadd postscript "postscriptwords:invertmatrix" <<"</FoO ThE bAr/>"
Node: invertmatrix

matrix1 matrix2	   invertmatrix  matrix2  fill matrix2 with inverse of matrix1
</FoO ThE bAr/>
dbadd postscript "postscriptwords:concatmatrix" <<"</FoO ThE bAr/>"
Node: concatmatrix

matrix1, matrix2, matrix3   concatmatrix  matrix3
					fill matrix3 with matrix1 X matrix2
</FoO ThE bAr/>
dbadd postscript "postscriptwords:anchorsearch" <<"</FoO ThE bAr/>"
Node: anchorsearch

 str seek		 anchorsearch  post match true
			 	    or str false    determine if seek is
						    initial substring of str
</FoO ThE bAr/>
dbadd postscript "postscriptwords:stringwidth" <<"</FoO ThE bAr/>"
Node: stringwidth

string			stringwidth wx wy    width of string in current font
</FoO ThE bAr/>
dbadd postscript "postscriptwords:reversepath" <<"</FoO ThE bAr/>"
Node: reversepath

--			reversepath  --	    reverse direction of current path
</FoO ThE bAr/>
dbadd postscript "postscriptwords:putinterval" <<"</FoO ThE bAr/>"
Node: putinterval

 s[1] index s[2]	 putinterval  --	    replace substring of s[1]
						    starting at index by s[2]
 a[1] index a[2]	 putinterval		    replace subarray of a[1]
						    starting at index by a[2]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:invalidexit" <<"</FoO ThE bAr/>"
Node: invalidexit

		invalidexit		    exit not in loop
</FoO ThE bAr/>
dbadd postscript "postscriptwords:idtransform" <<"</FoO ThE bAr/>"
Node: idtransform

dx' dy'		idtransform  dx dy	    inverse transform distance
					    (dx', dy') by CTM
dx' dy' matrix	idtransform  dx dy	    inverse transform distance 
					    (dx', dy') by matrix
</FoO ThE bAr/>
dbadd postscript "postscriptwords:framedevice" <<"</FoO ThE bAr/>"
Node: framedevice

matrix width height proc    framedevice  --	install frame buffer device
</FoO ThE bAr/>
dbadd postscript "postscriptwords:executeonly" <<"</FoO ThE bAr/>"
Node: executeonly

array|file|string	executeonly array|file|string	reduce access to
							execute only
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentgray" <<"</FoO ThE bAr/>"
Node: currentgray

--		currentgray  num	    return current gray
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentflat" <<"</FoO ThE bAr/>"
Node: currentflat

--		currentflat  num	    return current flatness
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentdict" <<"</FoO ThE bAr/>"
Node: currentdict

 --		 currentdict  dict	    push currentdict onto stack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:currentdash" <<"</FoO ThE bAr/>"
Node: currentdash

--		currentdash  array offset   return current dash pattern
</FoO ThE bAr/>
dbadd postscript "postscriptwords:systemdict" <<"</FoO ThE bAr/>"
Node: systemdict

--		 systemdict  dict	    push systemdict onto stack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:strokepath" <<"</FoO ThE bAr/>"
Node: strokepath

--		strokepath  --		    compute outline of stroked path
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setlinecap" <<"</FoO ThE bAr/>"
Node: setlinecap

int		setlinecap  --		    set shape of line ends for stroke
					    (0=butt, 1=round, 2=square)
</FoO ThE bAr/>
dbadd postscript "postscriptwords:readstring" <<"</FoO ThE bAr/>"
Node: readstring

file string		readstring  substring bool  read string from file
</FoO ThE bAr/>
dbadd postscript "postscriptwords:rangecheck" <<"</FoO ThE bAr/>"
Node: rangecheck

			rangecheck		    operand out of bounds
</FoO ThE bAr/>
dbadd postscript "postscriptwords:nulldevice" <<"</FoO ThE bAr/>"
Node: nulldevice

--			nulldevice		    install no-output device
</FoO ThE bAr/>
dbadd postscript "postscriptwords:itransform" <<"</FoO ThE bAr/>"
Node: itransform

x' y'		itransform  x y	    inverse transform (x', y') by CTM
x' y' matrix	itransform  x y	    inverse transform (x', y') by matrix
</FoO ThE bAr/>
dbadd postscript "postscriptwords:initmatrix" <<"</FoO ThE bAr/>"
Node: initmatrix

--			initmatrix  --		    set CTM to device default
</FoO ThE bAr/>
dbadd postscript "postscriptwords:dtransform" <<"</FoO ThE bAr/>"
Node: dtransform

dx dy		dtransform  dx' dy'    transform distance (dx, dy) by CTM
dx dy matrix	dtransform  dx' dy'    transform distance (dx, dy) by matrix
</FoO ThE bAr/>
dbadd postscript "postscriptwords:definefont" <<"</FoO ThE bAr/>"
Node: definefont

key font	definefont  font	    register font as a font dictionary
</FoO ThE bAr/>
dbadd postscript "postscriptwords:widthshow" <<"</FoO ThE bAr/>"
Node: widthshow

cx cy char string	widthshow  --	    add (cx, cy) to width of char
					    while showing string
</FoO ThE bAr/>
dbadd postscript "postscriptwords:undefined" <<"</FoO ThE bAr/>"
Node: undefined

		undefined		    name not known
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setscreen" <<"</FoO ThE bAr/>"
Node: setscreen

freq angle proc		setscreen  --		    set halftone screen
</FoO ThE bAr/>
dbadd postscript "postscriptwords:scalefont" <<"</FoO ThE bAr/>"
Node: scalefont

font scale	scalefont  font'    scale font by scale to produce new font'
</FoO ThE bAr/>
dbadd postscript "postscriptwords:maxlength" <<"</FoO ThE bAr/>"
Node: maxlength

 dict			 maxlength  int		    capacity of dict
</FoO ThE bAr/>
dbadd postscript "postscriptwords:flushfile" <<"</FoO ThE bAr/>"
Node: flushfile

file			flushfile  --	    send buffered data or read to EOF
</FoO ThE bAr/>
dbadd postscript "postscriptwords:execstack" <<"</FoO ThE bAr/>"
Node: execstack

 array			 execstack  subarray	    copy exec stack into array
</FoO ThE bAr/>
dbadd postscript "postscriptwords:erasepage" <<"</FoO ThE bAr/>"
Node: erasepage

--		erasepage  --		    paint current page white
</FoO ThE bAr/>
dbadd postscript "postscriptwords:closepath" <<"</FoO ThE bAr/>"
Node: closepath

--		closepath  --	    connect subpath back to its starting point
</FoO ThE bAr/>
dbadd postscript "postscriptwords:userdict" <<"</FoO ThE bAr/>"
Node: userdict

--		 userdict  dict		    push userdict onto stack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:showpage" <<"</FoO ThE bAr/>"
Node: showpage

--		showpage  --		   output and reset current page
</FoO ThE bAr/>
dbadd postscript "postscriptwords:readonly" <<"</FoO ThE bAr/>"
Node: readonly

array|dict|file|string	readonly  array|dict|file|string  
						reduce access to read only
</FoO ThE bAr/>
dbadd postscript "postscriptwords:pathbbox" <<"</FoO ThE bAr/>"
Node: pathbbox

--			pathbbox ||x ||y urx ury    
					return bounding box of current path
</FoO ThE bAr/>
dbadd postscript "postscriptwords:noaccess" <<"</FoO ThE bAr/>"
Node: noaccess

array|dict|file|string	noaccess array|dict|file|string  disallow any access
</FoO ThE bAr/>
dbadd postscript "postscriptwords:initclip" <<"</FoO ThE bAr/>"
Node: initclip

--			initclip  --	    set clip path to device default
</FoO ThE bAr/>
dbadd postscript "postscriptwords:grestore" <<"</FoO ThE bAr/>"
Node: grestore

--			grestore  --	    restore to bottomost graphics state
</FoO ThE bAr/>
dbadd postscript "postscriptwords:dictfull" <<"</FoO ThE bAr/>"
Node: dictfull

		dictfull		    no more room in dictionary
</FoO ThE bAr/>
dbadd postscript "postscriptwords:copypage" <<"</FoO ThE bAr/>"
Node: copypage

--			copypage  --		    output current page
</FoO ThE bAr/>
dbadd postscript "postscriptwords:charpath" <<"</FoO ThE bAr/>"
Node: charpath

string bool		charpath  --		    append character outline
						    to current path
</FoO ThE bAr/>
dbadd postscript "postscriptwords:bitshift" <<"</FoO ThE bAr/>"
Node: bitshift

 int[1] shift		 bitshift  int[2]	    bitwise shift of int[1]
						    (positive is left)
</FoO ThE bAr/>
dbadd postscript "postscriptwords:timeout" <<"</FoO ThE bAr/>"
Node: timeout

			timeout			    time limit exceeded
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setgray" <<"</FoO ThE bAr/>"
Node: setgray

num			setgray  --		set color to gray value 
						from 0(black) to 1(white)
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setflat" <<"</FoO ThE bAr/>"
Node: setflat

num			setflat  --		set flatness to tolerance
</FoO ThE bAr/>
dbadd postscript "postscriptwords:setdash" <<"</FoO ThE bAr/>"
Node: setdash

array offset		setdash  --		set dash pattern for stroking
</FoO ThE bAr/>
dbadd postscript "postscriptwords:rmoveto" <<"</FoO ThE bAr/>"
Node: rmoveto

dx dy			rmoveto  --		    relative moveto
</FoO ThE bAr/>
dbadd postscript "postscriptwords:rlineto" <<"</FoO ThE bAr/>"
Node: rlineto

dx dy			rlineto  --		    relative lineto
</FoO ThE bAr/>
dbadd postscript "postscriptwords:newpath" <<"</FoO ThE bAr/>"
Node: newpath

--			newpath  --	initialize current path to be empty
</FoO ThE bAr/>
dbadd postscript "postscriptwords:ioerror" <<"</FoO ThE bAr/>"
Node: ioerror

		ioerror			    input/output error occured
</FoO ThE bAr/>
dbadd postscript "postscriptwords:curveto" <<"</FoO ThE bAr/>"
Node: curveto

x1 y1 x2 y2 x3 y3	curveto  --	    append Bezier cubic section
</FoO ThE bAr/>
dbadd postscript "postscriptwords:ceiling" <<"</FoO ThE bAr/>"
Node: ceiling

 num[1]			 ceiling  num[2]	    ceiling of num[1]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:VMerror" <<"</FoO ThE bAr/>"
Node: VMerror

			VMerror			    VM exhausted
</FoO ThE bAr/>
dbadd postscript "postscriptwords:stroke" <<"</FoO ThE bAr/>"
Node: stroke

--			stroke  --		draw line along current path
</FoO ThE bAr/>
dbadd postscript "postscriptwords:string" <<"</FoO ThE bAr/>"
Node: string

 int			 string  string		create string of length int
</FoO ThE bAr/>
dbadd postscript "postscriptwords:status" <<"</FoO ThE bAr/>"
Node: status

file			status  bool		    return status of file
</FoO ThE bAr/>
dbadd postscript "postscriptwords:rotate" <<"</FoO ThE bAr/>"
Node: rotate

angle		rotate  --		    rotate user space by angle degrees
angle matrix	rotate  matrix		    define rotation by angle degrees
</FoO ThE bAr/>
dbadd postscript "postscriptwords:pstack" <<"</FoO ThE bAr/>"
Node: pstack

|-any[1]..any[n]	pstack  |-any[1]..any[n]
					print stack nondestructively using ==
</FoO ThE bAr/>
dbadd postscript "postscriptwords:matrix" <<"</FoO ThE bAr/>"
Node: matrix

--			matrix  matrix		    create identity matrix
</FoO ThE bAr/>
dbadd postscript "postscriptwords:ifelse" <<"</FoO ThE bAr/>"
Node: ifelse

 bool p[1] p[2]		 ifelse  --		execute p[1] if bool is
						true, p[2] if bool is false
</FoO ThE bAr/>
dbadd postscript "postscriptwords:forall" <<"</FoO ThE bAr/>"
Node: forall

 array proc		 forall  --		    execute proc for each
						    element of array
 dict proc		 forall  --		    execute proc for each
						    element of dict
 string proc		 forall  --		    execute proc for each
						    element of string
</FoO ThE bAr/>
dbadd postscript "postscriptwords:eoclip" <<"</FoO ThE bAr/>"
Node: eoclip

--		eoclip  --		    clip using even-odd inside rule
</FoO ThE bAr/>
dbadd postscript "postscriptwords:astore" <<"</FoO ThE bAr/>"
Node: astore

 any[0]..any[n-1] array	 astore  array		    pop elements from stack
						    into array
</FoO ThE bAr/>
dbadd postscript "postscriptwords:store" <<"</FoO ThE bAr/>"
Node: store

 key value		 store  --		    replace topmost definition
						    of key
</FoO ThE bAr/>
dbadd postscript "postscriptwords:start" <<"</FoO ThE bAr/>"
Node: start

--			 start  --		    interpreter startup hook
</FoO ThE bAr/>
dbadd postscript "postscriptwords:stack" <<"</FoO ThE bAr/>"
Node: stack

|-any[1]..any[n]	stack  |-any[1]..any[n]	    
					print stack nondestructively using =
</FoO ThE bAr/>
dbadd postscript "postscriptwords:srand" <<"</FoO ThE bAr/>"
Node: srand

 int			 srand  --		    set random number seed
</FoO ThE bAr/>
dbadd postscript "postscriptwords:round" <<"</FoO ThE bAr/>"
Node: round

 num[1]			 round  num[2]		    round num[1] to nearest
						    integer
</FoO ThE bAr/>
dbadd postscript "postscriptwords:print" <<"</FoO ThE bAr/>"
Node: print

string			print  --		write characters of string
						to standard output
</FoO ThE bAr/>
dbadd postscript "postscriptwords:kshow" <<"</FoO ThE bAr/>"
Node: kshow

proc string		kshow  --		execute proc between
						characters shown from string
</FoO ThE bAr/>
dbadd postscript "postscriptwords:known" <<"</FoO ThE bAr/>"
Node: known

 dict key		 known  bool		test whether key is in dict
</FoO ThE bAr/>
dbadd postscript "postscriptwords:index" <<"</FoO ThE bAr/>"
Node: index

 any[n]..any[0] n	 index any[n]..any[0] any[n]
						duplicate arbitrary element
</FoO ThE bAr/>
dbadd postscript "postscriptwords:floor" <<"</FoO ThE bAr/>"
Node: floor

 num[1]			 floor  num[2]		    ceiling of num[1]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:false" <<"</FoO ThE bAr/>"
Node: false

 --			 false  false		    push boolean value false
</FoO ThE bAr/>
dbadd postscript "postscriptwords:count" <<"</FoO ThE bAr/>"
Node: count

 |- any[1]..any[n]	 count  |- any[1]..any[n]   count elements on stack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:begin" <<"</FoO ThE bAr/>"
Node: begin

 dict			 begin  --		    push dict on dict stack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:ashow" <<"</FoO ThE bAr/>"
Node: ashow

ax ay string		ashow  --		add (ax, ay) to width of each
						char while showing string
</FoO ThE bAr/>
dbadd postscript "postscriptwords:arcto" <<"</FoO ThE bAr/>"
Node: arcto

x1 y1 x2 y2 r		arcto  xt1 yt1 xt2 yt2	    append tangent arc
</FoO ThE bAr/>
dbadd postscript "postscriptwords:aload" <<"</FoO ThE bAr/>"
Node: aload

 array			 aload  a[0]..a[n-1] array  push all elements of array
						    onto stack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:show" <<"</FoO ThE bAr/>"
Node: show

string		show  --		    print characters of string on page
</FoO ThE bAr/>
dbadd postscript "postscriptwords:read" <<"</FoO ThE bAr/>"
Node: read

file		read  int true or false	    read one character from file
</FoO ThE bAr/>
dbadd postscript "postscriptwords:mark" <<"</FoO ThE bAr/>"
Node: mark

 --			 mark  mark		    push mark on stack
</FoO ThE bAr/>
dbadd postscript "postscriptwords:file" <<"</FoO ThE bAr/>"
Node: file

string[1] string[2]	file  file		open file defined by string[1]
						with access string[2]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:exec" <<"</FoO ThE bAr/>"
Node: exec

 any			 exec  --		    execute arbitrary object
</FoO ThE bAr/>
dbadd postscript "postscriptwords:exch" <<"</FoO ThE bAr/>"
Node: exch

 any[1] any[2]		 exch  any[2] any[1]	    exchange top two elements
</FoO ThE bAr/>
dbadd postscript "postscriptwords:dict" <<"</FoO ThE bAr/>"
Node: dict

 int			 dict  dict		    create dictionary with
						    capacity for int elements
</FoO ThE bAr/>
dbadd postscript "postscriptwords:cvrs" <<"</FoO ThE bAr/>"
Node: cvrs

num radix string	cvrs substring		convert to string with radix
</FoO ThE bAr/>
dbadd postscript "postscriptwords:copy" <<"</FoO ThE bAr/>"
Node: copy

 any[1]..any[n] n	 copy  any[1]..any[n] any[1]..any[n]
						    duplicate top n elements
 a[1] a[2]		 copy  subarray[2]	    copy elements of a[1] to
						    initial subarray of a[2]
 s[1] s[2]		 copy  substring[2]	    copy elements of s[1] to
						    initial substring of s[2]
 dict[1] dict[2]	 copy  dict[2]		    copy contents of dict[1]
						    to dict[2]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:atan" <<"</FoO ThE bAr/>"
Node: atan

 num den		 atan  angle		    arctangent of num/den
						    in degrees
</FoO ThE bAr/>
dbadd postscript "postscriptwords:sin" <<"</FoO ThE bAr/>"
Node: sin

 angle			 sin  real		    sine of angle (degrees)
</FoO ThE bAr/>
dbadd postscript "postscriptwords:run" <<"</FoO ThE bAr/>"
Node: run

string		run  --			    execute contents of named file
</FoO ThE bAr/>
dbadd postscript "postscriptwords:neg" <<"</FoO ThE bAr/>"
Node: neg

 num[1]			 neg  num[2]		    negative of num[1]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:for" <<"</FoO ThE bAr/>"
Node: for

 init incr limit proc	 for  --		    execute proc with values
						    from init by incr to limit
</FoO ThE bAr/>
dbadd postscript "postscriptwords:div" <<"</FoO ThE bAr/>"
Node: div

 num[1] num[2]		 div  quotient		    num[1] divided by num[2]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:def" <<"</FoO ThE bAr/>"
Node: def

 key value		 def  --		associate key with value in
						current dict
</FoO ThE bAr/>
dbadd postscript "postscriptwords:cvs" <<"</FoO ThE bAr/>"
Node: cvs

any string		cvs  substring		    convert to string
</FoO ThE bAr/>
dbadd postscript "postscriptwords:cvi" <<"</FoO ThE bAr/>"
Node: cvi

num|string		cvi  int		    convert to integer
</FoO ThE bAr/>
dbadd postscript "postscriptwords:arc" <<"</FoO ThE bAr/>"
Node: arc

x y r ang1 ang2		arc  --			append counterclockwise arc
</FoO ThE bAr/>
dbadd postscript "postscriptwords:and" <<"</FoO ThE bAr/>"
Node: and

 bool|int[1] bool|int[2] and  bool|int[3]	    logical | bitwise and
</FoO ThE bAr/>
dbadd postscript "postscriptwords:add" <<"</FoO ThE bAr/>"
Node: add

 num[1] num[2]		 add  sum		    num[1] plus num[2]
</FoO ThE bAr/>
dbadd postscript "postscriptwords:ne" <<"</FoO ThE bAr/>"
Node: ne

 any[1] any[2]		 ne  bool		    test not equal
</FoO ThE bAr/>
dbadd postscript "postscriptwords:if" <<"</FoO ThE bAr/>"
Node: if

 bool proc		 if  --			    execute proc if bool
						    is true
</FoO ThE bAr/>
dbadd postscript "postscriptwords:ge" <<"</FoO ThE bAr/>"
Node: ge

 num|str[1] num|str[2]	 ge  bool		    test greater than or equal
</FoO ThE bAr/>
dbadd postscript "postscriptwords:eq" <<"</FoO ThE bAr/>"
Node: eq

 any[1] any[2]		 eq  bool		    test equal
</FoO ThE bAr/>
dbadd postscript "postscriptwords:]" <<"</FoO ThE bAr/>"
Node: ]

 mark obj[0]..obj[n-1]	 ]  array		    end array construction
</FoO ThE bAr/>
dbadd postscript "postscriptwords:=" <<"</FoO ThE bAr/>"
Node: =

any			=  --			    write text representation
						    of any to standard output
</FoO ThE bAr/>

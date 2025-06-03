: "tape		makes tapes by invoking TapeMakefile"
#
# To make distribution media on a given machine, modify this file to pass
# the proper values for TapeMakefile parameters.
#
# Sun	    NINEDEV=/dev/rmt0 NINEBLK=20 STRMDEV=/dev/rst0 STRMBLK=126
# Masscomp  NINEDEV=/dev/rflp NINEBLK=20 STRMDEV=/dev/rca4 STRMBLK=20 
# Interpro32 MEDIA=disk WRITEDISK=media/flop.ip32

MEDIA=strm
NINEDEV=/dev/rmt0
NINEBLK=20
STRMDEV=/dev/rst8
STRMBLK=4096
WRITEDISK=media/flop.ip32

make -f TapeMakefile $* MEDIA=$MEDIA WRITEDISK=$WRITEDISK\
	NINEDEV=$NINEDEV NINEBLK=$NINEBLK STRMDEV=$STRMDEV STRMBLK=$STRMBLK

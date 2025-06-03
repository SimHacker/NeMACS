: "sniffcpp.sh	    sense system type from cpp"
#
# usage:    sniffcpp.sh	symbol [symbol] [symbol] [...]
#
# Returns success (status code of 0) if cpp has any of the given symbols
# defined to be nonzero.  This script is intended to be used by the "sniffer"
# scripts (procxxx.sh, machxxx.sh, sysxxx.sh) to determine the system type by
# seeing what special symbols are known to the C preprocessor (/lib/cpp).  For
# instance, on VAXes, cpp has the predefined symbol "vax" defined to be 1.
#
CPP=/lib/cpp

(for SYMBOL
do cat <<EOF
#ifdef $SYMBOL
#   if $SYMBOL
TRUE
#   else
FALSE
#   endif
#else
FALSE
#endif
EOF
done )|
($CPP |grep TRUE >/dev/null)

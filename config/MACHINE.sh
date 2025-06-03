: " MACHINE.sh	configure Emacs to set the machine name in config.h "

# This script accepts one argument, the name of the machine. It sets
# the MACHINE_NAME in config.h

if [ $# != 0 ]
    then MACHINE=$1
    else exit 0			# if no machine name is given, assume that one
				# of the generic scripts did the right thing
fi
echo Machine name is $MACHINE

editor.sh ../src/config.h <<EOF
/ +++ /,/ --- / g;^#define[     ]*MACHINE_NAME; s;".*";"$MACHINE";p
EOF

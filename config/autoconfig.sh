: "autoconfig.sh   configure Emacs automatically on Unix"

# This script tries to configure the Emacs sources to compile properly
# on the machine on which the script is running.
#
# The real work of configuring the system is done by other scripts that exist
# for each system, generic processor, and machine type; all this script does
# is invoke the right ones.  The scripts are named with prefixes as follows:
#
#   mach    specific machine type, such as IRIS, Pyramid, HP9000/500, etc.
#	    Each of these almost always runs exactly one operating system,
#	    usually supplied by the vendor.
#
#   sys	    flavor of Unix, such as sysv or sys42.  These all leave all the
#	    MACH_XXX parameters set to null in config.h.
#
#   proc    generic processor that may be shared by several machines.
#	    Each of these may run one of several different systems; for
#	    instance, Vaxes may run either System V or 4.3bsd.
#
# Each of these scripts tries to examine the environment and tries to decide
# if itself is appropriate.  If not, it returns a non-zero status code.
# Otherwise, it returns successfully with a zero status code.
# Thus, all this config script needs to do is invoke the scripts in the proper
# order until it finds one that thinks it is the one.
#
#   try each of the mach scripts in turn.  If one of them succeeds, exit
#   successfully, assuming that it has done all the configuration.
#
#   If none of the machine-specific files succeeds, then try each of the
#   generic system scripts until one succeeds.  If none of them succeeds,
#   inform the user that they must do the configuration by hand.
#
#   processor scripts until one of them succeeds.  If none of them
#   succeeds, inform the user that they must do the configuration by hand.
#   

cd ../config	    # works when started in either config or src

# First try each of the machine-specific scripts.  If one succeeds, we assume
# that it did everything itself, including invoking the proper sys and proc
# scripts as apropriate, so we can exit.
#
# The following lists are the only things in this entire config script that
# may contain specific file names.  We could just as well have used "mach*"
# instead, but we want to allow scripts to be tried in a certain order.
#
machlist=`echo mach*.sh`
syslist=`echo sys*.sh`
proclist=`echo proc*.sh`

VERBOSE=false	    # COMMENT THIS LINE (!) to enable verbosity

$VERBOSE echo "Examining system type for system-dependent configuration"

for i in $machlist
    do	$VERBOSE prompt.sh "Trying $i... "
	if  sh $i
	    then exit 0
	    else $VERBOSE echo "nope."
	fi
    done

# None of the mach scripts said yes, so we're running on a machine with no
# special support.  Try each of the generic Unix scripts in turn.  If none of
# them succeed, then we don't know how to configure automatically for this
# system.  Otherwise, go ahead and try to identify the processor on which
# we're running.  If that fails, we also can't automatically configure.
#
echo "No special support for this machine, trying generic systems."
for i in $syslist
    do	$VERBOSE prompt.sh "Trying $i... "
	if  sh $i
	    then $VERBOSE echo "$i succeeded"
		# we've got the system, now try for the processor
		for i in $proclist
		    do	$VERBOSE prompt.sh "Trying $i... "
			if  sh $i 
			    then    $VERBOSE echo "$i succeeded"
				    exit 0
			    else $VERBOSE echo "nope."
			fi
		    done
	    else $VERBOSE echo "nope."
	fi
    done

# The automatic configuration failed.  (If it had worked, we would have exited
# this script up above somewhere.)
#
echo "Automatic configuration couldn't tell enough about the system."
echo "You'll have to configure Emacs by hand."
echo "See the Emacs Installation Guide for details."

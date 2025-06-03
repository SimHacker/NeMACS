: " config.sh	    configure Emacs according to parameter settings"

# This script creates a script ( edscript.sh ) that modifies the Emacs 
# sources as necessary to configure it for the current system and then 
# according to the user/site preference settings.  The system-dependent 
# parameters are derived automatically by examining the current system. 
# The user/site preferences are taken from the file Settings, or are 
# given wired defaults if there is no Settings file.  (See settings.sh
# for how the settings are derived.)  The interview.sh script may be used to
# generate a Settings file based on the answers to questions it asks about how
# the user would like Emacs to be configured.
#
# we may be started in the dist. root, or in src or config underneath it
# we want to run in the config directory.
#
if [ -d config ]
    then cd config
    else cd ../config
fi
PATH=.:$PATH ; export PATH

# initialize the editor command file
editor.sh

# Get the default parameter settings into shell variables, and set Settings.
#
. ./settings.sh


# do configuration that depends only on the system, machine, etc.
#
autoconfig.sh

# Now do configuration of user/site preferences, etc.  These may override
# settings done by autoconfig.  Each parameter has a script that makes
# whatever changes are necessary to bring it into effect; each of these scripts
# expects to be called with the parameter's value as an argument.
# A parameter may have one of the following types of values:
#	boolean	    TRUE or FALSE
#	string	    includes numeric values
#
SMALL.sh	$SMALL
SMALLSCREEN.sh	$SMALLSCREEN
GENDRIVER.sh	$GENDRIVER
PSDRIVER.sh	$PSDRIVER
X10DRIVER.sh	$X10DRIVER
X11DRIVER.sh	$X11DRIVER
SUNDRIVER.sh	$SUNDRIVER
IRISDRIVER.sh	$IRISDRIVER
BINDIR.sh	$BINDIR
LIBDIR.sh	$LIBDIR
BINMOVE.sh	$BINMOVE
LIBMOVE.sh	$LIBMOVE
EMACSNAME.sh	$EMACSNAME
OLDNAMES.sh	$OLDNAMES
MANDIR.sh	$MANDIR
INSTALLMACH.sh	$INSTALLMACH

# Now apply all these changes
echo
applyedit.sh

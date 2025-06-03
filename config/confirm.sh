: "confirm.sh	ask the user a question, return TRUE or FALSE "

# first arg is prompt, second is default

prompt.sh "$1 [$2]: "
read response
case $response in
    [YyTt]*)	response=TRUE	;break    ;;
    [NnFf]*)	response=FALSE	;break    ;;
    \?)		response=HELP	;break    ;;
    *)		response=$2	;break    ;;
esac
echo $response

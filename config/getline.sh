: "getline.sh	read a line from the user with default"

# first arg is prompt, second is default

prompt.sh "$1 [$2]: "
read response
if [ "x$response" = x ]
    then response=$2
fi
echo $response

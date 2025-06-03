BEGIN { allow = 1 }
$0 == "\\" { next }
$1 == "FEEGENSKORG" { allow = $2; next }
$1 == "FEEGENSKORG-end" { allow = 1 ; next }
allow == 1 { print }

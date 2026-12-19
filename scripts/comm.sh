#!/bin/bash
UUID=21CE62D2-58E5-48BB-BC4D-B18A40BC29AA; 

if [[ $# -lt 1 ]]
then
	# scan
	blew scan -w $*
elif [[ $# -eq 2 ]]
then 	
	DEVICE=$1
	MSG=$2

#NNN=ESP_F81368; 
	blew  exec "connect -n $DEVICE; write -f utf8 $UUID \"$MSG\"; read -f utf8 $UUID"
else 
	echo "usage $0 [<device> <msg>]"
fi

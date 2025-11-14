#!/bin/sh

CONFIRM_FILE="/tmp/drop-hotspot.confirm"

DIRS=$(ls -d /etc/chilli/*/)
for D in $DIRS; do
    if [ -z "$D" ];then continue; fi
    ls "$D"chilli.conf
    if [ $? -eq 0 ];then
        FOUND=$(grep "tundev" "$D"chilli.conf | wc -l)
        if [ $FOUND -gt 0 ];then
            if [ -f "$CONFIRM_FILE" ];then
                rm -rf "$D"
            else
                echo "No confirmation was found"
            fi
        fi
    fi
done

if [ -f "$CONFIRM_FILE" ];then
    rm -f "$CONFIRM_FILE"
fi

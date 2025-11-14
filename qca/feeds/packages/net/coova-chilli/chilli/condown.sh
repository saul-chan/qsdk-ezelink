#!/bin/sh
if [ -n "$CALLING_STATION_ID" ] ; then
   chilli_query dhcp-release $CALLING_STATION_ID
fi

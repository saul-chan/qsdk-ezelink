<?php

$reduri = "http://www.ezelink.com";

$qs = $_SERVER['QUERY_STRING'];
parse_str($qs, $qsArray);
if (is_array($qsArray)) {
    if (isset($qsArray['ip'])) {
        $ip = $qsArray['ip'];
        $reduri = $qsArray['reduri'];

        shell_exec("chilli_query authorize ip {$ip} sessiontimeout 5 noacct");
    }
}

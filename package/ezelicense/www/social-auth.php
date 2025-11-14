<?php

$reduri = "http://www.ezelink.com";

$qs = $_SERVER['QUERY_STRING'];
parse_str($qs, $qsArray);
if (is_array($qsArray)) {
    if (isset($qsArray['ip']) && isset($qsArray['reduri'])) {
        $ip = $qsArray['ip'];
        $reduri = $qsArray['reduri'];

        // execute ip set
        //shell_exec("ipset add whitelist {$ip}");
	shell_exec("chilli_query addgarden data 0.0.0.0:443 ip {$ip}");
	shell_exec("echo ".$ip." ".time()." >> /tmp/social_authes");
    }
}
header("location: {$reduri}");

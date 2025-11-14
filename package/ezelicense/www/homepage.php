<?php
$qs = $_SERVER['QUERY_STRING'];
parse_str($qs, $qsArray);

$loginUrl = $qsArray['loginurl'];

$url = parse_url($loginUrl);
if (!empty($url['query'])) {
    parse_str($url['query'], $subQsArray);
    if (!empty($subQsArray['uamip'])) {
        $loginUrl .= "&socialauth=" . urlencode("http://" . $subQsArray['uamip'] . "/social-auth.php") ."&androidbypass=" . urlencode("http://" . $subQsArray['uamip'] . "/android.php") .
            "&otpurl=" . urlencode("http://" . $subQsArray['uamip'] . "/otpconfirm.php");
    }
}

header("location: $loginUrl");


<?php
$redurl = "http://google.com";
$mac = "";

if (isset($_GET['redurl'])) {
    $redurl = urldecode($_GET['redurl']);
}
if (!isset($_GET['mob'])) {
    header('location: ' . $redurl);
}

if (isset($_GET['mac'])) {
    $mac = strtolower($_GET['mac']);
    $mac = preg_replace("/-/", ":", $mac);
}


$mobile = $_GET['mob'];

$filename = "/tmp/" . $mac . ".msisdn";

file_put_contents($filename, $mobile);

header('location: ' . $redurl);

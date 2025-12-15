<?php
include 'definizioni.php';
/* 
some basic checking
*/
if (!isset($_GET['file'])) {
	die("File [file] non specificato");
}
$TextFile = $_GET['file'];



$ContentType = "text/plain";



if (!file_exists($TextFile)) {
	die("File [".$TextFile."] non trovato");
}


header("HTTP/1.1 200 OK");
header("Expires: 0");
header("Cache-Control: no-store, no-cache, private, must-revalidate");
header("Cache-Control: post-check=0, pre-check=0, max-stale=0", false);
header("Pragma: no-cache");
header("Accept-Ranges: bytes");
header("Content-Type: " . $ContentType);
header("Connection: close");



readfile($TextFile);


?>
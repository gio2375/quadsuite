<?php
include 'definizioni.php';
/* 
some basic checking
*/
if (!isset($_GET['log'])) {
	die("Parametro [log] non specificato");
}
$LogFile = $LOG_DIR . "\\" . $_GET['log'];

$lastLines = -1;
if (isset($_GET['last'])) {
	$lastLines = $_GET['last'];
}

if (!file_exists($LogFile)) {
	die("File [".$LogFile."] non trovato");
}


header("HTTP/1.1 200 OK");
header("Expires: Mon, 26 Jul 1997 05:00:00 GMT");
header("Last-Modified: " . gmdate("D, d M Y H:i:s") . " GMT");
header("Cache-Control: no-store, no-cache, must-revalidate");
header("Cache-Control: post-check=0, pre-check=0", false);
header("Pragma: no-cache");
header("Connection: close");
header("Accept-Ranges: bytes");
header("Content-Type: text/plain");

if($lastLines > 0){
	$file = file($LogFile);
	$i = count($file)-$lastLines;
	if($i < 0)
		$i=0;
	for (; ($i < count($file) && $i >= 0); $i++) {
		echo $file[$i];
	}
}else{
	readfile($LogFile);
}

/*
$file = fopen($LogFile,'r');
while(!feof($file)) { 
	$name = fgets($file);
	echo($name);
}
fclose($file);
*/

?>
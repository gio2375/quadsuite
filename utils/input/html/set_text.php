<?php
include 'definizioni.php';
/* 
some basic checking
*/
if (!isset($_REQUEST['file'])) {
	die("File [file] non specificato");
}
$TextFile = $_REQUEST['file'];

$TextValue = file_get_contents('php://input');
if ($TextValue == "") {
	die("testo non specificato");
}

$FileAppend = isset($_REQUEST['append']);

if (!file_exists($TextFile)) {
	die("File [".$TextFile."] non trovato");
}


header("HTTP/1.1 200 OK");
header("Expires: 0");
header("Cache-Control: no-store, no-cache, private, must-revalidate");
header("Cache-Control: post-check=0, pre-check=0, max-stale=0", false);
header("Pragma: no-cache");
header("Accept-Ranges: bytes");
header("Content-Type: text/xml" );
header("Connection: close");

echo "<?xml version='1.0' encoding='UTF-8' standalone='no'?>\r\n";
echo "<result >\r\n";  
if($FileAppend){
	if( (bool)file_put_contents($TextFile, $TextValue, FILE_APPEND | LOCK_EX) === FALSE )
		echo "<error>Inserimento testo fallito</error>\r\n";
	else
		echo "<ok>Inserimento testo effettuato</ok>\r\n";
}else{
	if( (bool)file_put_contents($TextFile, $TextValue, LOCK_EX) === FALSE )
		echo "<error>Salvataggio testo fallito</error>\r\n";
	else
		echo "<ok>Salvataggio testo effettuato</ok>\r\n";
}
echo "</result>";

?>
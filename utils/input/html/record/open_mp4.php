<?php
/*
 * Apre un file mpeg4
 */
include 'Funzioni.php';

//path di scansione della directory dove sono le telecamere
$vs_home=HOME_DIR;
if ( isset($_REQUEST["home"])) {
	$vs_home = $_REQUEST["home"];
}	
$movies_subdir = RECORD_SUBDIR;
$s_pathroot = $vs_home.$movies_subdir;
// controlla che path_root termini con una slash
if ( strrchr($s_pathroot, '/') != "/" ){
	$s_pathroot = "$s_pathroot/";
}

$filename = $_REQUEST["filename"];

//echo "filename=[".$filename."]<br>";

if ( !file_exists($filename)) {
	die("Il file ".$filename." non esiste");
}

//clearstatcache();

$size = filesize($filename);
$mtime = filemtime($filename);
$name = pathinfo($filename, PATHINFO_BASENAME);
//$mdate = gmdate('r', $mtime);
$mdate = gmdate('D, j M Y H:i:s', $mtime)." GMT";

ini_set('memory_limit', ($size * 100000) );

// apre il file
$fp = @fopen($filename, 'rb');
if ($fp === false) {
	die("Impossibile aprire ".$filename);
}

$full_buffer = "";
while ( !feof($fp) ) {
	$buffer = fread($fp, 1024);
//	echo $buffer;
	$full_buffer .= $buffer;
}
fclose($fp);
header("Content-Length: ".$size);
header("Last-Modified: ".$mdate);
header("Accept-Ranges: bytes");
//header("Connection: close");
header("Content-Type: video/mp4");
//header("Content-Disposition: attachment;Filename=".$name);

echo $full_buffer;

?>

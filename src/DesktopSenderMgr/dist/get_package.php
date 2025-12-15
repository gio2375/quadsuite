<?php

include 'Funzioni.php';

// recupera i parametri
$path=$_GET["path"];
$filename=$_GET["filename"];

$version_dir=VERSION_DIR;
$package_file=$version_dir.$path."/".$filename;

// imposta il content type
header ("Content-type: application/binary");
header("Content-Disposition: attachment; filename=".$filename);

$fp = @fopen($package_file, "rb");
if ($fp === false) {
	die;
}
while (!feof($fp)) {
	// legg 128 KB alla volta
	$buffer = fread($fp, 128 * 1024);
	echo $buffer;
}
fclose($fp);


?>

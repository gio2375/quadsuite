<?php
// recupera i parametri
$filepath="";
if (!isset($_GET['path'])) {
	if (!isset($_POST['path'])) {
		die("parametro [path] non specificato");
	}else
		$filepath=$_POST["path"];
}else
	$filepath=$_GET["path"];

if((!file_exists ( $filepath ))||(!is_file($filepath))){
	die("File ".$filepath." cannot be downloaded");
}

$name = basename($filepath);

// imposta il content type
header ("Content-type: application/binary");
header("Content-Disposition: attachment; filename=".$name);
$fp = @fopen($filepath, "rb");
if ($fp === false) {
	die;
}
while (!feof($fp)) {
	// leggo 128 KB alla volta
	$buffer = fread($fp, 128 * 1024);
	echo $buffer;
}
fclose($fp);


?>

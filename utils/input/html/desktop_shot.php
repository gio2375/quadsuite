<?php
include 'definizioni.php';
/* 
some basic checking
*/

$ImageFile = $IMG_DIR . $DESKTOP_SHOT;
$DefaultImageFile = $IMG_DIR . $DEFAULT_DESKTOP_SHOT;
$ContentType = "image/jpeg";


if (!file_exists($ImageFile)) {
	if (!file_exists($DefaultImageFile)) {
		die("Immagine [".$ImageFile."] non trovata");
	}
	$ImageFile = $DefaultImageFile;
}


header("HTTP/1.1 200 OK");
header("Expires: Mon, 26 Jul 1997 05:00:00 GMT");
header("Last-Modified: " . gmdate("D, d M Y H:i:s") . " GMT");
header("Cache-Control: no-store, no-cache, must-revalidate");
header("Cache-Control: post-check=0, pre-check=0", false);
header("Pragma: no-cache");
header("Connection: close");
header("Accept-Ranges: bytes");
header("Content-Type: " . $ContentType);


/* 
and finally the image itself
*/
readfile($ImageFile);


function getFileExtension($filename){
  return substr($filename, strrpos($filename, '.'));
}

?>
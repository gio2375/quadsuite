<?php
include 'definizioni.php';

if (isset($_GET['id'])) {
	$IDV = $_GET['id'];
	header('HTTP/1.1 301 Moved Permanently');
	header('Location: get_image?viewer_id='. $IDV);
	exit();	
}

/* 
some basic checking
*/
if (!isset($_GET['image'])) {
	die("Immagine [image] non specificata");
}
$ImageFile = $IMG_DIR . "\\" . $_GET['image'];
$DefaultImageFile = $IMG_DIR . $DEFAULT_VIEWER_SHOT;

//tipo immagine; default: viewer
$ImageType = "viewer";
if (isset($_GET['type'])) {
	$ImageType = $_GET['type'];
	if($ImageType == "browser"){
		$DefaultImageFile = $IMG_DIR . $DEFAULT_BROWSER_SHOT;
	}
	else if($ImageType == "desktop"){
		$DefaultImageFile = $IMG_DIR . $DEFAULT_DESKTOP_SHOT;
	}	
}

//estenzione dell'immagine; default: jpeg
$ImageExt = ".jpg";
$ContentType = "image/jpeg";
if (isset($_GET['ext'])) {
	$ImageExt = $_GET['ext'];
} else {
	$ImageExt = getFileExtension($ImageFile);
}

if($ImageExt == "png"){
	$ContentType = "image/png";
}
else if($ImageExt == ".png"){
	$ContentType = "image/png";
}
else if($ImageExt == "gif"){
	$ContentType = "image/png";
}
else if($ImageExt == ".gif"){
	$ContentType = "image/gif";
}
else if($ImageExt == "jpg"){
	$ContentType = "image/jpeg";
}
else if($ImageExt == ".jpg"){
	$ContentType = "image/jpeg";
}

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
header("Access-Control-Allow-Origin: *");
header("Content-Type: " . $ContentType);


/* 
and finally the image itself
*/
readfile($ImageFile);


function getFileExtension($filename){
  return substr($filename, strrpos($filename, '.'));
}

?>
<?php
header("HTTP/1.1 200 OK");
header("Expires: 0");
header("Cache-Control: no-store, no-cache, private, must-revalidate");
header("Cache-Control: post-check=0, pre-check=0, max-stale=0", false);
header("Pragma: no-cache");
header("Accept-Ranges: bytes");
header("Content-Type: text/html");
header("Connection: close");

$host='http://'.$_SERVER['HTTP_HOST'].'/';

//$url = $host . "img/sfondo_blu.gif";
$url = "http://autotraf/BAT/autotraf/GetMap?map=402&type_map=ASPI";

if (isset($_GET['url'])) {
	$url = $_GET['url'];
}else if (isset($_POST['url'])) {
	$url = $_POST['url'];
}

$w = 0;
if (isset($_GET['width'])) {
	$w = $_GET['width'];
}else if (isset($_POST['width'])) {
	$w = $_POST['width'];
}
$h = 0;
if (isset($_GET['height'])) {
	$h = $_GET['height'];
}else if (isset($_POST['height'])) {
	$h = $_POST['height'];
}
$refreshrate = "-1";
if (isset($_GET['refresh'])) {
	$refreshrate = $_GET['refresh'];
}else if (isset($_POST['refresh'])) {
	$refreshrate = $_POST['refresh'];
}

$rows = 1;
if (isset($_GET['rows'])) {
	$rows = $_GET['rows'];
}else if (isset($_POST['rows'])) {
	$rows = $_POST['rows'];
}
$cols = 1;
if (isset($_GET['cols'])) {
	$cols = $_GET['cols'];
}else if (isset($_POST['cols'])) {
	$cols = $_POST['cols'];
}
$row = 0;
if (isset($_GET['row'])) {
	$row = $_GET['row'];
}else if (isset($_POST['row'])) {
	$row = $_POST['row'];
}
$col = 0;
if (isset($_GET['col'])) {
	$col = $_GET['col'];
}else if (isset($_POST['col'])) {
	$col = $_POST['col'];
}

$width = 100 * $cols;
$height = 100 * $rows;
$x = -100* $col;
$y = -100 * $row;

?>
<!DOCTYPE HTML PUBLIC "-//W3C//DTD HTML 4.01 Transitional//EN"> 
<html> 
<head>
  <title>Prova</title>
  <style type="text/css" media="screen">
    body { background:#C6DEC6; margin:0; padding:0; overflow:hidden  }
    iframe {
      display:block;  /* border:2px solid #a00;  */
      top:0%; left:0%; width:100%; height:100%; 
    }
  </style>  

</head>

<body>	
	<div style="position:absolute;left:<? echo $x ?>%;top:<? echo $y ?>%;width:<? echo $width ?>%;height:<? echo $height ?>%;overflow-y:hidden;overflow-x:hidden;display:block;background-color:transparent;border:none;" >
		<iframe  width="100%" height="100%" SCROLLING="no" ALLOWTRANSPARENCY="true" DISABLED="false" FRAMEBORDER="0" BORDER="0" FRAMESPACING="0" NORESIZE="0" src="<? echo $url ?>" style="background-color:#B8CEE6;" ></iframe>
	</div>

</body>
</html>
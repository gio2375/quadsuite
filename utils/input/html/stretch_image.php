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

$url = $host . "img/viewer.jpg";
//$url = "http://autotraf/BAT/autotraf/GetMap?map=404&type_map=ASPI";

if (isset($_GET['url'])) {
	$url = $_GET['url'];
}else if (isset($_POST['url'])) {
	$url = $_POST['url'];
}

$w = 0;
if (isset($_GET['width'])) {
	$w = $_GET['width'];
}
$h = 0;
if (isset($_GET['height'])) {
	$h = $_GET['height'];
}
$refreshrate = "-1";
if (isset($_GET['refresh'])) {
	$refreshrate = $_GET['refresh'];
}

$rows = 1;
if (isset($_GET['rows'])) {
	$rows = $_GET['rows'];
}
$cols = 1;
if (isset($_GET['cols'])) {
	$cols = $_GET['cols'];
}
$row = 0;
if (isset($_GET['row'])) {
	$row = $_GET['row'];
}
$col = 0;
if (isset($_GET['col'])) {
	$col = $_GET['col'];
}

$width = 100 * $cols;
$height = 100 * $rows;
$x = -100* $col;
$y = -100 * $row;

?>
<!DOCTYPE HTML PUBLIC "-//W3C//DTD HTML 4.01 Transitional//EN"> 
<html> 
<head>
  <title>Image Stretched With HTML</title>
  <style type="text/css" media="screen">
    body { background:#C6DEC6; margin:0; padding:0; overflow:hidden  }
  </style>  
<script language=JavaScript>
	var refreshrate = <? echo $refreshrate ?>;
	var baseurl="<? echo $url ?>";
	var left= "<? echo $x ?>" ;
	var top = "<? echo $y ?>";
	var width = "<? echo $width ?>" ;			
	var height =  "<? echo $height ?>" ;
	var cols= "<? echo $cols ?>" ;
	var rows = "<? echo $rows ?>";
	var col = "<? echo $col ?>" ;			
	var row =  "<? echo $row ?>" ;

	function init(){
		try{
			if(refreshrate != -1){
				if(refreshrate != 0){
					setTimeout("refreshImg()", refreshrate * 1000);
						
				}			
			}	

		}catch(ex){
		}
	}
	  
	function refreshImg() {
		try{
			var TheImage = document.getElementById("TheImage");
			var url=baseurl;
			var hasQuestionMark = false;
			hasQuestionMark = (url.indexOf('?')!=-1);
			url = url + (hasQuestionMark ? "&" : "?") + "index="+Math.random();
		
			TheImage.setAttribute("src", url);
			setTimeout("refreshImg()", refreshrate * 1000);
		}catch(e){alert("refreshImg error:"+e);}
	}
	  	  
</script>
</head>

<body onload="init();">	
	<div style='position:absolute;left:<? echo $x ?>%;top:<? echo $y ?>%;width:<? echo $width ?>%;height:<? echo $height ?>%;overflow-y:hidden;overflow-x:hidden;display:block;background-color:transparent;border:none;' >
		<img id='TheImage' src='<? echo $url ?>' valign='middle' width='100%' height='100%' />
	</div>
</body>
</html>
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

if ((isset($_GET['url'])) && ($_GET['url'] != "")) {
	$url = $_GET['url'];
}else if ((isset($_POST['url'])) && ($_POST['url'] != "")) {
	$url = $_POST['url'];
}

$w = 0;
if ((isset($_GET['width'])) && ($_GET['width'] != "")) {
	$w = $_GET['width'];
}
$h = 0;
if ((isset($_GET['height'])) && ($_GET['height'] != "")) {
	$h = $_GET['height'];
}
$refreshrate = "-1";
if ((isset($_GET['refresh'])) && ($_GET['refresh'] != "")) {
	$refreshrate = $_GET['refresh'];
}

$rows = 1;
if ((isset($_GET['rows'])) && ($_GET['rows'] != "")) {
	$rows = $_GET['rows'];
}
$cols = 1;
if ((isset($_GET['cols'])) && ($_GET['cols'] != "")) {
	$cols = $_GET['cols'];
}
$row = 0;
if ((isset($_GET['row'])) && ($_GET['row'] != "")) {
	$row = $_GET['row'];
}
$col = 0;
if ((isset($_GET['col'])) && ($_GET['col'] != "")) {
	$col = $_GET['col'];
}

$width = 100 * $cols;
$height = 100 * $rows;
$x = -100* $col;
$y = -100 * $row;

?>
<!DOCTYPE html PUBLIC "-//W3C//DTD XHTML 1.0 Strict//EN" "http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd">
<html xmlns="http://www.w3.org/1999/xhtml">
<head>
<title>Image Stretched With SVG</title>
<meta http-equiv="content-type" content="text/html; charset=utf-8">
<!--meta http-equiv="x-ua-compatible" content="IE=9"-->
<link rel="stylesheet" href="css/jquery/jquery-ui-1.8.21.custom.css" type="text/css">
<link rel="Stylesheet" href="css/jquery/ui.selectmenu.css" type="text/css" />
<link rel="Stylesheet" href="css/jquery/jquery.svg.css" type="text/css" />
<style type="text/css" media="screen">
body { background:#eee; margin:0; padding:0; overflow:hidden  }

</style>  
<script type="text/javascript" src="js/jquery/jquery-1.7.1.min.js"></script>
<script type="text/javascript" src="js/jquery/jquery-ui-1.8.21.custom.min.js"></script>
<script type="text/javascript" src="js/jquery/jquery.svg.min.js"></script>
<script language=JavaScript>
var document_root="<? echo $host ?>";
var viewport_width=600;
var viewport_height=400;
var svgDoc=null;
var svgRoot=null;

	var refreshrate = <? echo $refreshrate ?>;
	var baseurl="<? echo $url ?>";
	var x= "<? echo $x ?>" ;
	var y = "<? echo $y ?>";
	var width = "<? echo $width ?>" ;			
	var height =  "<? echo $height ?>" ;
	var cols= "<? echo $cols ?>" ;
	var rows = "<? echo $rows ?>";
	var col = "<? echo $col ?>" ;			
	var row =  "<? echo $row ?>" ;
	var box_index=0;

function init(){
	try{
		viewport_width=$(document).width();
		viewport_height=$(document).height();
		$( "#svgbox" ).width(viewport_width+"px");
		$( "#svgbox" ).height(viewport_height+"px");	

		var url = '<? echo $host ?>stretch_image.svg';
		$('#svgbox').svg({loadURL: url, onLoad: function () { InitBox('onload'); }});		

	}catch(ex){
	}
}
  
	
     function InitBox(caller){
		if(svgDoc==null){
			svgDoc = document;
		}	 
		try{	
	
			var TheMap = svgDoc.getElementById("TheMap"+box_index);
			TheMap.setAttribute( "href", baseurl );
			TheMap.setAttribute( "xlink:href", baseurl );
			
			TheMap.setAttribute( "x", "<? echo $x ?>%" );
			TheMap.setAttribute( "y", "<? echo $y ?>%" );
			TheMap.setAttribute( "width", "<? echo $width ?>%" );			
			TheMap.setAttribute( "height", "<? echo $height ?>%" );


//alert('refreshImg: '+baseurl+" - box= TheMap"+box_index+" - x="+x+" - y="+y+" - width="+width+" - height="+height+"- viewport="+viewport_width+"-"+viewport_height);
//return;			
			

			if(refreshrate != -1){
				if(refreshrate != 0){
					setTimeout("refreshImg()", refreshrate * 1000);
				}			
			}
		
			
			var next_index = (box_index+1) % 2;
			TheMap = svgDoc.getElementById("TheMap"+next_index);	
			TheMap.setAttribute( "x", "<? echo $x ?>%" );
			TheMap.setAttribute( "y", "<? echo $y ?>%" );
			TheMap.setAttribute( "width", "<? echo $width ?>%" );			
			TheMap.setAttribute( "height", "<? echo $height ?>%" );
			
		}catch(ex){alert("InitBox error:"+ex);}
      }  	
	  

	  
	function refreshImg() {
//alert('refreshImg: '+baseurl+" - box= TheMap"+box_index);
		try{
			var next_index = (box_index+1) % 2;
			var TheMap = svgDoc.getElementById("TheMap"+next_index);
			
			var url=baseurl;
			var hasQuestionMark = false;
			hasQuestionMark = (url.indexOf('?')!=-1);
			url = url + (hasQuestionMark ? "&" : "?") + "index="+Math.random();
			TheMap.setAttribute("href", url);
			TheMap.setAttribute("xlink:href", url);
			setTimeout("swapImg()", 2000);
		}catch(e){alert("refreshImg error:"+e);}
	}
	
	function swapImg() {
		try{
//alert('swapImg: '+baseurl+" - box= TheMap"+box_index);
			var next_index = (box_index+1) % 2;		
			var TheMap = svgDoc.getElementById("TheMap"+next_index);
			TheMap.setAttribute('visibility','visible');
			TheMap = svgDoc.getElementById("TheMap"+box_index);
			TheMap.setAttribute('visibility','hidden');
			box_index = next_index;
			setTimeout("refreshImg()", refreshrate * 1000);
		}catch(e){alert("swapImg error:"+e);}
	}	
	  	  
</script>
<script type="text/ecmascript">

</script>
</head>

<body leftmargin=0 topmargin=0 scroll="no" onload="init();">	
	<div id="svgbox" style="background:transparent;width:100%;height:100%;display:block;">
	</div>
</body>
</html>
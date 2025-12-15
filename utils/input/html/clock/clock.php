<?php
header("Content-Type: text/html");
header("Connection: close");

$host='http://'.$_SERVER['HTTP_HOST'].'/';
?>
<!DOCTYPE html PUBLIC "-//W3C//DTD XHTML 1.0 Strict//EN" "http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd">
<html xmlns="http://www.w3.org/1999/xhtml">
<head>
<title>My SVG Clock</title>
<meta http-equiv="content-type" content="text/html; charset=utf-8" />
<meta http-equiv="X-UA-Compatible" content="IE=9" />
<link rel="stylesheet" href="../css/jquery/jquery-ui-1.8.21.custom.css" type="text/css"/>
<link rel="Stylesheet" href="../css/jquery/jquery.svg.css" type="text/css" />
<script type="text/javascript" src="../js/jquery/jquery-1.7.1.min.js"></script>
<script type="text/javascript" src="../js/jquery/jquery-ui-1.8.21.custom.min.js"></script>
<script type="text/javascript" src="../js/jquery/jquery.svg.min.js"></script>
<!--[if !IE]><!-->
	<script type="text/ecmascript" src="./svgclock.js"></script>
<!--<![endif]-->
<!--[if lt IE 9]>
	<script type="text/ecmascript" src="./svgclockIE8.js"></script>
<![endif]-->
<!--[if gte IE 9]>
	<script type="text/ecmascript" src="./svgclock.js"></script>
<![endif]-->
<script type="text/ecmascript">

	
$(function() { 
//console.log("jquery init");

});
 
 function init(){
	viewport_width= $( "#svgbox" ).width();
	viewport_height=$( "#svgbox" ).height();
	initsvg(viewport_width, viewport_height);
}

function initsvg(w, h){
	try{
//	console.log("calling svg from "+svgurl);
		var svgurl = '<? echo $host ?>clock/station-clock.svg';
//		var svgurl = '<? echo $host ?>clock/get_svg.php?width='+w+'&height='+h;
		$('#svgbox').svg({loadURL: svgurl});
//	$('#svgbox').svg({loadURL: svgurl, onLoad: InitSvgClock});
//	console.log("svg loaded from "+svgurl);
								
		window.setTimeout(function anonymous(){InitSvgClock();}, 2000);   
	}catch(ex){
	console.log("jquery ready error");
	}
}
function InitSvgClock(obj){
	clock.init = window.setInterval(function() { clock.initialize() }, 200);
//	console.log("start svg clock from page");
}

</script>   
</head>
<body onload="init();" style="background:#eee;">
<div id="svgbox" style='position:absolute;left:3%;top:3%;width:94%;height:96%;overflow-y:hidden;overflow-x:hidden;display:block;background-color:#eee;border:none;' >
</div>

<script type="text/javascript">
//	var language = navigator.language || navigator.userLanguage;
	var language = navigator.userLanguage || navigator.language || "en";
//	var language = "en";
	language = (language.toLowerCase()).slice(0, 2);
	var weekdays = getWeekdays(language);
	var months = getMonths(language);

</script>  
</body>
</html>
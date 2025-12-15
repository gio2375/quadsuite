<?php
include 'definizioni.php';


$log_dir = $LOG_DIR;

header("HTTP/1.1 200 OK");
header("Expires: 0");
header("Cache-Control: no-store, no-cache, private, must-revalidate");
header("Cache-Control: post-check=0, pre-check=0, max-stale=0", false);
header("Pragma: no-cache");
header("Accept-Ranges: bytes");
header("Content-Type: text/html" );
header("Connection: close");
?>
<html>
<head>
<title>Visualizzazione Log Quad</title>
<meta http-equiv="content-type" content="text/html; charset=utf-8">
<STYLE>
.thebody {
font-family: Verdana, Arial, Helvetica, sans-serif, Trebuchet MS; font-size: 100%; color: #005890;
        scrollbar-arrow-color: #003366;
        scrollbar-3dlight-color: #6B94CB;
        scrollbar-highlight-color: #D6E7FB;
        scrollbar-face-color: #6B94CB;
        scrollbar-shadow-color: #6B94CB;
        scrollbar-darkshadow-color: #696600;
        scrollbar-track-color:  #C3DAF9;
		padding:0px 0px 0px 0px;
		background-color:#B8CEE6;
		opacity:70%;
		vertical-align: middle; 
		zoom:100%;
		TEXT-DECORATION: none;
		margin: 0;
}
</STYLE>
<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>
<link rel='icon' href='./favicon.ico' type='image/ico'/>

</head>
<body class='thebody'>
	<div width="100%" height="100%" style="width:100%;height:100%;">
	<div width="100%" height="3%" style="width:100%;height:3%;">
	<table border='0' width='100%' >
		<tr>
		<td align='left'>
			<form action='/admin' method='get'>
				<input type='submit' value='Admin'>
			</form>
		</td>		
		<td align="center">
			<table border='0' width_x='100%' >
				<tr>
					<form action='/get_log.php' method='get' target='frame_risultato'>
						<td align='right'>
							Visualizzazione File di Log: <select name='log' id='log'>
<?
$dir_handle = @opendir($log_dir);
//scorre la directory
while ($filename = readdir($dir_handle)) {
	$fullname = $log_dir."/".$filename;
	if ( is_dir($fullname)) {
		continue;
	}

	if( (strlen($filename) < 5)  ) {
		continue;
	}	
	// recupera l'estensione
	$ext = substr($filename, strlen($filename) - 4, 4);
	// non considera i files che non hanno una estensione corretta
	if(($ext != ".log")&&($ext != ".txt"))   {
		continue;
	}
	echo "<option value=\"".$filename."\" >".$filename."</option>\r\n";
}
closedir($dir_handle);
?>
						</td>
						<td align='right'>
							N. linee:<select name='last' id='last'>
							<option value='50' >ultime 50</option>
							<option value='100' >ultime 100</option>
							<option value='150' >ultime 150</option>
							<option value='200' >ultime 200</option>
							<option value='300' >ultime 300</option>
							<option value='500' >ultime 500</option>
							<option value='-1' >tutte</option>
							</select>
						</td>				
						<td>				
							<input type='submit' value='Visualizza'>
						</td>				
					</form>		
				</tr>
			</table>
		</td>
		<td align='left'>&nbsp;</td>		
		</tr>			
	</table>
	</div>
	<iframe name='frame_risultato' id='frame_risultato' width='100%' height='94%' style="position:relative;background-color:#FFFFFF; border: 0; width: 100%; height: 94%" SCROLLING='auto' ALLOWTRANSPARENCY='true' DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING='0' NORESIZE='0' src='#'  ></iframe>
	</div>
	</body>
</html>





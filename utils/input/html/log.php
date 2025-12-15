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
?><!doctype html>
<html>
<head>
<title>Visualizzazione Log Quad</title>
<meta http-equiv="X-UA-Compatible" content="IE=edge" />
<meta http-equiv="content-type" content="text/html; charset=utf-8">
<link rel='stylesheet' type='text/css' href='style.css'>
<link rel='shortcut icon' href='./favicon.ico' type='image/x-icon'/>
<link rel='icon' href='./favicon.ico' type='image/ico'/>
<script type="text/javascript" src="./js/jquery/jquery-1.7.1.min.js"></script>

<script language=JavaScript>


$(document).ready(function() {
	$('#loadtext').submit(function() { // catch the form's submit event
		$.ajax({ // create an AJAX call...
			data: $(this).serialize(), // get the form data
			type: $(this).attr('method'), // GET or POST
			url: $(this).attr('action'), // the file to call
			success: function(response) { // on success..
				//$('#frame_risultato').html(response); // update the DIV
				$("#textarea_file").val(response);
			}
		});
		return false; // cancel original event to prevent form submitting
	});
});
</script>
</head>
<body class='thebody' id='thebody' style="margin:0;offset:0;">
	<div id="main" width="100%" height="100%" style="width:100%;height:100%;">

	<table border='0' width='100%' height="100%" style="height:100%">
		<tr style="margin:0;offset:0;">
		<td align='left'>	
			<table border='0' width='100%'>
				<tr>
					<td align='left'>
						<form action='/admin' method='get'>
							<button type='submit' value='Admin'>Admin</button>
						</form>
					</td>		
					<td align="center">
						<form id="loadtext" action='/get_log.php' method='get' target='frame_risultato'>
						<table border='0'  >
							<tr>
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
		if( (strlen($filename) > 6)  ) {
			$ext = substr($filename, strlen($filename) - 6, 4);
			if(($ext != ".log")&&($ext != ".txt"))   {
				continue;
			}
		}else	
			continue;
	}
	echo "<option value=\"".$filename."\" >".$filename."</option>\r\n";
}
closedir($dir_handle);
?>
										</select>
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
										<button type='submit' value='Visualizza'>Visualizza</button>
									</td>				
							</tr>
						</table>
						</form>		
					</td>
					<td align='left'>&nbsp;</td>		
				</tr>			
			</table>
		</td>
		</tr>			
		<tr style="height:90%;margin:0;offset:0;">
			<td align='left'>	
				<!--iframe name='frame_risultato' id='frame_risultato' width='95%' height='90%' style="position:relative;background-color:#FFFFFF;border:0;width:95%;height:90%;offset:0;" SCROLLING="auto" ALLOWTRANSPARENCY="true" DISABLED='false' FRAMEBORDER='0' BORDER='0' FRAMESPACING="0" NORESIZE="0" src="about:blank"  ></iframe-->
				<textarea id="textarea_file" wrap='off' style="position:relative;width:100%;height:100%;">
				</textarea>
			</td>
		</tr>			
	</table>
	</div>
   <script language="javascript">
        function autoResizeDiv()
        {
			try{
            document.getElementById('main').style.height = window.innerHeight +'px';
			document.getElementById('frame_risultato').style.height = (window.innerHeight-150) +'px';
			}catch(e){}
        }
        window.onresize = autoResizeDiv;
        autoResizeDiv();
    </script>	
</body>
</html>





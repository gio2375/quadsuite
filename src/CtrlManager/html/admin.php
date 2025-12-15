<?php

header("Content-Type: text/html; charset=UTF-8");
header("Expires: 0");
header("Cache-Control: no-store, no-cache, private, must-revalidate");
header("Cache-Control: post-check=0, pre-check=0, max-stale=0", false);
header("Pragma: no-cache");
header("Connection: close");

$host='http://'.$_SERVER['HTTP_HOST'].'/';

$noKeyboard = isset($_GET['noKeyboard']);
?>

<html>
<head>
<link rel="stylesheet" href="css/style.css" type="text/css">
<link rel="stylesheet" href="css/jquery/jquery-ui-1.8.21.custom.css" type="text/css">
<style type="text/css">
							   
	.titolo  { color: #E7EFFA; FONT-WEIGHT: bold; FONT-SIZE: 21px; FONT-FAMILY: Trebuchet MS; FONT-STYLE: italic; text-decoration: none; DISPLAY: block; vertical-align: middle; }
		
	A.attiva {color: #202020; FONT-WEIGHT: bold; FONT-SIZE: 20px; FONT-FAMILY: Trebuchet MS; FONT-STYLE: normal; text-decoration: none; background-color: #88abde; DISPLAY: block;  width:100%; -webkit-border-radius:10px; -moz-border-radius:15px;}
	A.attiva:hover {color: #FFFFFF; FONT-WEIGHT: bold; FONT-SIZE: 20px; FONT-FAMILY: Trebuchet MS; FONT-STYLE: normal; text-decoration: none; background-color: #27385F; DISPLAY: block;  width:100%; -webkit-border-radius:10px; -moz-border-radius:15px;}

	A.attiva TD {color: #202020; FONT-WEIGHT: bold; FONT-SIZE: 20px; FONT-FAMILY: Trebuchet MS; FONT-STYLE: normal; background-color: transparent; text-decoration: none;  -webkit-border-radius:10px; -moz-border-radius:15px;}
	A.attiva:hover TD {color: #FFFFFF; FONT-WEIGHT: bold; FONT-SIZE: 20px; FONT-FAMILY: Trebuchet MS; FONT-STYLE: normal; background-color: transparent; text-decoration: none;  -webkit-border-radius:10px; -moz-border-radius:15px;}
	
	TD.noresponse {color: #202020; FONT-WEIGHT: bold; FONT-SIZE: 20px; FONT-FAMILY: Trebuchet MS; FONT-STYLE: normal; background-color: #88abde; text-decoration: none;}	
	
					   						 
</style>
<link rel="shortcut icon" href="favicon.ico" type="image/x-icon"/>
<link rel="icon" href="favicon.ico" type="image/ico"/>
<title>videoWall - Amministrazione Comandi</title>
<script language=JavaScript src="js/jquery/jquery-1.7.1.min.js"></script>
<script type="text/javascript" src="js/jquery/jquery-ui-1.8.21.custom.min.js"></script>
<SCRIPT language=JavaScript src="js/util.js"></SCRIPT>
<script language=JavaScript>
var streamSelected="";
var stream4row=4;
var document_root="<? echo $host ?>";
var viewport_width=600;
var viewport_height=400;
var desktop_width=400;
var desktop_height=300;
var desktop_AR=(desktop_width*1.0)/desktop_height;
var rows=1;
var cols=1;
var mon_w=400;
var mon_h=300;
var numStream=0;


function ShutdownServer(){

	var now= new Date();
	var str = '' + Math.floor(now.getTime()/1000);
   confirmBox("Shutdown Server", 
   			  "Verra' effettuato lo shutdown del server. <br>Continuare?<br>nb: il server dovra' essere riavviato manualmente.", 
   			  "Shutdown", 
   			  function() {
					$.ajax({
						type: "GET",
						url: "shutdown?value="+str,
						dataType: "xml",
						timeout: 2000,
						success: function(xml) {
							if($("result", xml).text()!="1")
								alertBox("Shutdown Server", "Si e' verificato un errore: " + $("error", xml).text());	   				
							else
								alertBox("Shutdown Server", "Comando eseguito con successo"); 				
						},
						error: function(){
							alertBox("Shutdown Server", "Si e' verificato un errore");
						}
					});    
					return;
			  },
   			  "Annulla", 
   			  function() {
				   return;
			  },
			  10000);   
	return false;    
}
function RebootServer(){
	var now= new Date();
	var str = '' + Math.floor(now.getTime()/1000);
   confirmBox("Reboot Server", 
   			  "Verra' effettuato il reboot del Server. <br>Continuare?<br>nb: il riavvio del server comportera' un'attesa di qualche minuto.", 
   			  "Reboot", 
   			  function() {
					$.ajax({
						type: "GET",
						url: "reboot?value="+str,
						dataType: "xml",
						timeout: 2000,
						success: function(xml) {
							if($("result", xml).text()!="1")
								alertBox("Reboot Server", "Si e' verificato un errore: " + $("error", xml).text());	   				
							else
								alertBox("Reboot Server", "Comando eseguito con successo"); 				
						},
						error: function(){
							alertBox("Reboot Server", "Si e' verificato un errore");
						}
					});    
					return;
			  },
   			  "Annulla", 
   			  function() {
				   return;
			  },
			  10000,
			  350);   
	return false;    
}
function StopManager(){
	var now= new Date();
	var str = '' + Math.floor(now.getTime()/1000);	
   confirmBox("Chiusura Applicazione", 
   			  "Verra' chiusa l'applicazione manager.<br>Continuare?<br>nb: l'applicazione dovra' essere riavviata manualmente.", 
   			  "Chiudi", 
   			  function() {
					$.ajax({
						type: "GET",
						url: "exit?value="+str,
						dataType: "xml",
						timeout: 2000,
						success: function(xml) {
							if($("result", xml).text()!="1")
								alertBox("Chiusura Applicazione", "Si e' verificato un errore: " + $("error", xml).text());	   				
							else
								alertBox("Chiusura Applicazione", "Comando eseguito con successo"); 				
						},
						error: function(){
							alertBox("Chiusura Applicazione", "Si e' verificato un errore");
						}
					});    
					return;
			  },
   			  "Annulla", 
   			  function() {
				   return;
			  },
			  10000,
			  350);   
	return false;   
}

function RestartManager( ){
	var now= new Date();
	var str = '' + Math.floor(now.getTime()/1000);	
   confirmBox("Riavvio Applicazione", 
   			  "Verra' riavviata l'applicazione manager.<br>Continuare?", 
   			  "Riavvia", 
   			  function() {
					$.ajax({
						type: "GET",
						url: "restart?value="+str,
						dataType: "xml",
						timeout: 2000,
						success: function(xml) {
							if($("result", xml).text()!="1")
								alertBox("Riavvio Applicazione", "Si e' verificato un errore: " + $("error", xml).text());	  
							else
								alertBox("Riavvio Applicazione", "Comando eseguito con successo"); 				
						},
						error: function(){
							alertBox("Riavvio Applicazione", "Si e' verificato un errore");
						}
					});    
					return;
			  },
   			  "Annulla", 
   			  function() {
				   return;
			  },
			  10000);   
	return false;
}

function ReloadSettings( ){
	$.ajax({
		type: "GET",
		url: "reload",
		dataType: "xml",
		timeout: 2000,
		success: function(xml) {
			if($("result", xml).text()!="1")
				alertBox("Impostazioni", "Si e' verificato un errore: " + $("CAUSE", xml).text());	   
			else{
				alertBox("Impostazioni", "Comando eseguito con successo");
			}				
		},
		error: function(){
			alertBox("Impostazioni", "Si e' verificato un errore");
		}
	});	
}





</script>
</head>
<body class="newpopup_body" leftmargin=0 topmargin=0 scroll=auto >
	<table class="newpopup_table" id="title_table" width="100%" border="0" cellspacing="0" cellpadding="2">
		<tr>	
			<td style="vertical-align:middle;" colspan="1" align="right">
				&nbsp;&nbsp;<img  src="img/logoTECH.png"  border="0"  align="middle"/>											
			</td>
			<td style="vertical-align:middle;width:100%;" align="center"><font class="titolo">Amministrazione Comandi di Emergenza</font></td>					
			   		
		</tr>
	</table>
	<table class="newpopup_table" id="admin_command_table" width="100%" border="0" cellspacing="3" cellpadding="9">
		<tr>
			<td width='50%'>&nbsp;</td>
			<td style="vertical-align:middle;" colspan="1" align="left">
				<a class="button_blue_small"  href="#" onclick="javascript:ShutdownServer();" >	
					<table width='0%' height='0%' cellspacing="0" cellpadding="0" border="0">
						<tr >
							<td class='top_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
							<td class='top_border' colspan='2'><img  src='img/trasparente.gif' border='0'  height='7'/></td>
							<td class='top_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
						</tr>
						<tr >
							<td class='middle_left_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>
							<td class='middle_cell'><img  src='img/shutdown.png'  border='0' title='Premere per fare shutdown del server' style='background:transparent;' align='middle'/></td>
							<td class='middle_cell' align='center'>&nbsp;Shutdown&nbsp;</td>
							<td class='middle_right_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>
						</tr>
						<tr >
							<td class='bottom_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
							<td class='bottom_border' colspan='2'><img  src='img/trasparente.gif' border='0'  height='7'/></td>
							<td class='bottom_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
						</tr>														
					</table>
				</a>															
			</td>
			<td style="vertical-align:middle;" colspan="1" align="left">
				<a class="button_blue_small"  href="#" onclick="javascript:RebootServer();" >	
					<table width='0%' height='0%' cellspacing="0" cellpadding="0" border="0">
						<tr >
							<td class='top_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
							<td class='top_border' colspan='2'><img  src='img/trasparente.gif' border='0'  height='7'/></td>
							<td class='top_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
						</tr>
						<tr >
							<td class='middle_left_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>
							<td class='middle_cell'><img  src='img/reboot.gif'  border='0' title='Premere per avviare il reboot del server' style='background:transparent;' align='middle'/></td>
							<td class='middle_cell' align='center'>&nbsp;Reboot&nbsp;</td>
							<td class='middle_right_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>
						</tr>
						<tr >
							<td class='bottom_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
							<td class='bottom_border' colspan='2'><img  src='img/trasparente.gif' border='0'  height='7'/></td>
							<td class='bottom_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
						</tr>														
					</table>
				</a>															
			</td>	
			<td style="vertical-align:middle;" colspan="1" align="left">
				<a class="button_blue_small"  href="#" onclick="javascript:StopManager();" >	
					<table width='0%' height='0%' cellspacing="0" cellpadding="0" border="0">
						<tr >
							<td class='top_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
							<td class='top_border' colspan='2'><img  src='img/trasparente.gif' border='0'  height='7'/></td>
							<td class='top_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
						</tr>
						<tr >
							<td class='middle_left_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>
							<td class='middle_cell'><img  src='img/stop.png'  border='0' title='Premere per fermare il manager' style='background:transparent;' align='middle'/></td>
							<td class='middle_cell' align='center'>&nbsp;Stop&nbsp;</td>
							<td class='middle_right_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>
						</tr>
						<tr >
							<td class='bottom_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
							<td class='bottom_border' colspan='2'><img  src='img/trasparente.gif' border='0'  height='7'/></td>
							<td class='bottom_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
						</tr>														
					</table>
				</a>															
			</td>					
			<td style="vertical-align:middle;" colspan="1" align="left">
				<a class="button_blue_small"  href="#" onclick="javascript:RestartManager();" >	
					<table width='0%' height='0%' cellspacing="0" cellpadding="0" border="0">
						<tr >
							<td class='top_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
							<td class='top_border' colspan='2'><img  src='img/trasparente.gif' border='0'  height='7'/></td>
							<td class='top_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
						</tr>
						<tr >
							<td class='middle_left_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>
							<td class='middle_cell'><img  src='img/restart.png'  border='0' title='Premere per riavviare il manager' style='background:transparent;' align='middle'/></td>
							<td class='middle_cell' align='center'>&nbsp;Riavvio&nbsp;</td>
							<td class='middle_right_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>
						</tr>
						<tr >
							<td class='bottom_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
							<td class='bottom_border' colspan='2'><img  src='img/trasparente.gif' border='0'  height='7'/></td>
							<td class='bottom_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
						</tr>														
					</table>
				</a>															
			</td>					
			<td style="vertical-align:middle;" colspan="1" align="left">
				<a class="button_blue_small"  href="#" onclick="javascript:ReloadSettings();" >	
					<table width='0%' height='0%' cellspacing="0" cellpadding="0" border="0">
						<tr >
							<td class='top_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
							<td class='top_border' colspan='2'><img  src='img/trasparente.gif' border='0'  height='7'/></td>
							<td class='top_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
						</tr>
						<tr >
							<td class='middle_left_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>
							<td class='middle_cell'><img  src='img/reload_settings.gif'  border='0' title='Premere per rileggere le impostazioni' style='background:transparent;' align='middle'/></td>
							<td class='middle_cell' align='center'>&nbsp;Impostazioni&nbsp;</td>
							<td class='middle_right_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>
						</tr>
						<tr >
							<td class='bottom_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
							<td class='bottom_border' colspan='2'><img  src='img/trasparente.gif' border='0'  height='7'/></td>
							<td class='bottom_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
						</tr>														
					</table>
				</a>															
			</td>					
	
	

			<td width='100%'>&nbsp;</td>		
		</tr>
	</table>	
	
		

					
	<table class="newpopup_table" id="admin_link_table" width="100%" border="0" cellspacing="3" cellpadding="9">
		<tr>
			<td style="vertical-align:middle;" colspan="1" align="left">
				<a class="button_blue_small"  href="#" onclick="javascript:GoTo('main.php');" >	
					<table width='0%' height='0%' cellspacing="0" cellpadding="0" border="0">
						<tr >
							<td class='top_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
							<td class='top_border' colspan='2'><img  src='img/trasparente.gif' border='0'  height='7'/></td>
							<td class='top_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
						</tr>
						<tr >
							<td class='middle_left_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>
							<td class='middle_cell'><img  src='img/home.png'  border='0' title='Premere per tornare alla pagina principale' style='background:transparent;' align='middle'/></td>
							<td class='middle_cell' align='center'>&nbsp;Home&nbsp;</td>
							<td class='middle_right_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>
						</tr>
						<tr >
							<td class='bottom_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
							<td class='bottom_border' colspan='2'><img  src='img/trasparente.gif' border='0'  height='7'/></td>
							<td class='bottom_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>
						</tr>														
					</table>
				</a>															
			</td>			
			<td width='100%'>&nbsp;</td>
						
		</tr>
	</table>
	
	<?php include("alert.htm"); ?>	
	
	<form name="formGoto" id="formGoto" style="visibility:hidden" method="GET" action="">
<?if($noKeyboard == TRUE) {?>
		<input type="hidden" name="noKeyboard"  id="noKeyboard" value="1" />
<?}?>	
	</form>	

</body>
</html>

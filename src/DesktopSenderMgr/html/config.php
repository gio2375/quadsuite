<!DOCTYPE html>
<?php
include 'definizioni.php';

$temp_dir = $CONF_DIR;

$host='http://'.$_SERVER['HTTP_HOST'].'/';

$config_file=$_GET["conf"];
if ( !isset($config_file)) {
	$config_file="sender.conf";
}
header("HTTP/1.1 200 OK");
header("Expires: 0");
header("Cache-Control: no-store, no-cache, private, must-revalidate");
header("Cache-Control: post-check=0, pre-check=0, max-stale=0", false);
header("Pragma: no-cache");
header("Content-Type: text/html" );
header("Connection: close");
?>
<html>
<head>
<title>Gestione Configurazione</title>
<meta http-equiv="content-type" content="text/html; charset=utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1"> 
<link rel="stylesheet" href="./js/jquery/mobile/jquery.mobile-1.1.0.min.css" />
<script language=JavaScript src="./js/jquery/jquery-1.7.1.min.js"></script>
<script language=JavaScript src="./js/jquery/mobile/jquery.mobile-1.1.0.min.js"></script>

<script language=JavaScript>
var document_root="<? echo $host ?>";
var temp_dir="<? echo $temp_dir ?>";
var current_file="<? echo $CONF_DIR . "/" . $config_file ?>";
var current_path="";


$(document).ready(function() {
	fillFilePage(current_file);
});


function fillFilePage(path){
	var myurl = "get_text.php?file="+path+"&idx="+Math.random();
	
	$.ajax({
		type: "GET",
		url: myurl,
		success: function(response){	
			$("#textarea_file").val(response);
//			$( '#textarea_file' ).height( $( window ).height() );
			$( '#textarea_file' ).height( $("#home").height() - $("#header_home").height() - $("#footer_home").height());
//			$( '#textarea_file' ).height( $("#content_home").height() );
		}
	});	
				
}


function uploadText() {
	var textvalue = $("#textarea_file").val();
	if((textvalue == '') && (textvalue == '&nbsp;')){
		return;
	}
	if(current_file == ''){
		return;
	}	
	if(confirm("Il file di configurazione verra' sovrascritto, continuare?")){
		var myurl = "set_text.php?file="+current_file+"&idx="+Math.random();
		
		$.ajax({
			type: "POST",
			dataType: "xml",
			timeout: 2000,			
			url: myurl,
			data: textvalue,
			success: function(xml){	
				if((xml == null)||(xml == undefined))
					return;				
				clearText();
				current_file = '';
				$(xml).find("error").each(function(){
					$("#textarea_file").val("Errore upload: ["+$(this).text()+"]");
				});	
				$(xml).find("ok").each(function(){
					$("#textarea_file").val($(this).text());
				});			
			}
		});			
	}	
}

function clearText(){
	$("#textarea_file").val('&nbsp;');
}

function backupDir() {
	if(confirm("Creare il backup dei dati?")){
		var myurl = "backup_dir.php?idx="+Math.random();
		
		$.ajax({
			type: "GET",
			dataType: "xml",
			timeout: 2000,			
			url: myurl,
			success: function(xml){	
				if((xml == null)||(xml == undefined))
					return;				
				$(xml).find("error").each(function(){
					alert("Errore creazione backup: ["+$(this).text()+"]");
				});	
				$(xml).find("ok").each(function(){
					alert($(this).text());
				});			
			}
		});			
	}	
}


</script>
</head>
<body >

<div data-role="page" id="home"> 
     <div data-role="header" data-theme="b" id="header_home"> 
          <h1><? echo $config_file ?></h1> 
          <a onclick="location.reload();" data-icon="refresh" data-transition="slideup" class="ui-btn-right">Aggiorna</a>        

		<a href="/admin"  target="_self" data-icon="home" data-transition="slideup" class="ui-btn-left">home</a>	

     </div>

	<div data-role="content" id="content_home">
		<table border="0" width="100%" >
			<tr >
				<td colspan="4" align="left" >
					<textarea id="textarea_file" cols__x="5000" rows__x="50" wrap='off' >
						&nbsp;
					</textarea>
				</td>
			</tr>
		</table>				
	</div> 
	
	<div data-role="footer" data-theme="b" id="footer_home"> 
		<table border="0" width="100%" >
			<tr >
				<td  align="right"  width="0%">
					<a href="javascript:uploadText();" data-role="button">Save</a>
				</td>										
			</tr>
		</table>	
	</div>  
</div>




	
</body>
</html>
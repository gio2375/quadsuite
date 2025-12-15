<?php
include 'definizioni.php';


$config_dir = $ARCHIVE_STATUS_DIR;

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
<title>Gestione configurazioni</title>
<meta http-equiv="content-type" content="text/html; charset=utf-8">
<link rel='stylesheet' type='text/css' href='style.css'>
<STYLE>
.thebody {
		background-color:transparent;
		background:transparent;
}
</STYLE>
<script type="text/javascript">
function onAttiva() {
  try{
		var configname = document.getElementById("configname").value;
		if(configname == ""){
			alert("nessuna configurazione selezionata");
			return;
		}
		if(confirm('Attivare la configurazione selezionata?')){
			var url = "./config/load?configname="+configname+"&index="+Math.random();
			loadURL(url, "GET", "", false, "onAttivaCallback(xmlhttp)");
		}
	}catch(e){alert(e);}
}
function onAttivaCallback(obj){
   var xmldoc = null;
   try
   {
      xmldoc = obj.responseXML;
      if(xmldoc.xml != ""){
         var root=xmldoc.documentElement;
	      var listaResult = root.getElementsByTagName("result");

	      if((listaResult!=null)&&(listaResult!=undefined)&&(listaResult.item(0)!=null)){
	         var testo = listaResult.item(0).text;
	         if ( testo == '1' ){
 				alert("Configurazione attivata con successo ");
				window.top.location.reload();
	         }else{
			      var listaCause = root.getElementsByTagName("error");	         
			      if((listaCause!=null)&&(listaCause!=undefined)&&(listaCause.item(0)!=null)){
			         var cause = listaCause.item(0).text;	         
		            alert("Si e' verificato un errore: " + cause);	   
	            }  
	         }    
         }else{
		      var listaCause = root.getElementsByTagName("error");	         
		      if((listaCause!=null)&&(listaCause!=undefined)&&(listaCause.item(0)!=null)){
		         var cause = listaCause.item(0).text;	         
	            alert("Si e' verificato un errore: " + cause);	   
            }
            else  
            	alert("Si e' verificato un errore: server non contattato" );	   
         } 	 
      }
   }
   catch(e)
   {
      alert("Si e' verificata una errore= "+e.description);
   }
   obj = null;
   xmldoc = null;
}
function onElimina() {
  try{
		var configname = document.getElementById("configname").value;
		if(configname == ""){
			alert("nessuna configurazione selezionata");
			return;
		}
		if(confirm('Eliminare la configurazione selezionata?')){
			var url = "./config/delete?configname="+configname+"&index="+Math.random();
			loadURL(url, "GET", "", false, "onEliminaCallback(xmlhttp)");
		}
	}catch(e){alert(e);}
}
function onEliminaCallback(obj){
   var xmldoc = null;
   try
   {
      xmldoc = obj.responseXML;
      if(xmldoc.xml != ""){
         var root=xmldoc.documentElement;
	      var listaResult = root.getElementsByTagName("result");

	      if((listaResult!=null)&&(listaResult!=undefined)&&(listaResult.item(0)!=null)){
	         var testo = listaResult.item(0).text;
	         if ( testo == '1' ){
 				alert("Configurazione eliminata con successo ");
				window.location.reload(true);
	         }else{
			      var listaCause = root.getElementsByTagName("error");	         
			      if((listaCause!=null)&&(listaCause!=undefined)&&(listaCause.item(0)!=null)){
			         var cause = listaCause.item(0).text;	         
		            alert("Si e' verificato un errore: " + cause);	   
	            }  
	         }    
         }else{
		      var listaCause = root.getElementsByTagName("error");	         
		      if((listaCause!=null)&&(listaCause!=undefined)&&(listaCause.item(0)!=null)){
		         var cause = listaCause.item(0).text;	         
	            alert("Si e' verificato un errore: " + cause);	   
            }
            else  
            	alert("Si e' verificato un errore: server non contattato" );	   
         } 	 
      }
   }
   catch(e)
   {
      alert("Si e' verificata una errore= "+e.description);
   }
   obj = null;
   xmldoc = null;
}
function onSalva() {
  try{
		var configname = document.getElementById("newconfigname").value;
		if(configname == ""){
			return;
		}
		if(confirm('Salvare la configurazione attuale?')){
			var url = "./config/save?configname="+configname+"&index="+Math.random();
			loadURL(url, "GET", "", false, "onSalvaCallback(xmlhttp)");
		}
	}catch(e){alert(e);}
}
function onSalvaCallback(obj){
   var xmldoc = null;
   try
   {
      xmldoc = obj.responseXML;
      if(xmldoc.xml != ""){
         var root=xmldoc.documentElement;
	      var listaResult = root.getElementsByTagName("result");

	      if((listaResult!=null)&&(listaResult!=undefined)&&(listaResult.item(0)!=null)){
	         var testo = listaResult.item(0).text;
	         if ( testo == '1' ){
 				alert("Configurazione salvata con successo ");
				window.location.reload(true);
	         }else{
			      var listaCause = root.getElementsByTagName("error");	         
			      if((listaCause!=null)&&(listaCause!=undefined)&&(listaCause.item(0)!=null)){
			         var cause = listaCause.item(0).text;	         
		            alert("Si e' verificato un errore: " + cause);	   
	            }  
	         }    
         }else{
		      var listaCause = root.getElementsByTagName("error");	         
		      if((listaCause!=null)&&(listaCause!=undefined)&&(listaCause.item(0)!=null)){
		         var cause = listaCause.item(0).text;	         
	            alert("Si e' verificato un errore: " + cause);	   
            }
            else  
            	alert("Si e' verificato un errore: server non contattato" );	   
         } 	 
      }
   }
   catch(e)
   {
      alert("Si e' verificata una errore= "+e.description);
   }
   obj = null;
   xmldoc = null;
}
function loadURL(Url, method, Args, asinc, callback)
{
   var xmlhttp = null;
   try
   {
	  if((Url == undefined)||(Url == null)) return null;
	  if((Args == undefined)||(Args == null)) Args = "";
	  if((callback == undefined)||(callback == null)) callback = "";
	  if(asinc == undefined) asinc = false;
	  var hasQuestionMark = false;
	  hasQuestionMark = ((Url.indexOf('?')!=-1) || (Args.indexOf('?')!=-1));

	  if(window.XMLHttpRequest){
		 xmlhttp = new XMLHttpRequest();
//         xmlhttp.setRequestHeader("Cache-Control","no-cache");
	  }
	  // code for IE
	  else if(window.ActiveXObject){
		 xmlhttp = new ActiveXObject("Microsoft.XMLHTTP");
	  }
	  else{
		 return xmlhttp;
	  }

	  if(xmlhttp){
		 xmlhttp.onreadystatechange = function(){
			if(xmlhttp.readyState == 4){
			   if(callback != ""){
				  eval(callback);
				  xmlhttp = null;
			   }
			}
		 }
		 if(method == "GET"){
			xmlhttp.open("GET", Url + (hasQuestionMark ? "" : "?") + Args, asinc);
			xmlhttp.send(null);
		 }
		 else{
			xmlhttp.open(method, Url, asinc);
			xmlhttp.setRequestHeader("Content-Type","application/x-www-form-urlencoded");
			xmlhttp.send(Args);
		 }
	  }
   }
   catch(e)
   {
//   	alert("exception on loadURL["+Url+"]["+method+"]["+asinc+"]: "+e)
   }
   return xmlhttp;
}	
</script>
</head>
<body class='thebody'>
	<!--div width="100%" height="100%" style="width:100%;height:100%;"-->
	<table>
		<tr>		
		<td align_z="center">
			<table>
				<tr>
					<td align='right'>
						Configurazioni presenti: <select name='configname' id='configname' style="width:205px;">
						<option value='' >selezionare..</option>
<?
$dir_handle = @opendir($config_dir);
//scorre la directory
while ($filename = readdir($dir_handle)) {
	$fullname = $config_dir."/".$filename;
	//prende solo le directories
	if ( !is_dir($fullname)) {
		continue;
	}
	if( (strlen($filename) < 1)  ) {
		continue;
	}	
	if(($filename == ".")||($filename == ".."))   {
		continue;
	}
	echo "<option value=\"".$filename."\" >".$filename."</option>\r\n";
}
closedir($dir_handle);
?>
					</td>
					<td align='right'>
						<button type='button' onclick='onAttiva();' value='Attiva'>Attiva</button>
					</td>				
					<td>				
						<button type='button' onclick='onElimina();' value='Elimina'>Elimina</button>
					</td>					
				</tr>
				<tr>
					<td >
						Salva configurazione attuale: <input type="text" name="newconfigname" id="newconfigname" style="font-size:10pt;vertical-align:middle;" value="" size="28" maxlength="25">
					</td>					
					<td>				
						<button type='button' onclick='onSalva();' value='Salva'>Salva</button>
					</td>					
				</tr>				
			</table>
		</td>
		</tr>			
	</table>
	<!--/div-->
	</body>
</html>





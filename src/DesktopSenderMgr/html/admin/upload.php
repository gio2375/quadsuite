<?php
header("Cache-Control: no-store, no-cache, must-revalidate, max-age=0");
header("Cache-Control: post-check=0, pre-check=0", false);
header("Pragma: no-cache");

// recupera i parametri
$filedir="";
if (isset($_POST['path']))
	$filedir=$_POST["path"];
	
	
$result = "";

// 3) settiamo la dimensione massima del file (1048576 byte = 1Mb)  
$max_byte = 104857600;  //100MB
  
// se il form è stato inviato  
if((!isset($_POST['up'])) or (!isset($_FILES["upload"])))  
{ 
	$result = "Upload failed!<br>Form not sent";
}
// verifichiamo che l'utente abbia selezionato un file  
else if(trim($_FILES["upload"]["name"]) == '')  
{  
	$result = "Upload failed!<br>None file selected";
}
  
// verifichiamo che il file è stato caricato  
else if(!is_uploaded_file($_FILES["upload"]["tmp_name"]) or $_FILES["upload"]["error"]>0)  
{  
	$result = "Upload failed!<br>Problems occurred in the procedure";
} 

// verifichiamo che la dimensione del file non eccede quella massima  
else if($_FILES["upload"]["size"] > $max_byte)  
{  
	$result = "Upload failed!<br>The file exceeds the maximum size";
}  
else if (!isset($_POST['path'])) {
	$result = "Upload failed!<br>parameter [path] not specified";
}
else if((!file_exists ( $filedir ))||(!is_dir($filedir))){
	$result = "Upload failed!<br>Cannot upload any files";
}
// verifichiamo che la cartella di destinazione abbia i permessi di scrittura  
else if(!is_writable($filedir))  
{  
	$result = "Upload failed!<br>The folder does not have permissions";
}  
// verifichiamo il successo della procedura di upload nella cartella settata  
else if(!move_uploaded_file($_FILES["upload"]["tmp_name"], $filedir.$_FILES["upload"]["name"]))  
{  
	$result = "Upload failed!<br>Ops something went wrong..";
}  

// altrimenti significa che è andato tutto ok  
else  
{  
	$result = "Upload done successfully!";
}   


?>
<!doctype html>
<html>
<head>
<meta http-equiv="X-UA-Compatible" content="IE=edge" />
<title>Display Node</title>
<STYLE>
* { margin:2; padding:0; font-weight:normal; }
body { height:100%; font-family: Verdana, Arial, Helvetica, sans-serif, Trebuchet MS; 
font-size: 100%; color: #FFFFFF; TEXT-DECORATION: none; font-weight:bold;
text-shadow: 1px 0 0 #3D5472, -1px 0 0 #3D5472, 0 1px 0 #3D5472, 0 -1px 0 #3D5472, 1px 1px #3D5472, -1px -1px 0 #3D5472, 1px -1px 0 #3D5472, -1px 1px 0 #3D5472; /* Firefox 3.5+, Opera 9+, Safari 1+, Chrome, IE10 */
/* filter: progid:DXImageTransform.Microsoft.Glow(Color=#3D5472,Strength=1);  IE<10 */
scrollbar-arrow-color: #003366; scrollbar-3dlight-color: #6B94CB; scrollbar-highlight-color: #D6E7FB; scrollbar-face-color: #6B94CB;
scrollbar-shadow-color: #6B94CB; scrollbar-darkshadow-color: #696600; scrollbar-track-color:  #C3DAF9;
background-color:#35515D; 
}

input[type=button],input[type=submit],button{
    padding:5px 15px; 
    background:#91A6AA; 
	color: #283860;
	FONT-WEIGHT: bold;	
 /*   border:1px solid #2F4851; */
    cursor:pointer;
    -webkit-border-radius: 5px;
    border-radius: 5px;
}

input[type=button]:hover,input[type=submit]:hover,button:hover{
    padding:5px 15px; 
    background:#3B5A66; 
	color: #91A6AA;
	FONT-WEIGHT: bold;
 /*   border:1px solid #2F4851; */
    cursor:pointer;
    -webkit-border-radius: 5px;
    border-radius: 5px; 
}

table {
    margin:10px; padding:5px;
}

/* tr:nth-child(even) {background-color: #f2f2f2} */

th { 
	margin:6px; padding:6px;
	font-weight:bold; 
	font-size: 150%;
	/* filter: progid:DXImageTransform.Microsoft.Glow(Color=#3D5472,Strength=1);  IE<10 */
}
td { 
	margin:6px; padding:6px;
	font-weight:bold; 
	/* filter: progid:DXImageTransform.Microsoft.Glow(Color=#3D5472,Strength=1);  IE<10 */
}
form, span { 
	font-weight:bold; 
}					
}
</STYLE>
<script language='JavaScript'>
function goback(){
    window.setTimeout(function() {
		document.getElementById("myform").submit();
    }, 3000);
}
</script>
</head>
<html>
<body onload="goback();">
<table border='0'>
<tr>
	<td>
		<form id="myform" action="dir.php" method="post" >
			<table>
				<tr>
					<td>
						<button type="submit" value="Back">Back</button>
					</td>
					<td>
						<input type="hidden" name="path" value="<?php echo $filedir; ?>">					
					</td>
				</tr>
			</table>
		</form>
	</td>
</tr>
</table>
<br>
<br>
<h1><?php echo $result; ?></h1>
<br>
<br>
<h3>Page will be redirected in 3 seconds</h3>

</body>
</html>
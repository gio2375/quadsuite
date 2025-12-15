<!DOCTYPE html>
<?php
$host='http://'.$_SERVER['HTTP_HOST'].'/';

header("HTTP/1.1 200 OK");
header("Expires: 0");
header("Cache-Control: no-store, no-cache, private, must-revalidate");
header("Cache-Control: post-check=0, pre-check=0, max-stale=0", false);
header("Pragma: no-cache");
header("Content-Type: text/html" );
header("Connection: close");

// recupera i parametri
$filepath="";
if (!isset($_GET['path'])) {
	if (!isset($_POST['path'])) {
		die("parametro [path] non specificato");
	}else
		$filepath=$_POST["path"];
}else
	$filepath=$_GET["path"];
	
$parent = dirname($filepath);
	
	

$result = $filepath;
if(!file_exists ( $filepath )){
	$result = "File ".$filepath." cannot be opened";
}
$filepath = str_replace('\\', '/', $filepath);

?>
<!doctype html>
<html>
<head>
<meta http-equiv="X-UA-Compatible" content="IE=edge" />
<title>Display Node</title>
<STYLE>
* { margin:0; padding:0; font-weight:normal; }
body { 
	height:100%; font-family: Verdana, Arial, Helvetica, sans-serif, Trebuchet MS; 
	font-size: 100%; color: #FFFFFF; TEXT-DECORATION: none; font-weight:bold;
	text-shadow: 1px 0 0 #3D5472, -1px 0 0 #3D5472, 0 1px 0 #3D5472, 0 -1px 0 #3D5472, 1px 1px #3D5472, -1px -1px 0 #3D5472, 1px -1px 0 #3D5472, -1px 1px 0 #3D5472; /* Firefox 3.5+, Opera 9+, Safari 1+, Chrome, IE10 */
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
    margin:0px; padding:0px;
}


th {
	margin:6px; padding:6px;
	font-weight:bold; 
	font-size: 150%;
}
td {
	margin:6px; padding:6px;
	font-weight:bold; 
}
form, span {
	font-weight:bold; 
}					

textarea { 
	width:100%;
	height:100%;
}

</STYLE>
<script language=JavaScript src="../js/jquery/jquery-1.7.1.min.js"></script>
<script language=JavaScript>
var document_root="<? echo $host ?>";
var current_file="<? echo $filepath ?>";
var current_path="";
var has_CRLF=true;


$(document).ready(function() {
	fillFilePage();
});


function fillFilePage(){
	var myurl = "get_text.php?file=<? echo $filepath ?>&idx="+Math.random();
	
	$.ajax({
		type: "GET",
		url: myurl,
		success: function(response){
			has_CRLF = (response.indexOf('\r\n') >= 0);			
			$("#textarea_file").val(response);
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
	if(has_CRLF){
		textvalue = textvalue.replace(new RegExp('\r\n', 'g'), '\n');	
		textvalue = textvalue.replace(new RegExp(String.fromCharCode(13), 'g'), '');
		textvalue = textvalue.replace(new RegExp(String.fromCharCode(10), 'g'), '\r\n');
	}
	if(confirm("Il file <? echo basename($filepath) ?> verra' sovrascritto, continuare?")){
		var myurl = "set_text.php?file=<? echo $filepath ?>&idx="+Math.random();
		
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

</script>
</head>
<body >
<div id="container" style="position:absolute;top:0%;left:0%;height:100%;width:100%;overflow-y:scroll;overflow-x:hidden;display:block;" >
	<table id="header" border='0' width="100%" height="100%">
		<tr style="height:0%;width:100%;">
		<td>
			<form id="myform" action="dir.php" method="post" >
				<table>
					<tr>
						<td>
							<button type="submit" value="Back">Back</button>
						</td>
						<td>
							<input type="hidden" name="path" value="<?php echo $parent; ?>/">					
						</td>
					</tr>
				</table>
			</form>
		</td>
		<td><h1><?php echo $result; ?></h1></td>
		<td align="right"><button type="button" onclick="javascript:uploadText();" value="Save">Save</button></td>
	</tr>
		<tr style="height:100%;width:100%;">
			<td colspan="3">
				<textarea id="textarea_file" cols__x="5000" rows__x="50" wrap='off' >
				<!--?php readfile($filepath); ?-->
				</textarea>
			</td>
		</tr>
	</table>				
</div> 
	
</body>
</html>
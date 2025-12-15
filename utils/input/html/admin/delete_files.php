<?php
// removes files and non-empty directories
function rrmdir($dir) {
  if (is_dir($dir)) {
    $files = scandir($dir);
    foreach ($files as $file)
    if ($file != "." && $file != "..") rrmdir("$dir/$file");
    rmdir($dir);
  }
  else if (file_exists($dir)) unlink($dir);
  return true;
}

// copies files and non-empty directories
function rcopy($src, $dst) {
  if (file_exists($dst)) rrmdir($dst);
  if (is_dir($src)) {
    mkdir($dst);
    $files = scandir($src);
    foreach ($files as $file)
    if ($file != "." && $file != "..") rcopy("$src/$file", "$dst/$file");
  }
  else if (file_exists($src)) copy($src, $dst);
  return true;
}

header("Cache-Control: no-store, no-cache, must-revalidate, max-age=0");
header("Cache-Control: post-check=0, pre-check=0", false);
header("Pragma: no-cache");

// recupera i parametri
$dirpath="";
if (!isset($_GET['dir'])) {
	if (!isset($_POST['dir'])) {
		die("parametro [dir] non specificato");
	}else
		$dirpath=$_POST["dir"];
}else
	$dirpath=$_GET["dir"];
//$realpath = realpath($dirpath);
//$parent = dirname($realpath);
$parent = dirname($dirpath);


$filter="*.*";
if (!isset($_GET['filter'])) {
	if (!isset($_POST['filter'])) {
		die("parametro [filter] non specificato");
	}else
		$filter=$_POST["filter"];
}else
	$filter=$_GET["filter"];

	
	

if(!file_exists ( $dirpath )){
	die("Directory ".$dirpath." not found");
}
$numDirDeleted = 0;
$numDirFailed = 0;
$numFileDeleted = 0;
$numFileFailed = 0;
if(is_dir($dirpath)){
	$file_filter=$dirpath.$filter;
	// crea l'array con i vari files
	$file_filter_list = glob($file_filter);
	foreach ($file_filter_list as $item) {
		if(!file_exists ( $item )){
			continue;
		}
		$result = "";
		if(is_file($item)){
			if(rrmdir( $item ))
				$numFileDeleted = $numFileDeleted+1;
			else
				$numFileFailed = $numFileFailed+1;
		}else if(is_dir($item)){
			// Delete the folder
			if(rrmdir( $item  )){
				$numDirDeleted = $numDirDeleted+1;
			}else
				$numDirFailed = $numDirFailed+1;
		}
	}
}else{
	die("missing directory");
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
 //     window.history.back();
    }, 5000);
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
						<input type="hidden" name="path" value="<?php echo $dirpath; ?>/">					
					</td>
				</tr>
			</table>
		</form>
	</td>
</tr>
</table>
<br>
<br>
<h1>Deleted <?php echo $numFileDeleted; ?> files and <?php echo $numDirDeleted; ?> directories</h1>
<?php 
	if($numFileFailed > 0){
		echo "<br>	";
		echo "<br>	";
		echo "<h1>ERRORS: ".$numFileFailed." files NOT deleted</h1>	";
	}
 ?>
<?php 
	if($numDirFailed > 0){
		echo "<br>	";
		echo "<br>	";
		echo "<h1>ERRORS: ".$numDirFailed." directories NOT deleted</h1>	";
	}
 ?> 
<br>
<br>
<h3>Page will be redirected in 5 seconds</h3>

</body>
</html>
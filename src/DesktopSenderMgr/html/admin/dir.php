<?php
function isASCII($filepath){
	// return mime type ala mimetype extension
	$finfo = finfo_open(FILEINFO_MIME);

	//check to see if the mime-type starts with 'text'
	return substr(finfo_file($finfo, $filepath), 0, 4) == 'text';
}

function build_element_from_filename($filename)
{
	// costruisce un pacchetto
	$package=array();

	$name = basename($filename);
	
	$type = "file";
	$filesize = "";
	$filemtime = "";
	if(file_exists ( $filename )){
		$filemtime = date ("l d/m/Y H:i:s", filemtime($filename));			
		if(is_file(($filename))){
			$size = filesize($filename);
			if($size > 1024*1024)
				$filesize = round($size/(1024*1024), 2)." MB";
			else if($size > 1024)
				$filesize = round($size/(1024), 2)." KB";
			else 
				$filesize = $size." bytes";
		}
		if(is_dir(($filename)))
			$type = "directory";
		if(is_link(($filename)))
			$type = "link";
	}
	$ext = pathinfo($filename, PATHINFO_EXTENSION);
	$readable=0;
/**/	
	if(($ext=="txt") ||
	   ($ext=="log") ||
	   ($ext=="cfg") ||
	   ($ext=="conf") ||
	   ($ext=="config") ||
	   ($ext=="ini") ||
	   ($ext=="inf") ||
	   ($ext=="dat") ||
	   ($ext=="xml") ||
	   ($ext=="json") ||
	   ($ext=="css") ||
	   ($ext=="js") ||
	   ($ext=="xsl") ||
	   ($ext=="svg") ||
	   ($ext=="php") ||
	   ($ext=="bat") ||
	   ($ext=="status") ||
	   ($ext=="html") ||
	   ($ext=="htm"))
//*	   
//	if(isASCII($filename))
		$readable=1;
	
	$package['name'] = $name;
	$package['type'] = $type;	
	$package['filename'] = $filename;
	$package['ext'] = $ext;
	$package['readable'] = $readable;
	$package['filesize'] = $filesize;
	$package['filemtime'] = $filemtime;
	return $package;
}

function get_file_list($path)
{
	$player_filter=$path."*";
	// crea l'array con i vari eseguibili
	$file_list = glob($player_filter);
	$packages=array();
	foreach ($file_list as $item) {	
		$setup = build_element_from_filename($item);
		if ( isset($setup['name']) && isset($setup['type']) && isset($setup['filename']) ) {
			$name = $setup['name']; 
			$filename = $setup['filename']; 

			// inserisce nell'array
			$packages[$filename] = $setup;
		} 
	}  

	return $packages;
}





header("Cache-Control: no-store, no-cache, must-revalidate, max-age=0");
header("Cache-Control: post-check=0, pre-check=0", false);
header("Pragma: no-cache");

// recupera i parametri
if (isset($_GET['path'])) {
	$path=$_GET["path"];
}else if (isset($_POST['path'])) {
	$path=$_POST["path"];
}else{
	$path=dirname(__FILE__)."/";
}
$realpath = realpath($path);
$parent = dirname($realpath);
$file_list = get_file_list($path);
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

img{ border:none; }
a { color: #FFFFFF; TEXT-DECORATION: none; font-weight:bold; }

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

input[type=text],input[type=password]{
    padding:5px 15px; 
    background:#9DB3B7;
	FONT-WEIGHT__: bold;
	color:#283860;	
    border:0 none;
    -webkit-border-radius: 2px;
    border-radius: 2px; 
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

select { background-color: #9DB3B7; color:#35515B; vertical-align: middle; height: 25px;
					    FONT-WEIGHT__: bold;
					    TEXT-DECORATION__z: none;
						-webkit-padding-end: 20px;
						-moz-padding-end: 20px;
						-webkit-padding-start: 2px;
						-moz-padding-start: 2px;	
						-webkit-border-radius: 2px;
						border-radius: 2px; 						
}

.custom-file-input::-webkit-file-upload-button {
  visibility: hidden;
}
.custom-file-input::before {
  content: 'Files..'; 
  display: inline-block;
  background:#91A6AA; 
  color: #283860;
  border:0 none;
  border-radius: 5px;
  -webkit-border-radius: 5px;
  padding: 5px 10px;
  outline: none;
  white-space: nowrap;
  -webkit-user-select: none;
  cursor: pointer;
  font-weight: 700;
  font-size: 10pt;
}
.custom-file-input:hover::before {
    padding:5px 15px; 
    background:#3B5A66; 
	color: #91A6AA;
	FONT-WEIGHT: bold;
    border:1px solid #2F4851; 
    cursor:pointer;
    -webkit-border-radius: 5px;
    border-radius: 5px;
}
.custom-file-input:active::before {
  background: #3B5A66;
}
</STYLE>
</head>
<html>
<body>
<h1><?php echo $realpath; ?></h1>

<table border='1'>
<tr>
	<th>Name</th>
	<th>Type</th>
	<th>Size</th>
	<th>Last Modify</th>
	<th>&nbsp;</th>
</tr>
<tr>
	<td>
		<form action="dir.php" method="post" >
			<table>
				<tr>
					<td>
						<button type="submit" value="Up">Up</button>
					</td>
					<td>
						<input type="hidden" name="path" value="<?php echo $parent; ?>/">					
					</td>
				</tr>
			</table>
		</form>
	</td>
	<td colspan="4">&nbsp;</td>
	<td>
		<form action="create_dir.php" method="post" onsubmit="return confirm('Create the new directory?')"  >
			<table>
				<tr>
					<td>
						<input type="text" name="newname" value="">
					</td>				
					<td>
						<button type="submit" value="Create Directory">Create Directory</button>
					</td>
					<td>
						<input type="hidden" name="path" value="<?php echo $path; ?>">					
					</td>
				</tr>
			</table>
		</form>
	</td>
</tr>
<?php
foreach ($file_list as $player) {
	echo "<tr>";
	if($player['type'] == "directory"){
		echo "<td>";
		echo "	<form action=\"dir.php\" method=\"post\" >";
		echo "		<table>";
		echo "			<tr>";
		echo "				<td>";
		echo "					<button type=\"submit\" value=\"".$player['name']."\">".$player['name']."</button>";
		echo "				</td>";
		echo "				<td>";
		echo "					<input type=\"hidden\" name=\"path\" value=\"".$player['filename']."/\">";
		echo "				</td>";
		echo "			</tr>";
		echo "		</table>";
		echo "	</form>";
		echo "</td>	";
		echo "<td>".$player['type']."</td>";
		echo "<td>&nbsp;</td>";
		echo "<td>".$player['filemtime']."</td>";
		echo "<td>&nbsp;</td>	";
		echo "<td>";
		echo "	<form action=\"rename.php\" method=\"post\" onsubmit=\"return confirm('Rename the directory <".$player['name'].">?')\" >";
		echo "		<table>";
		echo "			<tr>";
		echo "				<td>";
		echo "					<input type=\"text\" name=\"newname\" value=\"".$player['name'].".old\">";
		echo "				</td>";
		echo "				<td>";
		echo "					<button type=\"submit\" value=\"Rename\">Rename</button>";
		echo "				</td>";
		echo "				<td>";
		echo "					<input type=\"hidden\" name=\"path\" value=\"".$player['filename']."\">";
		echo "				</td>";
		echo "			</tr>";
		echo "		</table>";
		echo "	</form>";
		echo "</td>	";
		echo "<td>";
		echo "	<form action=\"delete.php\" method=\"post\" onsubmit=\"return confirm('Delete the directory <".$player['name'].">?')\" >";
		echo "		<table>";
		echo "			<tr>";
		echo "				<td>";
		echo "					<button type=\"submit\" value=\"Delete\">Delete</button>";
		echo "				</td>";
		echo "				<td>";
		echo "					<input type=\"hidden\" name=\"path\" value=\"".$player['filename']."\">";
		echo "				</td>";
		echo "			</tr>";
		echo "		</table>";
		echo "	</form>";
		echo "</td>	";		
	}else{
		echo "<td>".$player['name']."</td>";
		echo "<td>".$player['type']."</td>";
		echo "<td>".$player['filesize']."</td>";
		echo "<td>".$player['filemtime']."</td>";
		echo "<td>";
		echo "	<form action=\"download.php\" method=\"post\" >";
		echo "		<table>";
		echo "			<tr>";
		echo "				<td>";
		echo "					<button type=\"submit\" value=\"Download\">Download</button>";
		echo "				</td>";
		echo "				<td>";
		echo "					<input type=\"hidden\" name=\"path\" value=\"".$player['filename']."\">";
		echo "				</td>";
		echo "			</tr>";
		echo "		</table>";
		echo "	</form>";
		echo "</td>	";
		echo "<td>";
		echo "	<form action=\"rename.php\" method=\"post\" onsubmit=\"return confirm('Rename the file <".$player['name'].">?')\" >";
		echo "		<table>";
		echo "			<tr>";
		echo "				<td>";
		echo "					<input type=\"text\" name=\"newname\" value=\"".$player['name'].".old\">";
		echo "				</td>";
		echo "				<td>";
		echo "					<button type=\"submit\" value=\"Rename\">Rename</button>";
		echo "				</td>";
		echo "				<td>";
		echo "					<input type=\"hidden\" name=\"path\" value=\"".$player['filename']."\">";
		echo "				</td>";
		echo "			</tr>";
		echo "		</table>";
		echo "	</form>";
		echo "</td>	";
		echo "<td>";
		echo "	<form action=\"delete.php\" method=\"post\" onsubmit=\"return confirm('Delete the file <".$player['name'].">?')\" >";
		echo "		<table>";
		echo "			<tr>";
		echo "				<td>";
		echo "					<button type=\"submit\" value=\"Delete\">Delete</button>";
		echo "				</td>";
		echo "				<td>";
		echo "					<input type=\"hidden\" name=\"path\" value=\"".$player['filename']."\">";
		echo "				</td>";
		echo "			</tr>";
		echo "		</table>";
		echo "	</form>";
		echo "</td>	";
		if($player['readable'] == 1){
			echo "<td>";
			echo "	<form action=\"open.php\" method=\"post\" onsubmit=\"return confirm('Open the file <".$player['name'].">?')\" >";
			echo "		<table>";
			echo "			<tr>";
			echo "				<td>";
			echo "					<button type=\"submit\" value=\"Open\">Open</button>";
			echo "				</td>";
			echo "				<td>";
			echo "					<input type=\"hidden\" name=\"path\" value=\"".$player['filename']."\">";
			echo "				</td>";
			echo "			</tr>";
			echo "		</table>";
			echo "	</form>";
			echo "</td>	";
		}
	}
	echo "</tr>";
}

?>
<tr>
	<td colspan="4">&nbsp;</td>
	<td colspan="1">Upload file</td>
	<td>
		<form action="upload.php" enctype="multipart/form-data" method="post"  onsubmit="return confirm('Upload a file?')"  >
			<table>
				<!--tr>
					<td align="left" colspan="2">
						Select file to upload:
					</td>
					<td>
						<input type="hidden" name="path" value="<?php echo $path; ?>">					
					</td>
				</tr-->
				<tr>
					<td align="center">
						<input type="file" class="custom-file-input" name="upload" sizezzz="40">
					</td>							
					<td>
						<input type="hidden" name="path" value="<?php echo $path; ?>">					
						<button type="submit" name="up" value="Upload">Upload</button>
					</td>
				</tr>				
			</table>
		</form>
	</td>
</tr>
<tr>
	<td colspan="4">&nbsp;</td>
	<td colspan="1">Download zipped files</td>
	<td>
		<form action="./zip_files.php" method="post"  onsubmit="return confirm('Download serched elements as zipped file?')"  >
			<table>
				<tr>
					<td align="left" colspan="2">
						Filter:
					</td>
					<td colspan="2">
						<input type="text" name="filter" value="" placeholder="*.log">
						<input type="hidden" name="dir" value="<?php echo $path; ?>">					
					</td>
				</tr>
				<tr>
					<td align="left" colspan="2">
						Zip name:
					</td>
					<td>
						<input type="text" name="zipname" value="">
					</td>
					<td>
						<button type="submit" name="up1" value="Zip">Zip</button>
					</td>
				</tr>			
			</table>
		</form>
	</td>
</tr>
<tr>
	<td colspan="4">&nbsp;</td>
	<td colspan="1">Delete files</td>
	<td>
		<form action="./delete_files.php" method="post"  onsubmit="return confirm('Really delete serched elements?')"  >
			<table>
				<tr>
					<td colspan="2">
						Filter:&nbsp;<input type="text" name="filter" value="" placeholder="Es: *.log">
					</td>
				<!--/tr>
				<tr-->
					<td>
						<input type="hidden" name="dir" value="<?php echo $path; ?>">					
						<button type="submit" name="up1" value="Delete">Delete</button>
					</td>
				</tr>			
			</table>
		</form>
	</td>
</tr>
</table>

</body>
</html>
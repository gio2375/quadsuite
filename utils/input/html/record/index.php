<?php
	include 'Funzioni.php';

	//path di scansione della directory dove sono le telecamere
	$vs_home=HOME_DIR;
	if ( isset($_REQUEST["home"])) {
		$vs_home = $_REQUEST["home"];
	}	
	$movies_subdir = RECORD_SUBDIR;
	$s_pathroot = $vs_home.$movies_subdir;
	// controlla che path_root termini con una slash
	if ( strrchr($s_pathroot, '/') != "/" ){
		$s_pathroot = "$s_pathroot/";
	}
	


?>
<!doctype html>
<html>
<head>
<meta http-equiv="X-UA-Compatible" content="IE=edge" />
<title>Quad Recorded Files</title>
<STYLE>
* { margin:2; padding:0; font-weight:normal; TEXT-DECORATION: none; }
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
 /*   border:1px solid #2F4851; */
    cursor:pointer;
    -webkit-border-radius: 5px;
    border-radius: 5px;
	FONT-WEIGHT__: bold;	
}

input[type=button]:hover,input[type=submit]:hover,button:hover{
    padding:5px 15px; 
    background:#3B5A66; 
	color: #91A6AA;
 /*   border:1px solid #2F4851; */
    cursor:pointer;
    -webkit-border-radius: 5px;
    border-radius: 5px; 
	FONT-WEIGHT__: bold;
}
						
.date_wrapper    
{
	margin-top: 5px;
	background-color: #AAAFAB;
	border: 1px solid #ABC;
	border-radius: 5px;
	padding: 3px;
	padding-left: 25px;
	color: white;
	width: 180px;	
}

.date_wrap_toggle    
{
	color: white;  
	
}

.date_wrap 
{
    margin-top: 0px;  
    margin-bottom: 30px; 
    background: transparent;
    width: auto; height: auto;
}
						
.hour_wrapper    
{
	margin-top: 5px;
	margin-left: 20px;
	background-color: #AAAFAB;
	border: 1px solid #ABC;
	border-radius: 5px;
	padding: 3px;
	padding-left: 25px;
	color: white;
	width: 100px;	        
}

.hour_wrap_toggle    
{
	color: white;        
}

.hour_wrap 
{
	margin-left: 60px;
    margin-top: 0px;  
    margin-bottom: 30px; 
    background: transparent;
	border: 1px solid #ABC;
	border-radius: 5px;
    width: 90%; height: auto;
}

table {
    margin:10px; padding:5px;
}

/* tr:nth-child(even) {background-color: #f2f2f2} */

th { 
	margin:6px; padding:6px; padding-left: 25px;
	font-weight:bold; 
	font-size: 100%;
	/* filter: progid:DXImageTransform.Microsoft.Glow(Color=#3D5472,Strength=1);  IE<10 */
}
td { 
	margin:6px; padding:6px; padding-left: 25px;
	font-weight:bold; 
	/* filter: progid:DXImageTransform.Microsoft.Glow(Color=#3D5472,Strength=1);  IE<10 */
}
</STYLE>
  <!--link rel="stylesheet" href="../css/jquery/jquery-ui-1.8.21.custom.css"-->
  <script src="../js/jquery/jquery-1.7.1.min.js"></script>
  <!--script src="../js/jquery/jquery-ui-1.8.21.custom.min.js"></script-->
  <script>
jQuery(document).ready(function($)
{
  
  $(".date_wrap_toggle").click(function()
  {

    $("#date_wrap_"+this.id).slideToggle( "slow");
    
	  if ($("#author_bio_wrap_toggle").text() == "Expand Author Details")
      {			
        $("#author_bio_wrap_toggle").html("Hide Author Details")
      }
	  else 
      {		
        $("#author_bio_wrap_toggle").text("Expand Author Details")
      }
    
  });  
  $(".hour_wrap_toggle").click(function()
  {

    $("#hour_wrap_"+this.id).slideToggle( "slow");
    
	  if ($("#author_bio_wrap_toggle").text() == "Expand Author Details")
      {			
        $("#author_bio_wrap_toggle").html("Hide Author Details")
      }
	  else 
      {		
        $("#author_bio_wrap_toggle").text("Expand Author Details")
      }
    
  });   
  
});

function write_html5(file){	
	var width = 800;
	var height = 450;
	var url = "open_mp4.php?filename="+file+"&index="+Math.random();
	var txt = '<video controls="controls" poster="/img/sfondo_blu.gif" width="'+width+'" height="'+height+'" autostart="true" AUTOPLAY="true" src="'+url+'">';
//	var txt = '<video controls="controls" width="'+width+'" height="'+height+'" autostart="true" AUTOPLAY="true">';
//	txt += '	<source src="'+url+'" type="video/mp4" />';
//	txt += '	<img alt="HTML5 MP4/H.264 Video" src="/img/progress.gif" width="62" height="62" title="No video playback capabilities, please download the video" />';
	txt += '</video>';	
	
	document.getElementById("divx").innerHTML=txt;
}

function play_html5(file){	

	var url = "open_mp4.php?filename="+file+"&index="+Math.random();
    var v = document.getElementById("record_player");
    try {
      v.pause();
    } catch (e) {
      console.log("[record_player] error on video pause: " + e);
    }
    v.setAttribute("src", "");
    v.setAttribute("src", url);
    try {
      v.load();
    } catch (e) {
      console.log("[record_player] error on video load: " + e);
    }
    try {
      v.play();
    } catch (e) {
      console.log("[record_player] error on video play: " + e);
    }	
}
  </script>
</head>
<html>
<body>
<div style="width:100%;">
<table width="90%">
	<tr>
		<td>
			<h1>Quad Recorded Files Download</h1>
		</td>
		<td align="right">
			<form action="/record" method="get">
				<button type="submit" value="Refresh">Refresh</button>
			</form>		
		</td>
		<td align="right">
			<form action="/" method="get">
				<button type="submit" value="Home">Home</button>
			</form>		
		</td>
	</tr>
</table>
</div>
<div style="width:100%;">

<div style="width:50%;height:600px;overflow:auto;">
<?php
	// recupera la lista dei files
	$recorded_list = get_recorded_list($s_pathroot."*_D*_H*.mp4");
//	$recorded_list = get_recorded_list($s_pathroot."*.mp4");

$lastdate="";
$lasthour="";
foreach ($recorded_list as $player) {
	$date =	$player['date'];
	$hour = $player['hour'];
	if($lastdate != $date){
		if($lastdate != ""){
			echo "</table>";
			echo "</div>";
			echo "</div>";
		}
		$lastdate=$date;
		$lasthour="";
		echo "<div class=\"date_wrapper\"><a href=\"#\" class=\"date_wrap_toggle\" id=\"".$date."\">Day ".$date."</a></div>";
		echo "<div class=\"date_wrap\" id=\"date_wrap_".$date."\" style=\"display: none;\">";
	}
	
	if($lasthour != $hour){
		if($lasthour != ""){
			echo "</table>";
			echo "</div>";
		}
		$lasthour=$hour;
		echo "<div class=\"hour_wrapper\"><a href=\"#\" class=\"hour_wrap_toggle\" id=\"".$date.$hour."\">Hour ".$hour."</a></div>";
		echo "<div class=\"hour_wrap\" id=\"hour_wrap_".$date.$hour."\" style=\"display: none;\">";
		echo "<table>";
		echo "<tr>";
		echo "<th>Hour</th>";
		echo "<th>Filename</th>";
		echo "<th>&nbsp;</th>";
		echo "<th>&nbsp;</th>";
		echo "</tr>";
		
	}	
	
	echo "<tr>";
//	echo "<td>".$player['year']."-".$player['month']."-".$player['day']."</td>";
	echo "<td>".$player['hour'].":".$player['min'].",".$player['sec']."</td>";
	echo "<td>".$player['name']."</td>";
//	echo "<td>".$player['versionValue']."</td>";
//	echo "<td><a href=\"".$player['filename']."\">".$player['name']."</a></td>";
	echo "<td>";
	echo "	<form action=\"save_mp4.php\" method=\"get\" >";
	echo "		<input type=\"hidden\" name=\"filename\" value=\"".$player['filename']."\" />";
	echo "		<button type=\"submit\" value=\"Download\">Download</button>";
	echo "	</form>";	
	echo "</td>";
	echo "<td>";
	
	echo "	<form action=\"#\" method=\"get\" onsubmit=\"return false;\">";
	echo "		<input type=\"hidden\" name=\"filename\" value=\"".$player['filename']."\" />";
	echo "		<button type=\"submit\" value=\"Play\" onclick=\"write_html5('".$player['filename']."');\">Play</button>";
	echo "	</form>";
	
//	echo "		<button value=\"Play\" onclick=\"write_html5('".$player['filename']."');\">Play</button>";
//	echo "<a href=\"#\" onclick=\"play_html5('".$player['filename']."');\">Play</a>";
	echo "</td>";	
	echo "</tr>";

}
if($lasthour != ""){
	echo "</table>";
	echo "</div>";
}
if($lastdate != ""){
	echo "</div>";
}
?>
</div>

<div style="position:absolute;width:50%;left:50%;top:15%;overflow:auto;">
	<div id="divx" style="background-color:transparent;">
		<!--video id="record_player" controls="controls" poster="splash.jpg" width="800" height="360" autostart="true" AUTOPLAY="true"  preload="none">
		</video-->	
	</div>
</div>

</div>



</body>
</html>
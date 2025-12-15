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
		
</style>
<link rel="shortcut icon" href="favicon.ico" type="image/x-icon"/>
<link rel="icon" href="favicon.ico" type="image/ico"/>
<title>videoWall - Gestione Comandi</title>
<script language=JavaScript src="js/jquery/jquery-1.7.1.min.js"></script>
<script type="text/javascript" src="js/jquery/jquery-ui-1.8.21.custom.min.js"></script>
<SCRIPT language=JavaScript src="js/util.js"></SCRIPT>
<script language=JavaScript>
var document_root="<? echo $host ?>";
var config4row=4;

function init(){
	$.ajax({
		type: "GET",
		url: "unitinfo",
		dataType: "xml",
		timeout: 2000,
		success: function(xml) {			
			addInfoToPage(xml);
		}
	});   
}


function addInfoToPage(doc){
   if((doc == null)||(doc == undefined))
      return;
	try{

		$("module", doc).each(function(){
			var type = "";
			if(!$("type", this).is(null))
				type = $("type", this).text();
			else return;
			if(type != 'controller')
				return;
			
			//si procede con la costruzione della tabella delle configurazioni
			var index=0;
			if($("command", this).length > 0){
				var n_config = $("command", this).length;				
				
				
	//			var n_rows = n_config / config4row + ((n_config % config4row) > 0 ? 1 : 0);
				var n_rows = Math.ceil(n_config / config4row);
				var n_cols = config4row;
	//			var h_bottone = Math.ceil(viewport_height / n_rows) - 40;
	//			var w_bottone = Math.ceil(viewport_width / n_cols) - 40;
				
	//			var w_bottone = 205;
				var w_bottone = 180;
	//			var h_bottone = 126;
				var h_bottone = 180;
				
				
	//			alert(viewport_width + " - "+w_bottone);
				
				var html="<tr >";
				html+="<td width='50%' >&nbsp;</td>";
				$("command", this).each(function(){
					if((index>0)&&(index%config4row)==0){
						html+="<td width='50%' >&nbsp;</td>";
						html+="</tr><tr>";
						html+="<td width='50%' >&nbsp;</td>";
					}
						
					var id = "";
					if(!$("[id]", this).is(null))
						id = $(this).attr("id");
					var img = "";
					if(!$("[img]", this).is(null))
						img = $(this).attr("img");	
					var desc = "";
					if(!$("[title]", this).is(null))
						desc = $(this).attr("title");											
					var alert = "";
					if(!$("[alert]", this).is(null))
						alert = $(this).attr("alert");					
					
	
					html+="<td align='center' widthxx='"+Math.ceil(100 / config4row)+"%' >";
					html +="<div  id='div_config_"+id+"' widthxx='0%' widthzz='"+Math.ceil(100 / config4row)+"%' >";							
					
												
					html +="<a class='button_blue_small' width='0%' height='0%'  NAME='layout_config' href='#' id='config_"+id+"'  configid='"+id+"' >";					
					
					html +="<table width='0%' height='0%' cellspacing='0' cellpadding='0' border='0' style='cursor:hand;' onclick='javascript:CallCommand(\""+id+"\", \""+desc+"\", \""+escape(alert)+"\");'>";
					html +="	<tr >";
					html +="		<td class='top_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>";
					html +="		<td class='top_border' colspan='4'><img  src='img/trasparente.gif' border='0'  height='7'/></td>";
					html +="		<td class='top_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>";
					html +="	</tr>";
					html +="	<tr >";
					html +="		<td class='middle_left_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>";
					html +="		<td class='middle_cell' width='0%'><img  src='img/trasparente.gif' width='1px' height='"+h_bottone+"px' border='0' align='middle'/></td>";
					
					if(img!=""){
						html +="		<td class='middle_cell'  height='"+h_bottone+"px' colspan='2' style='margin:0px;padding:0px;vertical-align:center;'>";
						html +="			<table width='100%' height='"+h_bottone+"px' cellspacing='0' cellpadding='0' border='0'>";
						html +="				<tr >";				
						html +="					<td class='middle_cell' width='100%' align='center' style='margin:0px;padding:0px;vertical-align:bottom;'>";
						if(desc!=""){
							html +="		"+desc.replace(/\s/g,'&nbsp;');
						}else{
							html +="		Comando&nbsp;n.&nbsp;"+(index+1);
						}					
						html +="					</td>";
						html +="				</tr>";	
						html +="				<tr >";				
						html +="					<td class='middle_cell' width='100%' align='center' style='margin:0px;padding:0px;vertical-align:top;'>";
						html +="						<img  src='"+img+"' widthzz='"+(w_bottone-40)+"px' heightz='"+(h_bottone-40)+"px'  border='0'  align='middle'/>";					
						html +="					</td>";
						html +="				</tr>";								
						html +="			</table>";	
						html +="		</td>";						
					}else{
						html +="		<td class='middle_cell' width='100%' height='"+h_bottone+"px'  colspan='2' align='center' style='cursor: hand;'>";
						if(desc!=""){
							html +="&nbsp;"+desc.replace(/\s/g,'&nbsp;');
						}else{
							html +="&nbsp;Comando&nbsp;n.&nbsp;"+(index+1);
						}	
						html +="</td>";
					}

					html +="		<td class='middle_cell' width='0%'><img  src='img/trasparente.gif' width='1px' height='"+h_bottone+"px' border='0' align='middle'/></td>";
					html +="		<td class='middle_right_border'><img  src='img/trasparente.gif' border='0' width='7'/></td>";
					html +="	</tr>";
					html +="	<tr >";
					html +="		<td class='bottom_left_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>";
					html +="		<td class='bottom_border' colspan='4'><img  src='img/trasparente.gif' border='0' width='"+(w_bottone)+"'  height='7'/></td>";
					html +="		<td class='bottom_right_border'><img  src='img/trasparente.gif' border='0' width='7' height='7'/></td>";
					html +="	</tr>";
					html +="</table>";					
					html +="</a>";	
										
									
					html +="</div  >";					
					
					html +="</td>";
										
					index++;
				});
				html+="<td width='50%' >&nbsp;</td>";
				html+="</tr>";
				$("#layout_config_table").html(html);
						
			}
		});
		
	


	}catch(ex){
	  alertBox("Gestione Comandi", "eccezione in addInfoToPage = "+ex.description);
	}
}

function CallCommand(id, title, alert_escaped){
	var alt= unescape(alert_escaped);
   confirmBox(title, 
   			  alt, 
   			  "Continua", 
   			  function() {
					$.ajax({
						type: "GET",
						url: "command?id="+id,
						dataType: "xml",
						timeout: 30000,
						success: function(xml) {
							if($("result", xml).text()!="1")
								alertBox(title, "Si e' verificato un errore: " + $("error", xml).text());	   				
							else
								alertBox(title, "Comando eseguito con successo"); 				
						},
						error: function(){
							alertBox(title, "Si e' verificato un errore");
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

</script>
</head>
<body class="newpopup_body" leftmargin=0 topmargin=0 scroll=auto >
	<table class="newpopup_table" id="title_table" width="100%" border="0" cellspacing="0" cellpadding="2">
		<tr>	
			<td style="vertical-align:middle;" colspan="1" align="right">
				<a href="#" onclick="javascript:GoTo('admin.php');" style="color: #202020;  text-decoration: none;">&nbsp;&nbsp;</a><img  src="img/logoTECH.png"  border="0"   align="middle"/>&nbsp;&nbsp;&nbsp;											
			</td>
			<td style="vertical-align:middle;width:100%;" align="center"><font class="titolo">Gestione Comandi di Emergenza</font></td>		
		</tr>
	</table>	
	
	<table class="newpopup_table" id="layout_config_table" width="100%" border="0" cellspacing="2" cellpadding="2">
		<tr><td>Nessun comando trovato in configurazione</td></tr>
	</table>	

	<?php include("alert.htm"); ?>
	
	<form name="formGoto" id="formGoto" style="visibility:hidden" method="GET" action="">
<?if($noKeyboard == TRUE) {?>
		<input type="hidden" name="noKeyboard"  id="noKeyboard" value="1" />
<?}?>	
	</form>	
	<form name="formCommand" id="formCommand" style="visibility:hidden" method="GET" target="frame_risultato" action="">
	</form>			
	<iframe id="frame_risultato" name="frame_risultato" src="" style="visibility:hidden" width="0" height="0"
		scrolling="no" frameborder="0" marginwidth="0" marginheight="0" align="middle">
	</iframe>		
<script>
<!--
   init();
-->
</script>
</body>
</html>

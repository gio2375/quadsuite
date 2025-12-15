<?php
include 'definizioni.php';


$sdp=$_GET["sdp"];
$sdp_contents="";

//restituisco errore se alcuni parametri fondamentali mancano
$error_msg="errore sconosciuto";
$bError=true;


if ( isset($sdp)) {
	$file = $STATUS_DIR . "/" . $sdp;
	$error_msg="file= ".$file;
	// legge il file
	$size = 0;
	if ( file_exists($file) ) {
		$size = filesize ($file);
	}
	else{
		$error_msg="il file non esiste [$file]";
	}
	if ($size > 0) {
		$fp = @fopen($file, "r");
		if ($fp !== false) {
			$bError=false;
			$error_msg="ho aperto il file ".$file;
//			header ("Content-type: application/sdp");

			$sdp_contents = fread ($fp, $size);
			fclose($fp);
			
			$error_msg="contenuto= ".$sdp_contents;
			
		}else{
			$error_msg="errore nell'apertura del file [$file]";
		}
	}else{
		$error_msg="il file e' vuoto [$file]";
	}		
}else{
	$error_msg="parametro sdp non specificato";
}


if ($bError){
	header ("Content-type: text/xml");
	//dare msg di errore
	echo "<?xml version='1.0' encoding='UTF-8' standalone='no'?>\r\n";
	echo "<error>";
	echo "<message>".$error_msg."</message>";
	echo "</error>";
	return;
}
else{
	header ("Content-type: application/sdp");
	echo "".$sdp_contents;
	return;
}
?>
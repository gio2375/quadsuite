<?php


// recupera i parametri
$dirpath="";
if (!isset($_GET['dir'])) {
	if (!isset($_POST['dir'])) {
		die("parametro [dir] non specificato");
	}else
		$dirpath=$_POST["dir"];
}else
	$dirpath=$_GET["dir"];
$realpath = realpath($dirpath);
$parent = dirname($realpath);



$filter="*.*";
if (!isset($_GET['filter'])) {
	if (!isset($_POST['filter'])) {
		die("parametro [filter] non specificato");
	}else
		$filter=$_POST["filter"];
}else
	$filter=$_GET["filter"];

$zipname="zip_". date("Ymdhis");
if (isset($_GET['zipname'])) 
	$zipname=$_GET["zipname"];
else if (isset($_POST['zipname'])) 
	$zipname=$_POST["zipname"];
if($zipname=="")
	$zipname="zip_". date("Ymdhis");
$pos = strpos($zipname, ".zip");
if ($pos === false)
	$zipname=$zipname.".zip";
	
	

if(!file_exists ( $dirpath )){
	die("Directory ".$dirpath." not found");
}
$result = "";
if(is_dir($dirpath)){
	$zippath=$dirpath.$zipname;
//	$zippath=$dirpath.$zipname.".zip";
//	$zippath=$zipname.".zip";
    $zip = new ZipArchive;
    $zip->open($zippath, ZipArchive::CREATE);

	$file_filter=$dirpath.$filter;
	// crea l'array con i vari files
	$file_filter_list = glob($file_filter);
	foreach ($file_filter_list as $item) {
        if ($item != $zippath) {
            $zip->addFile($item, basename($item));
        }
	}
    $zip->close();
	
	header('Content-Type: application/zip');
	header('Content-Disposition: attachment; filename="'.$zipname.'"');
	header('Content-Length: ' . filesize($zippath));
	
	flush();
	readfile($zippath);
	// delete file
	unlink($zippath);	
}else{
	die("missing directory");
}


?>
<?php

include 'Funzioni.php';

function build_packageinfo_from_filename2($filename)
{
	// costruisce un pacchetto
	$package=array();
	
	// cerca il nome
	$pos = strpos($filename, "-setup-");
	if ($pos === false) {
		return $package;
	}
	$name = substr($filename, 0, $pos);
	
	// cerca la versione
	$tmp = substr($filename, $pos + 7);
	// la versione sta tra -setup- e l'estensione del file, l'estensione
	// puo' essere .sh o .bin o .zip o .exe
        $ext = ".sh";
        $pos = strpos($tmp, $ext);
        if ($pos === false) {
                $ext = ".bin";
                $pos = strpos($tmp, $ext);
                if ($pos === false) {
                        $ext = ".zip";
                        $pos = strpos($tmp, $ext);
                        if ($pos === false) {
                                $ext = ".pkg";
                                $pos = strpos($tmp, $ext);
                                if ($pos === false) {
                                        $ext = ".md5";
                                        $pos = strpos($tmp, $ext);
                                        if ($pos === false) {
                                                $ext = ".ver";
                                                $pos = strpos($tmp, $ext);
                                                if ($pos === false) {
													$ext = ".exe";
													$pos = strpos($tmp, $ext);
													if ($pos === false) {
															return $package;
													}
                                                }
                                        }
                                }
                        }
                }
        }


	$version = substr($tmp, 0, $pos);

	$package['name'] = $name;
	$package['version'] = $version;	
	$package['filename'] = $filename;
	$package['ext'] = $ext;

	return $package;
}

function get_latest_package($path, $packagename, $actual_version)
{
	$version_dir=VERSION_DIR;
	$package_dir=$version_dir.$path;
	$package_path="";
	$latest_package=NULL;
	// crea l'array con i vari pacchetti
	$packages=array();
	//echo "Apre $package_dir<br>";
	// scorre la directory cercando i pacchetti
	$dir = @opendir($package_dir);
	if ($dir === false) {
		return $packages;
	}
	while ( ($file = readdir($dir)) !== false) {
		$package = build_packageinfo_from_filename($file);
		//print_r($package);
		if ( !isset($package['name']) || ($package['name'] <> $packagename) || !isset($package['version']) || !isset($package['ext']) ) {
			//echo $file."<br>";
			continue;
		} 
		$name = $package['name']; 
		$ext = $package['ext']; 
		$key = $name.$ext;
		$version = $package['version'];
		
		//echo $version." - ";
		
		if ( vers_compare($version, $actual_version) <= 0 ) {
			// la versione di questo pacchetto
			// e' piu' vecchia o uguale di quello attuale
			echo $version." + vecchia di ".$actual_version." - ";
			continue;
		}		
		// controlla se aveva gia' trovato un package con lo stesso
		// nome
		$prev_package = $packages[$key];
		if ( isset($prev_package) ) {
			// cofronta le versioni
			$prev_version = $prev_package['version'];
			if ( vers_compare($version, $prev_version) < 0 ) {
				// la versione di questo pacchetto
				// e' piu' vecchia di quello precedente
				echo $version." + vecchia di ".$prev_version." - ";
				continue;
			}
		} 	
		// inserisce nell'array
		$packages[$key] = $package;
		$latest_package=$package;
		$package_path=$package_dir."/".$package['filename'];
	}  
	closedir($dir);

	return $latest_package;
}




// recupera i parametri
if (!isset($_GET['path'])) {
	die("parametro [path] non specificato");
}
$path=$_GET["path"];
if (!isset($_GET['name'])) {
	die("parametro [name] non specificato");
}
$packagename=$_GET["name"];
$actual_version="0";
if (isset($_GET['version'])) {
	$actual_version=$_GET["version"];
}
$download_url="http://" . $_SERVER['SERVER_NAME'] . "/get_package.php?path=" . $path . "&filename=";

// recupera la lista dei pacchetti
$latest_package = get_latest_package($path, $packagename, $actual_version);

if (!isset($latest_package)) {
	die("Nessun aggiornamento disponibile");
//	die;
}

// imposta il content type
header ("Content-type: application/binary");
header("Content-Disposition: attachment; filename=".$latest_package['filename']);
$version_dir=VERSION_DIR;
$package_file=$version_dir.$path."/".$latest_package['filename'];
$fp = @fopen($package_file, "rb");
if ($fp === false) {
	die;
}
while (!feof($fp)) {
	// leggo 128 KB alla volta
	$buffer = fread($fp, 128 * 1024);
	echo $buffer;
}
fclose($fp);


?>

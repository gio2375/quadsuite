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
	// crea l'array con i vari pacchetti
	$packages=array();
	//echo "Apre $package_dir<br>";
	// scorre la directory cercando i pacchetti
	$dir = @opendir($package_dir);
	if ($dir === false) {
		return $packages;
	}
	while ( ($file = readdir($dir)) !== false) {
		$package = build_packageinfo_from_filename2($file);
		//print_r($package);
		if ( !isset($package['name']) || ($package['name'] <> $packagename) || !isset($package['version']) || !isset($package['ext']) ) {
			//echo $file."<br>";
			continue;
		} 
		$name = $package['name']; 
		$ext = $package['ext']; 
		$key = $name.$ext;
		// controlla se aveva gia' trovato un package con lo stesso
		// nome
		$prev_package = $packages[$key];
		if ( isset($prev_package) ) {
			// cofronta le versioni
			$prev_version = $prev_package['version'];
			$version = $package['version'];
			if ( vers_compare($version, $prev_version) < 0 ) {
				// la versione di questo pacchetto
				// e' piu' vecchia di quello precedente
				continue;
			}
		} 	
		// inserisce nell'array
		$packages[$key] = $package;
	}  
	closedir($dir);

	return $packages;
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
$packages = get_latest_package($path, $packagename, $actual_version);




// scrive l'xml
header ("Content-type: text/xml");

echo "<?xml version='1.0' encoding='utf-8' ?>\r\n";
echo "<package_list>\r\n";
foreach ($packages as $package) {
	if ($package['name'] == $packagename) {
		echo "  <package>\r\n";
		echo "    <name>".$package['name']."</name>\r\n";
		echo "    <version>".$package['version']."</version>\r\n";
		echo "    <filename>".$package['filename']."</filename>\r\n";
		echo "    <ext>".$package['ext']."</ext>\r\n";
		echo "    <url>".$download_url.$package['filename']."</url>\r\n";
		echo "  </package>\r\n";
	}
}
echo "</package_list>\r\n";
?>

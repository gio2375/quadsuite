<?
include 'Definizioni.php';


function vers_part_compare($part1, $part2)
{
	$cmp = 0;
	if (is_numeric($part1) && is_numeric($part2)) {
		$i1 = intval($part1);
		$i2 = intval($part2);
		$cmp = $i1 - $i2;
	} else {
		$cmp = strcmp($part1, $part2);
	}
	//echo "Confrontato '".$part1."' con '".$part2."' --> ".$cmp."<br>";
	return $cmp;
}

function vers_compare($version1, $version2)
{
	if (strcmp($version1, $version2) == 0) {
		return 0;
	}
	// separa in major, minor, subminor, ecc.
	list($major1, $minor1, $subminor1, $subsubminor1) = explode(".", $version1);
	list($major2, $minor2, $subminor2, $subsubminor2) = explode(".", $version2);
	
	$cmp = vers_part_compare($major1, $major2);
	if ( $cmp != 0) {
		return $cmp;
	}
	$cmp = vers_part_compare($minor1, $minor2);
	if ( $cmp != 0) {
		return $cmp;
	}
	$cmp = vers_part_compare($subminor1, $subminor2);
	if ( $cmp != 0) {
		return $cmp;
	}
	$cmp = vers_part_compare($subsubminor1, $subsubminor2);
	if ( $cmp != 0) {
		return $cmp;
	}
	// se si arriva qui sono identici
	return 0;
}

function build_packageinfo_from_filename($filename)
{
	// costruisce un pacchetto
	$package=array();
	
	// cerca il nome
	$pos = strpos($filename, "-inst-");
	if ($pos === false) {
		return $package;
	}
	$name = substr($filename, 0, $pos);
	
	// cerca la versione
	$tmp = substr($filename, $pos + 6);
	// la versione sta tra -inst- e l'estensione del file, l'estensione
	// puo' essere .sh o .bin o .zip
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


function get_package_list($path, $hostname)
{
	// per adesso hostname viene ignorato
	$version_dir=VERSION_DIR;
	$package_dir=$version_dir.$path;
	// crea l'array con i vari pacchetti
	$packages=array();
	//echo "Apre $package_dir<br>";
	// scorre la directory cercando i paccheti
	$dir = @opendir($package_dir);
	if ($dir === false) {
		return $packages;
	}
	while ( ($file = readdir($dir)) !== false) { 
		$package = build_packageinfo_from_filename($file);
		//print_r($package);
		if ( !isset($package['name']) || !isset($package['version']) || !isset($package['ext']) ) {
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
			//if ( strcmp($version, $prev_version) < 0) {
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
?>

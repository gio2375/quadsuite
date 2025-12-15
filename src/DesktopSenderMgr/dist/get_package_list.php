<?php

include 'Funzioni.php';

// recupera i parametri
$path=$_GET["path"];
$hostname=$_GET["hostname"];
$html=$_GET["html"];

// recupera la lista dei pacchetti
$packages = get_package_list($path, $hostname);

if ($html == "1") {
	foreach ($packages as $package) {
		print_r($package);
		echo "<br>";
	}
	return;
}


// scrive l'xml
header ("Content-type: text/xml");

echo "<?xml version='1.0' encoding='utf-8' ?>\r\n";
echo "<package_list>\r\n";
foreach ($packages as $package) {
	echo "  <package>\r\n";
	echo "    <name>".$package['name']."</name>";
	echo "    <version>".$package['version']."</version>";
	echo "    <filename>".$package['filename']."</filename>";
	echo "    <ext>".$package['ext']."</ext>";
	echo "  </package>\r\n";
}
echo "</package_list>\r\n";
?>

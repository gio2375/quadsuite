<?
	include 'Definizioni.php';
//	include 'TlabConfig.inc.php';
//	include 'FunzioniEmbedVideo.php';


	//-------------------------------------------------------------------------------
	// apre un file eventualmente	 ripristinando un file temporaneo la cui estensone
	// termina con il '~'
	//-------------------------------------------------------------------------------
	function fopen_bk($f_name, $mode)
	{
		if (@stat($f_name) == FALSE){
			//il file non esiste, si ripristina a partire dal backup
			$f_name_bk = "$f_name~";
			@rename($f_name_bk, $f_name);
		}

		$fp = @fopen($f_name, $mode);
		return $fp;
	}

	//-------------------------------------------------------------------------------
	// Apre un url e ne legge il contenuto
	//-------------------------------------------------------------------------------
	function open_url($url) {
		$res = "";
		$fp = @fopen($url, "r");
		if ($fp === FALSE) {
			return $res;
		}
		while( !feof($fp) ) {
			$line = fgets($fp, 4096);
			$res = $res.$line;
		}
		fclose($fp);
		return $res;
	}

	//-------------------------------------------------------------------------------
	// restituisce true se la stringa e' un numero
	//-------------------------------------------------------------------------------
	function is_number($value)
	{
		$nums = "0123456789";
		for ($i = 0; $i < strlen($value); $i++){
			$char = substr($value, $i, 1 );
			//echo "$i) char = $char<br>";
			if (strchr($nums, $char) == FALSE){
				//echo "Non trovo '$char' in '$nums' <br>";
				return FALSE;
			}
		}
		return TRUE;
	}


	//-------------------------------------------------------------------------------
	// Controlla se il nome contiene caratteri consentiti
	//-------------------------------------------------------------------------------
	function is_valid_name($value)
	{
		$correct_values = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_";
		if (strlen($value) == 0) {
			return FALSE;
		}
		for ($i = 0; $i < strlen($value); $i++){
			$char = substr($value, $i, 1 );
			if ( strchr($correct_values, $char) == FALSE){
				//echo "Non trovo '$char' in '$nums' <br>";
				return FALSE;
			}
		}
		return TRUE;
	}	
 
	
	//-------------------------------------------------------------------------------
	// ritorna TRUE se la directory e' vuota
	//-------------------------------------------------------------------------------
	function dir_is_empty($dir_name)
	{
		$ret_val = TRUE;
		$dir_handle = @opendir($dir_name);
		if ($dir_handle == FALSE) {									
			return $ret_val;
		}

		//scorre la directory
		while ($file = readdir($dir_handle)) {
			$fullname = "$dir_name$file";		
			if ( ($file == "..") || ($file == ".") ) {
				continue;
			}
			$ret_val = FALSE;
			break;
		}
		closedir($dir_handle);
		return $ret_val;
	}


	//-------------------------------------------------------------------------------
	// recupera l'ora e i min dal nome del file della registrazione
	// il nome del file ha la formato del tipo: coder020_D20080407_H173713_N0.mp4
	//-------------------------------------------------------------------------------
	function get_time_recfile($recfile) {
		
		$time =0;
		
		$pos = strpos($recfile, "_H");
		if ($pos === false) {
			return $time;
		}
		
//		$time = (int) substr($recfile, ($pos+2), 4);
		$time = substr($recfile, ($pos+2), 6);
		
		return $time;
	
	}
	//-------------------------------------------------------------------------------
	// recupera l'anno, il mese e il giorno dal nome del file della registrazione
	// il nome del file ha la formato del tipo: coder020_D20080407_H173713_N0.mp4
	//-------------------------------------------------------------------------------
	function get_date_recfile($name) {
		
		$date =0;
		$pos_D = strpos($name, "_D");

		if( ($pos_D == FALSE)  ){
			return $ret_val;
		}
		$start_date = $pos_D + 2;
//		$date = (int) substr($name, $start_date, 8);
		$date = substr($name, $start_date, 8);
		
		return $date;
	}

	function compare_dateValue($b, $a)
	{
		return $a['dateValue'] < $b['dateValue'];
	}	
	
	function build_fileinfo_from_filename($filename)
	{
		// costruisce un pacchetto
		$package=array();
		
		$rectime = get_time_recfile($filename);
		$recdate = get_date_recfile($filename);
		
		// l'ora sono i primi due caratteri
		$hour = substr($rectime, 0, 2);
		// il minuto sono il 3o e 4o carattere
		$min = substr($rectime, 2, 2);
		// dal 5o carattere in poi sta il secondo
		$sec = substr($rectime, 4, 2);
		
		// l'anno sono i primi quattro caratteri
		$year = substr($recdate, 0, 4);
		// il mese sono il 5o e 6o carattere
		$month = substr($recdate, 4, 2);
		// dal 7o carattere in poi sta il giorno
		$day = substr($recdate, 6, 2);	

		$name = pathinfo($filename, PATHINFO_BASENAME);		
		$ext = pathinfo($filename, PATHINFO_EXTENSION);		

		$package['date'] = $year . "-" . $month . "-" . $day;
		$package['year'] = $year;
		$package['month'] = $month;	
		$package['day'] = $day;	
		$package['hour'] = $hour;	
		$package['min'] = $min;	
		$package['sec'] = $sec;	
		$package['dateValue'] = $recdate . $rectime;
		$package['name'] = $name;
		$package['filename'] = $filename;
		$package['ext'] = $ext;
		return $package;
	}
	
	function get_recorded_list($record_filter)
	{
		$packages=array();
		// crea l'array con i vari files
		$recordedfiles_list = glob($record_filter);
		foreach ($recordedfiles_list as $recordedfile) {
			$setup = build_fileinfo_from_filename($recordedfile);
			if ( isset($setup['name']) && isset($setup['filename']) ) {
				$name = $setup['name']; 

				// inserisce nell'array
				$packages[$name] = $setup;
			} 
		}
		// sort alphabetically by name
		usort($packages, 'compare_dateValue');		

		return $packages;
	}
?>

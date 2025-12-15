<h1>Server di aggiornamento delle versioni</h1>

Questo server fornisce ai clients una lista dei pacchetti che devono
installare, per ogni pacchetto viene fornita anche una versione.

I files da installare sui vari calcolatori devono avere un nome del tipo
<i>package_name</i>-inst-<i>versione</i>.sh. Tali files devono essere copiati
in una sottodirectory di /prd/versionsev/versioni<br>

Nel tool di aggiornamento installato sui calcolatori in itinere e' 
possibile specificare un path in cui cercare 
i files con gli aggiornamenti. Tipicamente tale path e' 
<i>nometronco/nomeapplicazione</i>, in tal modo e' possibile mantenere 
versioni diverse su calcolatori appartenenti a tronchi diversi 
o avere un tronco fittizio per i tests.
Attualmente il suddetto path e' una sottodirectory reale ma cio' non
e' vincolante per il futuro in quanto il server apache potrebbe anche cercare 
i pacchetti in una altro modo (ad es. su un DB) <br>

<br>

La procedura di aggiornamento si svolge in due fasi: <br>
<ol>

<li> 
<h3>Recupero della lista dei pacchetti necessari con le relative 
versioni.</h3>
Il client che desidera fare un aggiornamento apre la pagina 
<i>get_package_list.php</i> passando come parametri <i>path</i> ed 
<i>hostname</i>. 
Tale pagina restituisce una lista in formato xml con i pacchetti che devono
essere installati sul client; per ogni pacchetto sono specificate
la versione ed il nome del file di installazione. <br>
Al momento hostname non viene usato ma in futuro potrebbe
essere auspicabile fare una selezione dei pacchetti da installare anche in
base all'hostname. <br>
Il client confronta la lista ricevuta con i pacchetti
locali ed in seguito decide se eseguire il download delle nuove versioni
di software.<br>
<br>

<li>
<h3>Download delle nuove versioni.</h3>
Qualora sia necessario eseguire il download di una nuova versione il client
apre la pagina <i>get_package.php</i> passando come parametri <i>path</i> e
<i>filename</i>, dove filename e' il nome del file da scaricare (tale nome
viene recuperato dalla lista xml di cui al punto precedente).
Il server web invia il file di installazione desiderato.
</ol>

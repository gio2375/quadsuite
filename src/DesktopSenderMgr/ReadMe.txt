================================================================================
    LIBRERIA MFC: cenni preliminari sul progetto SenderMgr
===============================================================================

La Creazione guidata applicazione ha creato questa applicazione 
SenderMgr.  Questa applicazione non si limita a illustrare 
l'utilizzo di base delle classi MFC (Microsoft Foundation Class), ma 
costituisce anche un punto di partenza per la scrittura di un'applicazione.

Questo file contiene un riepilogo del contenuto di ciascun file che fa parte 
dell'applicazione SenderMgr.

SenderMgr.vcproj
    File di progetto principale per i progetti VC++ generati tramite una 
    Creazione guidata applicazione.
    Contiene informazioni sulla versione di Visual C++ che ha generato il file e
    informazioni sulle piattaforme, le configurazioni e le caratteristiche del 
    progetto selezionate con la Creazione guidata applicazione.

SenderMgr.h
    File di intestazione principale dell'applicazione.  Include altre
    intestazioni specifiche del progetto (incluso il file Resource.h) e 
    dichiara la classe di applicazioni CSenderMgrApp.

SenderMgr.cpp
    File di origine principale dell'applicazione che include la classe di
    applicazioni CSenderMgrApp.

SenderMgr.rc
    Elenco di tutte le risorse Microsoft Windows utilizzate dal
    programma.  Include le icone, le bitmap e i cursori memorizzati
    nella sottodirectory RES.  Questo file può essere modificato direttamente
    in Microsoft Visual C++. Le risorse del progetto si trovano in 
    1040.

res\SenderMgr.ico
    File di icona, utilizzato come icona dell'applicazione.  Questa
    icona è inclusa dal file di risorse principale SenderMgr.rc.

res\SenderMgr.rc2
    File contenente le risorse che non vengono modificate
    da Microsoft Visual C++. Inserire in questo file tutte le risorse non 
    modificabili dall'editor di risorse.


/////////////////////////////////////////////////////////////////////////////

Viene creata automaticamente una classe di finestra di dialogo:

SenderMgrDlg.h, SenderMgrDlg.cpp - la finestra di dialogo
    File contenenti la classe CSenderMgrDlg.  Questa classe definisce
    il comportamento della finestra di dialogo principale dell'applicazione.  
    Il modello della finestra di dialogo si trova in SenderMgr.rc, 
    che può essere modificato in Microsoft Visual C++.


/////////////////////////////////////////////////////////////////////////////

Funzionalità aggiuntive:

Controlli ActiveX
    L'applicazione include il supporto per l'utilizzo dei controlli ActiveX.

/////////////////////////////////////////////////////////////////////////////

Altri file standard:

StdAfx.h, StdAfx.cpp
    File utilizzati per compilare un file di intestazione precompilato (PCH)
    denominato SenderMgr.pch e un file dei tipi precompilato 
    denominato StdAfx.obj.

Resource.h
    File di intestazione standard che definisce i nuovi ID risorse.
    Questo file viene letto e aggiornato da Microsoft Visual C++.

SenderMgr.manifest
	File manifesto dell'applicazione utilizzati da Windows XP per 
        descrivere la dipendenza di un'applicazione da versioni specifiche di 
        assembly side-by-side. Queste informazioni vengono utilizzate dal 
        caricatore per caricare l'assembly appropriato dall'Assembly Cache o
	l'assembly privato dall'applicazione. Il manifesto dell'applicazione 
        può essere incluso per la ridistribuzione come file manifesto esterno 
        installato nella stessa cartella dell'eseguibile dell'applicazione 
        oppure può essere incluso nell'eseguibile sotto forma di risorsa.
/////////////////////////////////////////////////////////////////////////////

Altre note:

Nella Creazione guidata applicazione viene utilizzato "TODO:" per indicare le 
parti del codice sorgente in cui è opportuno effettuare aggiunte o 
personalizzazioni.

Se l'applicazione utilizza MFC in una DLL condivisa, sarà necessario
ridistribuire le DLL MFC. Se la lingua dell'applicazione è diversa
dalla lingua delle impostazioni locali del sistema operativo, sarà necessario
ridistribuire anche le corrispondenti risorse localizzate MFC90XXX.DLL.
Per ulteriori informazioni su questi due argomenti, vedere la sezione sulla
ridistribuzione delle applicazioni Visual C++ nella documentazione MSDN.

/////////////////////////////////////////////////////////////////////////////

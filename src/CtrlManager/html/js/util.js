function ResizeTo(width, height)
{
   try
   {
      if(opener != undefined)
      {
         window.resizeTo(width, height);
      }
      else if(window.dialogHeight != undefined)
      {
         var app = window.dialogHeight.split("px");
         window.dialogHeight = height + "px";
         window.dialogWidth = width + "px";
      }
      else 
      {
         window.resizeTo(width, height);
      }
   }
   catch(e)
   {
      window.resizeTo(width, height);
   }
}

function loadXmlFromURL(url)
{
   var obj = loadURL(url, "GET", "", false, "");
   xdoc = obj.responseXML;
   obj=null;
   return xdoc;
}
function loadXmlFromURLPost(url,data)
{
   var obj = loadURL(url, "POST", data, false, "");
   xdoc = obj.responseXML;
   obj=null;
   return xdoc;
}


function createXML(tagRoot)
{
   var xmlDoc = null;
   if(document.implementation && document.implementation.createDocument)
   {
      xmlDoc = document.implementation.createDocument("", tagRoot, null);
   }
   else if(window.ActiveXObject)
   {
      xmlDoc = new ActiveXObject('Microsoft.XMLDOM');
      xmlDoc.loadXML("<" + tagRoot + "/>");
   }
   else 
   {
      alert('Your browser can\'t handle this script');
      return null;
   }
   return xmlDoc;
}


function transformXmlXsl(DOMXml, urlXsl, HTMLObj)
{
   var result = "";
   try
   {
      if(window.ActiveXObject)
      {
         var DOMXsl = loadXmlFromURL(urlXsl);
         if(DOMXsl.xml != "") result = DOMXml.transformNode(DOMXsl);  
//alert(result);               
         HTMLObj.innerHTML = result;
      }
      else if(XSLTProcessor)
      {
         var processor = new XSLTProcessor();
         if(window.XMLHttpRequest)
         {
            xmlhttp = new XMLHttpRequest();
            xmlhttp.onreadystatechange = function()
            {
               if(this.readyState == 4)
               {
                  eval(codeSource);
               }
            }
            xmlhttp.open("GET", urlXsl, false);
            xmlhttp.send(null);
         }
//alert(xmlhttp);         
//alert(xmlhttp.responseXML);         
         processor.importStylesheet(xmlhttp.responseXML);
         result = processor.transformToFragment(DOMXml, document);
         HTMLObj.innerHTML = "";       
         HTMLObj.appendChild(result);
      }
   }
   catch(e)
   {
      alert(e.message);
   }
   return result;
}

function loadURL(Url, method, Args, asinc, callback)
{
   var xmlhttp = null;
   try
   {
      if((Url == undefined)||(Url == null)) return null;
      if((Args == undefined)||(Args == null)) Args = "";
      if((callback == undefined)||(callback == null)) callback = "";
      if(asinc == undefined) asinc = false;
      var hasQuestionMark = false;
      hasQuestionMark = ((Url.indexOf('?')!=-1) || (Args.indexOf('?')!=-1));

      if(window.XMLHttpRequest){
         xmlhttp = new XMLHttpRequest();
//         xmlhttp.setRequestHeader("Cache-Control","no-cache");
      }
      // code for IE
      else if(window.ActiveXObject){
         xmlhttp = new ActiveXObject("Microsoft.XMLHTTP");
      }
      else{
         return xmlhttp;
      }

      if(xmlhttp){
         xmlhttp.onreadystatechange = function(){
            if(xmlhttp.readyState == 4){
               if(callback != ""){
                  eval(callback);
                  xmlhttp = null;
               }
            }
         }
         if(method == "GET"){
            xmlhttp.open("GET", Url + (hasQuestionMark ? "" : "?") + Args, asinc);
            xmlhttp.send(null);
         }
         else{
            xmlhttp.open(method, Url, asinc);
            xmlhttp.setRequestHeader("Content-Type","application/x-www-form-urlencoded");  
//            xmlhttp.setRequestHeader("Content-Type","text/xml");       
            xmlhttp.send(Args);
         }
      }
   }
   catch(e)
   {
//   	alert("exception on loadURL["+Url+"]["+method+"]["+Args+"]["+asinc+"]: "+e)
   }
   return xmlhttp;
}

function loadURL_2param(Url, method, Args, asinc, callback, param2)
{
   var xmlhttp = null;
   try
   {
      if((Url == undefined)||(Url == null)) return null;
      if((Args == undefined)||(Args == null)) Args = "";
      if((callback == undefined)||(callback == null)) callback = "";
      if(asinc == undefined) asinc = false;
      var hasQuestionMark = false;
      hasQuestionMark = ((Url.indexOf('?')!=-1) || (Args.indexOf('?')!=-1));

      if(window.XMLHttpRequest){
         xmlhttp = new XMLHttpRequest();
      }
      // code for IE
      else if(window.ActiveXObject){
         xmlhttp = new ActiveXObject("Microsoft.XMLHTTP");
      }
      else{
         return xmlhttp;
      }

      if(xmlhttp){
         xmlhttp.onreadystatechange = function(){
            if(xmlhttp.readyState == 4){
               if(callback != ""){
                  if(param2!='')
                     callback=callback.replace('?', 'param2');
                  eval(callback);
                  xmlhttp = null;
               }
            }
         }
         if(method == "GET"){
            xmlhttp.open("GET", Url + (hasQuestionMark ? "" : "?") + Args, asinc);
            xmlhttp.send(null);
         }
         else{
            xmlhttp.open(method, Url, asinc);
            xmlhttp.setRequestHeader("Content-Type","application/x-www-form-urlencoded");
            xmlhttp.send(Args);
         }
      }
   }
   catch(e)
   {
   }
   return xmlhttp;
}

function loadURL_new(Url, method, Args, asinc, codeSource)
{
   var xmlhttp = null;
   try
   {
      if(codeSource == undefined) codeSource = "";
      if(asinc == undefined) asinc = false;
      if(window.XMLHttpRequest)
      {
         xmlhttp = new XMLHttpRequest();
         xmlhttp.onreadystatechange = function()
         {
            if(this.readyState == 4)
            {
               eval(codeSource);
            }
         }
         if(method == "GET")
         {
            xmlhttp.open("GET", Url + "?" + Args, asinc);
            xmlhttp.send(null);
         }
         else
         {
            xmlhttp.open(method, Url, asinc);
            xmlhttp.setRequestHeader("Content-Type","application/x-www-form-urlencoded");
            xmlhttp.send(Args);
         }
      }
      // code for IE
      else if(window.ActiveXObject)
      {
         xmlhttp = new ActiveXObject("Microsoft.XMLHTTP");
         if(xmlhttp)
         {
            xmlhttp.onreadystatechange = function()
            {
               if(xmlhttp.readyState == 4)
               {
                  if(codeSource != "")
                  {
                     eval(codeSource);
                     xmlhttp = null;
                  }
               }
            }
            if(method == "GET")
            {
               xmlhttp.Open("GET", Url + "?" + Args, asinc);
               xmlhttp.send(null);
            }
            else
            {
               xmlhttp.Open(method, Url, asinc);
               xmlhttp.setRequestHeader("Content-Type","application/x-www-form-urlencoded");
               xmlhttp.send(Args);
            }
         }
      }
   }
   catch(e)
   {
   }
   return xmlhttp;
}

function removeAllRowsFromTable(table){
   if((table == undefined)||(table.rows == undefined))
      return;
   try{
      for(var i=table.rows.length-1;i>=0;i--){
         table.deleteRow(i);
      }
   }catch(ex){}
}

function addOptionInSelect(document, select, value, text, selected){
   if(document == undefined)
      return null;
   if(select == undefined)
      return null;
   try{
      for(var i=0;i<select.options.length;i++){
         //se l'option ? gi? presente non si inserisce
         if(select.options[i].value == value){
            return;
         }
      }
      var newOption = document.createElement("OPTION");
      newOption.value = value;
      newOption.innerHTML = text;
      select.appendChild(newOption);
      return newOption;
   }catch(ex){}
   return null;
}
function modifyOptionInSelect(select, value, text){
   if(select == undefined)
      return;
   try{
      for(var i=0;i<select.options.length;i++){
         if(select.options[i].value == value){
            select.options[i].text = text;
            break;
         }
      }
   }catch(ex){}
}
function selectOptionInSelect(select, value){
   if(select == undefined)
      return;
   try{
      for(var i=0;i<select.options.length;i++){
         if(select.options[i].value == value){
            select.selectedIndex = i;
            break;
         }
      }
   }catch(ex){}
}

function removeOptionFromSelect(select, value){
   if(select == undefined)
      return;
   try{
      for(var i=0;i<select.options.length;i++){
         if(select.options[i].value == value){
            select.remove(i);
            break;
         }
      }
   }catch(ex){}
}
function removeOptionFromSelectByIndex(select, index){
   if(select == undefined)
      return;
   try{
      if(select.options.length>index)
        select.remove(index);
   }catch(ex){}
}

function removeAllOptionFromSelect(select){
   if(select == undefined)
      return;
   try{
      for(var i=select.options.length-1;i>=0;i--){
         select.remove(i);
      }
   }catch(ex){}
}

// Get the current width of the display window
function findWindowWidth()
{
  return(window.innerWidth ? window.innerWidth : document.documentElement.clientWidth);
}

// Get the current height of the display window
function findWindowHeight()
{
  return(window.innerHeight ? window.innerHeight : document.documentElement.clientHeight);
}

function nascondiDiv(div){
   try{
      if((div!=undefined)&&(div.style!=undefined)&&(div.style.visibility!=undefined))
         div.style.visibility = 'hidden';
   }catch(ex){}
}


/***********************************************************************/
/*****************FUNZIONI COMUNI ALLE PAGINE***************************/
/***********************************************************************/
function GoTo(newpage){
	$("#formGoto").attr("action",newpage);
	$("#formGoto").submit();	
}
function forceRefreshPage(){
	$("#frameAggiornamento")[0].contentWindow.ForceRefresh();
}
function restartRefreshTimer(){
	$("#frameAggiornamento")[0].contentWindow.RestartTimer();
}

function startWaitCursor(){
	try{
		$("#div_attesa").show();
	}catch(ex){
	}
}
function endWaitCursor(){
	try{
		$("#div_attesa").hide();
	}catch(ex){
	}	
}

var alertTimer=null;

$(document).ready(function() {
	try{
		$("#alertBox").dialog({
			autoOpen: false,
			resizable: false,
			modal: true,
			minHeight: 150,
			minWidth: 350,
			maxWidth: 550,
			title: 'Dialog Title'
		});
		
		$("#confirmBox").dialog({
			autoOpen: false,
			resizable: true,
			modal: true,
			minHeight: 250,
			minWidth: 350,
			width: 500,
			maxWidth: 550,
			title: 'Dialog Title',
			buttons: {
				"Ok": function() {
					$( this ).dialog( "close" );
					return true;
				},
				"Annulla": function() {
					$( this ).dialog( "close" );
					return false;
				}
			}		
		});	
		
		$("#userPwdBox").dialog({
			autoOpen: false,
			resizable: true,
			modal: true,
			minHeight: 250,
			minWidth: 500,
			width: 600,
			maxWidth: 650,
			title: 'Dialog Title',
			buttons: {
				"Ok": function() {
					$( this ).dialog( "close" );
					return true;
				},
				"Annulla": function() {
					$( this ).dialog( "close" );
					return false;
				}
			},
			open: function() {
		      $(this).closest('.ui-dialog').find('.ui-dialog-buttonpane button:eq(1)').focus();
		    }
							
		});	
		
	
   							 			
	}catch(ex){
	}

	
});

function alertBox(title, txt, timeout){
	try{
		var t_timeout = 5000;
		if((timeout != undefined)&&(timeout != null))
			t_timeout = timeout;
		$("#alertBox").dialog('option', 'title', title);
		$("#alertBoxTxt").html(txt);
		$("#alertBox").dialog('open');	
		setTimeout(function(){$("#alertBox").dialog("close")}, t_timeout);
	}catch(ex){}	
}

function confirmBox(title, txt, yesBtn, yesCallback, noBtn, noCallback, timeout, minHeight){
	try{
		$("#confirmBox").dialog('option', 'title', title);
		$("#confirmBox").dialog('option', 'minHeight', (minHeight != undefined) ? minHeight : 250);
		$('#confirmBox').dialog({
							    'buttons' : {
							        'ok' : {
									        text: yesBtn,
									        click: function() { $(this).dialog("close"); if(alertTimer!=null) clearTimeout(alertTimer); if(yesCallback != null) yesCallback(); }
							        },
							        'cancel' : {
									        text: noBtn,
									        click: function() { $(this).dialog("close"); if(alertTimer!=null) clearTimeout(alertTimer); if(noCallback != null) noCallback(); }
							        }
							    }
							}); 
/*		
		$("#confirmBox").dialog('option', 'buttons', [
													    {
													        text: yesBtn,
													        click: function() { $(this).dialog("close"); if(alertTimer!=null) clearTimeout(alertTimer); if(yesCallback != null) yesCallback(); }
													    },
													    {
													        text: noBtn,
													        click: function() { $(this).dialog("close"); if(alertTimer!=null) clearTimeout(alertTimer); if(noCallback != null) noCallback(); }
													    },												    
													]
								);
*/								
		
		$("#confirmBoxTxt").html(txt);
		$("#confirmBox").dialog('open');	
		if(timeout != undefined)
			alertTimer = setTimeout(function(){$("#confirmBox").dialog("close");}, timeout);
	}catch(ex){}	
}

function userPwdBox(title, txt, yesBtn, yesCallback, noBtn, noCallback, noKeyboard){
	try{
		$("#userPwdBox").dialog('option', 'title', title);
		

								
		$('#userPwdBox').dialog({
							    'buttons' : {
							        'ok' : {
										text: yesBtn,		
							            click: function() { $(this).dialog("close"); if(yesCallback != null) yesCallback(); }
							        },
							        'cancel' : {
								        text: noBtn,
							            click: function() { $(this).dialog("close"); if(noCallback != null) noCallback(); }
							        }
							    }
							}); 								
								
/*
		$("#userPwdBox").dialog('option', 'buttons', [
													    {
													        text: yesBtn,
													        click: function() { $(this).dialog("close"); if(yesCallback != null) yesCallback(); }
													    },
													    {
													        text: noBtn,
													        click: function() { $(this).dialog("close"); if(noCallback != null) noCallback(); }
													    },												    
													]
								);
*/																
		
		$("#userPwdBoxTxt").html(txt);
		//si sbiancano le vecchie user e password
		$("#userTxt").val("");
		$("#pwdTxt").val("");	
		if(noKeyboard == null){
			// QWERTY Keyboard
			// ********************
			$('#userTxt').keyboard({ layout : 'qwerty',
									 openOn : 'click',
									 acceptValid   : true
									 });					 
		
			// QWERTY Password
			// ********************
			$('#pwdTxt').keyboard({ layout: 'qwerty',
									 openOn : 'focus',
									 acceptValid  : true 
									 });			
		}
		$("#userPwdBox").dialog('open');	

	}catch(ex){alert(ex);}	
}



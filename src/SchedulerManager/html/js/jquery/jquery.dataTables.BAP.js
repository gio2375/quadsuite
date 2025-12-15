jQuery.fn.dataTableExt.oApi.fnFilterOnReturn = function(oSettings)
{
   /*
    * Usage:       $('#example').dataTable().fnFilterOnReturn();
    * Author:      Jon Ranes (www.mvccms.com)
    * License:     GPL v2 or BSD 3 point style
    * Contact:     jranes /AT\ mvccms.com
    */
   var _that = this;
   this.each(
   
   function(i)
   {
      $.fn.dataTableExt.iApiIndex = i;
      var $this = this;
      var anControl = $('input', _that.fnSettings().aanFeatures.f); anControl.unbind('keyup').bind('keypress',
      
      function(e)
      {
         if(e.which == 13)
         {
            $.fn.dataTableExt.iApiIndex = i; _that.fnFilter(anControl.val());
         }
      }
      );
      return this;
   }
   );
   return this;
}


$.fn.dataTableExt.oApi.fnReloadAjax = function(oSettings, sNewSource, fnCallback, bStandingRedraw)
{
   if( typeof sNewSource != 'undefined' && sNewSource != null)
   {
      oSettings.sAjaxSource = sNewSource;
   }
   this.oApi._fnProcessingDisplay(oSettings, true);
   var that = this;
   var iStart = oSettings._iDisplayStart;
   oSettings.fnServerData(oSettings.sAjaxSource,[],
   
   function(json)
   {
   	
   	
      /* Clear the old information from the table */ 
      that.oApi._fnClearTable(oSettings);
      /* Got the data - add it to the table */
      var aaData =(oSettings.sAjaxDataProp !== "") ? that.oApi._fnGetObjectDataFn(oSettings.sAjaxDataProp)(json) : json;
      
      alert(json.aaData)
      for(var i = 0; i < json.aaData.length; i++)
      {
         that.oApi._fnAddData(oSettings, json.aaData[i]);
      }
      oSettings.aiDisplay = oSettings.aiDisplayMaster.slice(); that.fnDraw();
      if( typeof bStandingRedraw != 'undefined' && bStandingRedraw === true)
      {
         oSettings._iDisplayStart = iStart; that.fnDraw(false);
      }
      that.oApi._fnProcessingDisplay(oSettings, false);/* Callback user function - for event handlers etc */
      if( typeof fnCallback == 'function' && fnCallback != null)
      {
         fnCallback(oSettings);
      }
   }
   , oSettings);
}


$.fn.dataTableExt.oApi.fnResizeDataTable = function(oSettings, height, width)
{
	

  height = height/1;
   
   if(height>90){
   width = width/1;
   $(".dataTables_scrollBody", oSettings.nTableWrapper).css("height", height);
   $(".dataTables_scrollBody", oSettings.nTableWrapper).css("width", width );
   $(".dataTables_scrollHead", oSettings.nTableWrapper).css("width", width );
   $(".dataTables_scrollFoot", oSettings.nTableWrapper).css("width", width );
   $(".dataTables_scroll", oSettings.nTableWrapper).css("width", width );
   $(".display", oSettings.nTableWrapper).css("width", width -30);
   $(".defaultTable", oSettings.nTableWrapper).css("width", width );
   $(oSettings.nTableWrapper).css("width", width );
   $(oSettings.nTableWrapper).css("overflow", "hidden");
    oSettings.oScroll.sX = width ;
   oSettings.oScroll.sY = height;
 
   }
   return;
}

$.fn.dataTableExt.oApi.fnAlertFunziona = function(oSettings)
{
   alert("funziona!");
   return;
}

var svgDoc=null;
var svgRoot=null;



function formatNumber(num){
	if(isNaN(num)) return "";
	if(num < 10) return ("0"+num);
	return ""+num;
} 

function getWeekdays(language){
	var weekdays;
	switch (language) { 
		case "it": weekdays = ["Domenica", "Luned\u00EC", "Marted\u00EC", "Mercoled\u00EC", "Gioved\u00EC", "Venerd\u00EC", "Sabato"]; break; 
		case "de": weekdays = ["Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"];  break; 
		case "es": weekdays = ["Domingo", "Lunes", "Martes", "Mi\u00E9rcoles", "Jueves", "Viernes", "S\u00E1bado"];  break; 
		case "fr": weekdays = ["Dimanche", "Lundi", "Mardi", "Mercredi", "Jeudi", "Vendredi", "Samedi"];  break; 
		default: weekdays = ["Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"];  break; 
	}
	return weekdays;
}

function getMonths(language){
	var months;
	switch (language) { 
		case "it": months = ["Gen", "Feb", "Mar", "Apr", "Mag", "Giu", "Lug", "Ago", "Set", "Ott", "Nov", "Dic"]; break;
		case "de": months = ["Jan", "Feb", "M&auml;r", "Apr", "Mai", "Juni", "Juli", "Aug", "Sep", "Okt", "Nov", "Dez"]; break; 
		case "es": months = ["Ene", "Feb", "Mar", "Abr", "Mayo", "Jun", "Jul", "Ago", "Sept", "Oct", "Nov", "Dic"]; break; 
		case "fr": months = ["Jan", "F\u00E9v", "Mars", "Avr", "Mai", "Juin", "Juil", "Ao\u00FBt", "Sept", "Oct", "Nov", "D\u00E9c"]; break; 
		default: months = ["Jan", "Feb", "Mar", "Apr", "May", "June", "July", "Aug", "Sept", "Oct", "Nov", "Dec"]; break; 
	}
	return months;
}

// the clock object
var clock  = new Object();

// initialize clock
clock.initialize = function() {
//	console.log("clock.initialize");
	this["dial"] = "din 41091.4";
	this["hourHand"] = "din 41092.3";
	this["minuteHand"] = "din 41092.3";
	this["secondHand"] = "din 41071.1";
	this["minuteHandBehavior"] = "stepping";
	this["secondHandBehavior"] = "stepping";
	this["secondHandStopToGo"] = "no";
	this["secondHandStopTime"] = "1.5";
//	this["backgroundClockColor"] = "rgba(0,0,0,0)";
	this["backgroundClockColor"] = "rgb(0,0,0)";
	this["backgroundClockOpacity"] = "0.0";
	this["dialColor"] = "rgb(40,40,40)";
	this["hourHandColor"] = "rgb(20,20,20)";
	this["minuteHandColor"] = "rgb(20,20,20)";
	this["secondHandColor"] = "rgb(160,50,40)";
	this["axisCoverColor"] = "rgb(20,20,20)";
	this["axisCoverRadius"] = "7";
	this["updateInterval"] = "50";		  
	this["lastSecond"] = "100";	

	// set clock colors
	this.setColorForElement('backgroundClock');
	this.setOpacityForElement('backgroundClock');

	this.setColorForElement('dial');
	this.setColorForElement('hourHand');
	this.setColorForElement('minuteHand');
	this.setColorForElement('secondHand');
	this.setColorForElement('axisCover');

	// set clock elements
	this.setClockDial(this.dial);
	this.setHourHand(this.hourHand);
	this.setMinuteHand(this.minuteHand);
	this.setSecondHand(this.secondHand);
	this.setAxisCover(this.axisCoverRadius);
	
	this.initDigitalClock();

	// draw clock
	this.draw();

	// show clock
	this.showElement('clock', true);

	// finish initialization and start animation loop
	window.clearInterval(this.init);
	var that = this;
	window.setInterval(function() { that.draw() }, isNaN(this.updateInterval) ? 50 : this.updateInterval);
}


// draw the clock
clock.draw = function() {
	var now     = new Date();
	var hours   = now.getHours();
	var minutes = now.getMinutes();
	var seconds = now.getSeconds();
	var millis  = now.getMilliseconds();
	if(seconds == this.lastSecond)
		return;
	this.lastSecond = seconds;
	
	// rotate hour hands
	this.rotateElement('hourHand', 30 * hours + 0.5 * minutes);

	// rotate minute hand
	this.rotateElement('minuteHand', 6 * minutes + (this.minuteHandBehavior === 'sweeping' ? 0.1 * seconds : 0));

	// handle "stop to go" second hand
	if (this.secondHandStopToGo === 'yes' || this.secondHandStopToGo === 'true') {
		var wait = isNaN(this.secondHandStopTime) ? 1.5 : this.secondHandStopTime;
		var fact = 60 / (60 - Math.min(30, Math.max(0, wait)));
		var time = Math.min(60000, fact * (1000 * seconds + millis));
		seconds  = Math.floor(time / 1000) ;
		millis   = time % 1000;
	}

	// rotate second hand
	var secondAngle = 6 * seconds;
	if (this.secondHandBehavior === 'sweeping') {
		secondAngle += 0.006 * millis;
	} else if (this.secondHandBehavior === 'swinging') {
		secondAngle += 3 * (1 + Math.cos(Math.PI + Math.PI * (0.001 * millis)));
	}
	this.rotateElement('secondHand', secondAngle);
	
	this.updateDigitalClock(now);
}

// set element fill and stroke color
clock.setColorForElement = function(id) {
	var element = svgDoc.getElementById(id);
	var color   = this[id + 'Color'];
	if (color && element) {
//		console.log("clock.setColorForElement: "+id+" --> "+color );
		element.setAttribute('style', 'fill:' + color + '; stroke:' + color);
	}
}

// set element fill and stroke color
clock.setOpacityForElement = function(id) {
	var element = svgDoc.getElementById(id);
	var color   = this[id + 'Opacity'];
	if (color && element) {
//		console.log("clock.setOpacityForElement: "+id+" --> "+color );
		element.setAttribute('style', 'fill-opacity:' + color);
	}
}


// set clock dial
clock.setClockDial = function(value) {
	this.showElement('dialSwiss',      value === 'swiss' || value === undefined);
	this.showElement('dialAustria',    value === 'austria');
	this.showElement('dialPoints',     value === 'points');
	this.showElement('dialDIN41091.1', value === 'din 41091.1');
	this.showElement('dialDIN41091.3', value === 'din 41091.3');
	this.showElement('dialDIN41091.4', value === 'din 41091.4');
}

// set hour hand
clock.setHourHand = function(value) {
	this.showElement('hourHandSwiss',      value === 'swiss' || value === undefined);
	this.showElement('hourHandGerman',     value === 'german');
	this.showElement('hourHandSiemens',    value === 'siemens');
	this.showElement('hourHandDIN41092.3', value === 'din 41092.3');
}

// set minute hand
clock.setMinuteHand = function(value) {
	this.showElement('minuteHandSwiss',      value === 'swiss' || value === undefined);
	this.showElement('minuteHandGerman',     value === 'german');
	this.showElement('minuteHandSiemens',    value === 'siemens');
	this.showElement('minuteHandDIN41092.3', value === 'din 41092.3');
}

// set second hand
clock.setSecondHand = function(value) {
	this.showElement('secondHandSwiss',      value === 'swiss' || value === undefined);
	this.showElement('secondHandGerman',     value === 'german');
	this.showElement('secondHandDIN41071.1', value === 'din 41071.1');
	this.showElement('secondHandDIN41071.2', value === 'din 41071.2');
}

// set axis cover
clock.setAxisCover = function(value) {
	svgDoc.getElementById('axisCoverCircle').setAttribute('r', isNaN(value) ? 0 : value);
}

// show or hide clock element
clock.showElement = function(id, visible) {
//	if(visible)
//		console.log("clock.showElement: "+id);
	svgDoc.getElementById(id).setAttribute('visibility', visible ? 'visible' : 'hidden');
}

// rotate clock element
clock.rotateElement = function(id, angle) {
	svgDoc.getElementById(id).setAttribute('transform', 'rotate(' + angle + ', 100, 100)');
}



clock.initDigitalClock = function(){
	try{
		var el=svgDoc.getElementById('hours_label');
		valore=el.getFirstChild();
		switch (language) { 
			case "it":valore.setData("ore"); break; 
			case "de": valore.setData("hours");  break; 
			case "es": valore.setData("horas");  break; 
			case "fr": valore.setData("heures");  break; 
			default: valore.setData("hours");  break; 
		}
		el=svgDoc.getElementById('minutes_label');
		valore=el.getFirstChild();
		switch (language) { 
			case "it": valore.setData("minuti"); break; 
			case "de": valore.setData("minutes");  break; 
			case "es": valore.setData("minutos");  break; 
			case "fr": valore.setData("minutes");  break; 
			default: valore.setData("minutes");  break; 
		}
		el=svgDoc.getElementById('seconds_label');
		valore=el.getFirstChild();
		switch (language) { 
			case "it": valore.setData("secondi"); break; 
			case "de": valore.setData("seconds");  break; 
			case "es": valore.setData("segundos");  break; 
			case "fr": valore.setData("secondes");  break; 
			default: valore.setData("seconds");  break; 
		}
	}catch(e){console.log("error on initDigitalClock: "+e);}		
}

clock.updateDigitalClock = function(date){
	try{
		var hour = date.getHours();
		var el=svgDoc.getElementById('hours');
		valore=el.getFirstChild();
		valore.setData(formatNumber(hour));
		var minutes = date.getMinutes();
		el=svgDoc.getElementById('minutes');
		valore=el.getFirstChild();
		valore.setData(formatNumber(minutes));
		var seconds = date.getSeconds();
		el=svgDoc.getElementById('seconds');
		valore=el.getFirstChild();
		valore.setData(formatNumber(seconds));
		
		el=svgDoc.getElementById('dayofweek');
		valore=el.getFirstChild();
		valore.setData(weekdays[date.getDay()]);
		
		el=svgDoc.getElementById('date');
		valore=el.getFirstChild();
		valore.setData(date.getDate() + " " + months[date.getMonth()] + " " + date.getFullYear());
	
/*	
		var show_sep = seconds % 2;
		el = svgDoc.getElementById('h_m_sep');
		valore=el.getFirstChild();
		valore.setData(show_sep ? '' : ':');
		el = svgDoc.getElementById('m_s_sep');
		valore=el.getFirstChild();
		valore.setData(show_sep ? '' : ':');
*/		
		return;
	}catch(e){console.log("error on updateDigitalClock: "+e);}		
 }

$(document).ready(function() {
//	console.log("jquery ready");	
});


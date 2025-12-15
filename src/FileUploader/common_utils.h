#ifndef COMMON_UTILS_H
#define COMMON_UTILS_H



long mainIndex=0;
long callbackIndex=0;
bool g_bExit = false;
bool g_bError = false;


long g_iDecodedFrames=0;
long g_iDisplayedFrames=0;
int g_nCountMalfunctions = 0;
int g_nMaxMalfunctions = 20;
time_t g_timeLastMalfunction = 0;


time_t g_startTime;

time_t g_timeRenderSplash;
time_t g_timeRenderLastFrame = 0;
time_t g_timeSaveScreenshot;

time_t g_timeLastInfoCall = 0;

std::vector<std::string> split(const std::string& str, const char* delim){ 
    std::vector<std::string> vs;     
    char* token; 
    token = strtok((char*)str.c_str(), delim); 
    while (token != NULL){ 
        vs.push_back(std::string(token));         
        token = strtok(NULL, delim); 
    } 
    return vs; 
}
static void substitute(const string & var, string & orig, 
					   const string & val)
{
	string::size_type idx = 0;

	while (idx < orig.size() && (idx = orig.find(var, idx)) != string::npos) {
		orig.replace(idx, var.size(), val);
		idx += val.size();
	}
}

std::string url_encode(std::string str)
{
	std::ostringstream os;
	unsigned int i;

	try
	{
	for (i = 0; i < str.length(); i++) {
		char ch = str.at(i);
		if ( ((ch >= '0') && (ch <= '9')) ||
			 ((ch >= 'a') && (ch <= 'z')) ||
			 ((ch >= 'A') && (ch <= 'Z')) ||
			 (ch == ':') || 
			 (ch == '/') || 
			 (ch == '.') || 
			 (ch == '?') || 
			 (ch == '-') || 
			 (ch == '_') || 
			 (ch == '=') ){
			 
			 os << ch;
		} 
		else if(ch == ' '){
			os << "+";
		}
		else if(ch == '"'){
			os << "&quot;";
		}
		else if(ch == '&'){
			os << "&amp;";
		}
		else if(ch == '>'){
			os << "&gt;";
		}
		else if(ch == '<'){
			os << "&lt;";
		}
		else {
			char tmp[10];
			sprintf_s(tmp, "%%%X", ch&0x0FF);
			os << tmp;
		}
	}
	}catch(...)
	{
		return std::string("exception on url_encode");
	}
	return os.str();
}

void url_decode(std::string& URL)
{
	string::size_type idx=0;
	char val, val2, ch;

	substitute("+", URL, " ");
	substitute("&quot;", URL, "\"");
	substitute("&amp;", URL, "&");
	substitute("&gt;", URL, ">");
	substitute("&lt;", URL, "<");
	while ((idx = URL.find("%", idx)) != string::npos) {
		val = URL[idx+1];

		if (val > 'Z') val-=0x20;
		val = val - '0';
		if (val < 0) val=0; 
		if (val > 9) val-=7;
		if (val > 15) val=15;

		val2 = URL[idx+2];
		if (val2 > 'Z') val2-=0x20;
		val2 = val2 - '0';
		if (val2 < 0) val2=0; 
		if (val2 > 9) val2-=7;
		if (val2 > 15) val2=15;

		ch = val*16+val2;
		URL.replace(idx, 3, 1, ch);
		idx += 1;
	}
}

std::string to_lowercase(const std::string& s)
{
	std::string t;
	for (std::string::const_iterator i = s.begin(); i != s.end(); ++i)
		t += tolower(*i);
	return t;
}

std::string to_uppercase(const std::string& s)
{
	std::string t;
	for (std::string::const_iterator i = s.begin(); i != s.end(); ++i)
		t += toupper(*i);
	return t;
}

void ltrim (std::string &str){
	//trim left
	str.erase(0, str.find_first_not_of(" \t\n\r"));
}

void rtrim (std::string &str){
	//trim right
	str.erase(str.find_last_not_of(" \t\n\r") + 1);
}


void parseRGBA(string str, BYTE &r, BYTE &g, BYTE &b, BYTE &a){
	if(str.size()==0)
		return;

	BYTE t_r, t_g, t_b, t_a;
	try{
		////////////////////////////////
		std::vector<std::string> clrs = split(str, ",");
		if(clrs.size()<3)
			return;
		t_r = atoi(clrs[0].c_str());
		t_g = atoi(clrs[1].c_str());
		t_b = atoi(clrs[2].c_str());
		if(clrs.size()==4)
			t_a = atoi(clrs[3].c_str());
		else
			t_a = 255;
		////////////////////////////////
	}catch(...){return;}
	r=t_r;
	g=t_g;
	b=t_b;
	a=t_a;
}


void parseRGB(string str, BYTE &r, BYTE &g, BYTE &b){
	if(str.size()==0)
		return;

	BYTE t_r, t_g, t_b;
	try{
		////////////////////////////////
		std::vector<std::string> clrs = split(str, ",");
		if(clrs.size()<3)
			return;
		t_r = atoi(clrs[0].c_str());
		t_g = atoi(clrs[1].c_str());
		t_b = atoi(clrs[2].c_str());
		////////////////////////////////
	}catch(...){return;}
	r=t_r;
	g=t_g;
	b=t_b;
}



#endif // COMMON_UTILS_H

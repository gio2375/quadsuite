#pragma once

#include "stdafx.h"
#include "viewer_common.h"
#include "common_utils.h"


Uint32 SDL_GetPixel(SDL_Surface *surface, int x, int y)
{
    int bpp = surface->format->BytesPerPixel;
    /* Here p is the address to the pixel we want to retrieve */
    Uint8 *p = (Uint8 *)surface->pixels + y * surface->pitch + x * bpp;

    switch(bpp) {
    case 1:
        return *p;
        break;

    case 2:
        return *(Uint16 *)p;
        break;

    case 3:
        if(SDL_BYTEORDER == SDL_BIG_ENDIAN)
            return p[0] << 16 | p[1] << 8 | p[2];
        else
            return p[0] | p[1] << 8 | p[2] << 16;
        break;

    case 4:
        return *(Uint32 *)p;
        break;

    default:
        return 0;       /* shouldn't happen, but avoids warnings */
    }
}


void SDL_BlendPixelColor(Uint8 * dest, Uint32 src)
{
	if ((dest==NULL)||(src==NULL)) return;

	Uint8 a_dest;
	Uint8 r_src, g_src, b_src, a_src;

#if SDL_BYTEORDER == SDL_BIG_ENDIAN
	r_src = (Uint8)(src & 0xff);
	g_src = (Uint8)((src >> 8) & 0xff);
	b_src = (Uint8)((src >> 16) & 0xff);
	a_src = (Uint8)((src >> 24) & 0xff);
	a_dest = 256 - a_src;

	dest[3]  = (Uint8)((dest[0] * a_dest + r_src * a_src)>>8);
	dest[2]  = (Uint8)((dest[1] * a_dest + g_src * a_src)>>8);
	dest[1]  = (Uint8)((dest[2] * a_dest + b_src * a_src)>>8);
	dest[0]  = a_src;

#else
/*
	a_src = (Uint8)(src & 0xff);
	b_src = (Uint8)((src >> 8) & 0xff);
	g_src = (Uint8)((src >> 16) & 0xff);
	r_src = (Uint8)((src >> 24) & 0xff);
*/
	r_src = (Uint8)(src & 0xff);
	g_src = (Uint8)((src >> 8) & 0xff);
	b_src = (Uint8)((src >> 16) & 0xff);
	a_src = (Uint8)((src >> 24) & 0xff);

	a_dest = 256 - a_src;

	dest[0]  = (Uint8)((dest[0] * a_dest + r_src * a_src)>>8);
	dest[1]  = (Uint8)((dest[1] * a_dest + g_src * a_src)>>8);
	dest[2]  = (Uint8)((dest[2] * a_dest + b_src * a_src)>>8);
	dest[3]  = a_src;
#endif

}

void SDL_SetPixel(SDL_Surface *surface, int x, int y, Uint32 pixel, bool blendMode)
{
    int bpp = surface->format->BytesPerPixel;
    /* Here p is the address to the pixel we want to set */
    Uint8 *p = (Uint8 *)surface->pixels + y * surface->pitch + x * bpp;

    switch(bpp) {
    case 1:
        *p = pixel;
        break;

    case 2:
        *(Uint16 *)p = pixel;
        break;

    case 3:
        if(SDL_BYTEORDER == SDL_BIG_ENDIAN) {
            p[0] = (pixel >> 16) & 0xff;
            p[1] = (pixel >> 8) & 0xff;
            p[2] = pixel & 0xff;
        } else {
            p[0] = pixel & 0xff;
            p[1] = (pixel >> 8) & 0xff;
            p[2] = (pixel >> 16) & 0xff;
        }
        break;

    case 4:
		if(blendMode){
			//modalita' 'blend'
			//si copia il valore del pixel solo se non trasparente
			if((pixel & 0xff000000) != 0x00)
//				SDL_BlendPixelColor(p, pixel);
				*(Uint32 *)p = pixel;
		}else{
			//modalita' 'copy'
			//si copia il valore del pixel indipendentemente dal canale alfa
			*(Uint32 *)p = pixel;
		}
        break;
    }
}

static SDL_Surface* SDL_ScaleSurface(SDL_Surface* Surface, Uint16 Width, Uint16 Height)
{
    if(!Surface || !Width || !Height)
        return 0;
    
    SDL_Surface *_ret = SDL_CreateRGBSurface(Surface->flags, Width, Height, Surface->format->BitsPerPixel,
        Surface->format->Rmask, Surface->format->Gmask, Surface->format->Bmask, Surface->format->Amask);

    double  _stretch_factor_x = (static_cast<double>(Width)  / static_cast<double>(Surface->w)),
        _stretch_factor_y = (static_cast<double>(Height) / static_cast<double>(Surface->h));

    for(Sint32 y = 0; y < Surface->h; y++)
        for(Sint32 x = 0; x < Surface->w; x++)
            for(Sint32 o_y = 0; o_y < _stretch_factor_y; ++o_y)
                for(Sint32 o_x = 0; o_x < _stretch_factor_x; ++o_x)
                    SDL_SetPixel(_ret, static_cast<Sint32>(_stretch_factor_x * x) + o_x, 
                        static_cast<Sint32>(_stretch_factor_y * y) + o_y, SDL_GetPixel(Surface, x, y), false);

    return _ret;

}

bool SDL_BlitNonTransparent(SDL_Surface* dest, SDL_Surface* src, int x_offset, int y_offset)
{
    if( !dest || !src )
        return false;
    if((dest->format->BytesPerPixel!=4) || (src->format->BytesPerPixel!=4))
        return false;
    if( (x_offset >= dest->w) || (y_offset >= dest->h) )
        return false;

	for(int y = 0; ((y < src->h) && (y+y_offset < dest->h)); y++){
		for(int x = 0; ((x < src->w) && (x+x_offset < dest->w)); x++){
			SDL_SetPixel(dest, x+x_offset, y+y_offset, SDL_GetPixel(src, x, y), true);
		}
	}
    return true;

}
void SDL_InitLabelRect(int label_x, int label_y){
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		g_ctx.label.sdl_rect.x = (int)(label_x - (int)(g_ctx.label.width  * (g_config.zoom_x / 100.0)));
		g_ctx.label.sdl_rect.y = (int)(label_y - (int)(g_ctx.label.height * (g_config.zoom_y / 100.0)));
		g_ctx.label.sdl_rect.w = g_ctx.label.width;
		g_ctx.label.sdl_rect.h = g_ctx.label.height;
	}else{
		g_ctx.label.sdl_rect.x = (label_x ) - (g_config.width * g_config.magnify_col);
		g_ctx.label.sdl_rect.y = (label_y ) - (g_config.height * g_config.magnify_row);
		g_ctx.label.sdl_rect.w = g_ctx.label.width;
		g_ctx.label.sdl_rect.h = g_ctx.label.height;
	}
	LOG_DEBUG( "SDL_InitLabelRect (pos %d, %d)(label %d, %d; %d x %d)", label_x, label_y, g_ctx.label.sdl_rect.x, g_ctx.label.sdl_rect.y, g_ctx.label.sdl_rect.w, g_ctx.label.sdl_rect.h);
}
bool SDL_InitText1RowTransparent(){//LABEL_POLICY_1ROW_TRANSPARENT 1 
	if(g_config.label1.empty()){
		return false;
	}

	std::string text = std::string(" ") + g_config.label1;

	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}else{
		frame_width  = g_config.magnify_cols * g_config.width;
		frame_height = g_config.magnify_rows * g_config.height;
	}

	g_ctx.label.width = frame_width;
//	g_ctx.label.height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label.height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label.height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)((fontsize/10.0) + 0.5); 

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_DEBUG( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);	

	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	foregroundColor.a = g_config.text_color.A; 
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.a = g_config.shadow_color.A;

	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		TTF_CloseFont(ttfont);
		return false;	
	}	
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText, 255);
	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}

//	SDL_SetAlpha(TTF_SurfaceShadow, 0, 0);
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow, 255);

	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, g_config.height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, g_config.width-offset_x);

	// create new image with alpha
	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, frame_width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );


	Uint32 transparentColor = SDL_MapRGBA(temp2->format, 
								(shadowColor.r < 128) ? (shadowColor.r+40) : (shadowColor.r-40), 
								(shadowColor.g < 128) ? (shadowColor.g+40) : (shadowColor.g-40),
								(shadowColor.b < 128) ? (shadowColor.b+40) : (shadowColor.b-40),
								0);
	SDL_FillRect(temp2, NULL, transparentColor);

//	g_ctx.label_surf = SDL_DisplayFormatAlpha(temp2);
//	SDL_Surface *surf = SDL_ConvertSurfaceFormat(temp2, SDL_PIXELFORMAT_ARGB8888, 0);
//	SDL_Surface *surf = SDL_ConvertSurfaceFormat(temp2, SDL_PIXELFORMAT_YV12, 0);
	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x + shadow_distance;
	rc.y=shadow_distance;

	LOG_TRACE( "SDL_InitTextBand: blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_TRACE( "SDL_InitTextBand: blitting text..");
	if(!SDL_BlitNonTransparent(temp2, TTF_SurfaceText, rc.x, rc.y))
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceText failed");


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = g_config.height / 100;
	offset += offset % 2;
	g_ctx.label.height=h;
	g_ctx.label.width=frame_width;
/*
	g_ctx.label.sdl_rect.h=g_ctx.label.height;
	g_ctx.label.sdl_rect.w=g_ctx.label.width;
	g_ctx.label.sdl_rect.x=0;
	g_ctx.label.sdl_rect.y=g_config.height - h - offset;
*/
	int label_x = 0;
	int label_y = frame_height - h - offset;

	SDL_InitLabelRect(label_x, label_y);

//	SDL_SetYUVConversionMode(SDL_YUV_CONVERSION_BT709);
//	g_ctx.label_surf = SDL_ConvertSurfaceFormat(surf, SDL_DEFINE_PIXELFOURCC('Y', 'V', '1', '2'), 0);
	g_ctx.label.sdl_texture = SDL_CreateTextureFromSurface(g_pRenderer, temp2);


	bool ret = true;
	if(g_ctx.label.sdl_texture == NULL){
		LOG_ERROR( "SDL_CreateTextureFromSurface failed: %s", SDL_GetError());
		ret = false;
	}else{
		LOG_DEBUG( "created TrueType Text Overlay [size: %d x %d][%s][text RGBA: %d,%d,%d,%d][shadow RGBA: %d,%d,%d,%d]",  g_config.width, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, foregroundColor.a, shadowColor.r, shadowColor.g, shadowColor.b, shadowColor.a);
	}
	SDL_FreeSurface(temp2);
//	SDL_FreeSurface(surf);
	return ret;

}

bool SDL_InitText2RowsTransparent(){// LABEL_POLICY_2ROWS_TRANSPARENT 2
	std::string text = g_config.label1;
	if(text.empty())
		return false;

	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}else{
		frame_width  = g_config.magnify_cols * g_config.width;
		frame_height = g_config.magnify_rows * g_config.height;
	}

	std::string row1_text=std::string("");
	std::string row2_text=text;

	try{
		ltrim(text);

		//si splitta la stringa in pezzi separati da spazi
		//ci dovrebbero essere almeno 4 chunks
		//es. <A1 km. 343,0 Viadotto Caprenne>
		////////////////////////////////
		std::vector<std::string> chunks;  
		const char* delim = " ";
		char* token; 
		std::string str = text ;
		token = strtok((char*)str.c_str(), delim); 
		while (token != NULL){ 
			chunks.push_back(std::string(token));         
			token = strtok(NULL, delim); 
		} 
		if(chunks.size()<3){
			;//non si fa niente
		}else if(chunks[0].length() >= (text.length()/2)){
			row1_text=chunks[0];
			row2_text=chunks[1];
			for(int i=2; i<chunks.size(); i++){
				row2_text += std::string(" ") + chunks[i];
			}
		}
		else {
			row1_text=std::string("");
			row2_text=std::string("");
			std::string tmp1;
			bool km_found = false;
			bool nkm_found = false;
			for(int i=0; i<chunks.size(); i++){
				tmp1 = to_lowercase(chunks[i]);
				ltrim(tmp1);
				if(tmp1.length()<=0)//il chunk vuoto lo salto
					continue;

				if(!km_found){//dobbiamo ancora trovare la scritta 'km'
					size_t found;
					found = tmp1.find("km");
					if (found!=std::string::npos){
						//ho trovato la scritta 'km': 
						//quindi ora prendo la cifra successiva e spezzo
						km_found=true;
					}
					row1_text += std::string(" ") + chunks[i];
				}else if(!nkm_found){//dobbiamo prendere la cifra con i km
					nkm_found = true;
					row1_text += std::string(" ") + chunks[i];
				}else{//il resto va sulla seconda linea
					row2_text += std::string(" ") + chunks[i];
				}
			}
			ltrim(row1_text);
			ltrim(row2_text);
		}
		////////////////////////////////
	}catch(...){
	}

	if((row1_text.empty())||(row2_text.empty())){
		return SDL_InitText1RowTransparent();
	}
	row1_text=std::string(" ") + row1_text;
	row2_text=std::string(" ") + row2_text;

	g_ctx.label.width = frame_width;
//	g_ctx.label.height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label.height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label.height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)((fontsize/10.0) + 0.5); 


	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_DEBUG( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);		

	SDL_Surface *TTF_SurfaceText1, *TTF_SurfaceShadow1;	
	SDL_Surface *TTF_SurfaceText2, *TTF_SurfaceShadow2;
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	foregroundColor.a = g_config.text_color.A; 
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.a = g_config.shadow_color.A; 


	if(!(TTF_SurfaceText1 = TTF_RenderText_Blended(ttfont, row1_text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText1, 255);
	if(!(TTF_SurfaceText2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		SDL_FreeSurface(TTF_SurfaceText2);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText2, 255);
	if(!(TTF_SurfaceShadow1 = TTF_RenderText_Blended(ttfont, row1_text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow1, 255);
	if(!(TTF_SurfaceShadow2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		SDL_FreeSurface(TTF_SurfaceShadow2);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow2, 255);
	TTF_CloseFont(ttfont);

	int h1 = min(TTF_SurfaceText1->h, frame_height);
	int h2 = min(TTF_SurfaceText2->h, frame_height);
	//l'altezza deve essere pari
	h1 += h1 % 2;
	h2 += h2 % 2;
	int h = h1 + h2 + 2;
	int offset_x = 2;
	int w1 = min(TTF_SurfaceText1->w + 4, frame_width-offset_x);
	int w2 = min(TTF_SurfaceText2->w + 4, frame_width-offset_x);
	int w = max( w1, w2 );

	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	Uint32 transparentColor = SDL_MapRGBA(temp2->format, 
								(shadowColor.r < 128) ? (shadowColor.r+40) : (shadowColor.r-40), 
								(shadowColor.g < 128) ? (shadowColor.g+40) : (shadowColor.g-40),
								(shadowColor.b < 128) ? (shadowColor.b+40) : (shadowColor.b-40),
								0);
	SDL_FillRect(temp2, NULL, transparentColor);

//	g_ctx.label_surf = SDL_DisplayFormatAlpha(temp2);
	SDL_Rect rc;
	rc.h=h1;
	rc.w=w1;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_INFO( "blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow1, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow1 failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_INFO( "blitting text..");
	if(!SDL_BlitNonTransparent(temp2, TTF_SurfaceText1, rc.x, rc.y))
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceText2 failed");


	rc.h=h2;
	rc.w=w2;
	rc.x=offset_x+shadow_distance;
	rc.y=h1 +2 +shadow_distance;

	LOG_INFO( "blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow2, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow2 failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=h1 +2;
	LOG_INFO( "blitting text..");
	if(!SDL_BlitNonTransparent(temp2, TTF_SurfaceText2, rc.x, rc.y))
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceText2 failed");


	SDL_FreeSurface(TTF_SurfaceText1);
	SDL_FreeSurface(TTF_SurfaceText2);
	SDL_FreeSurface(TTF_SurfaceShadow1);
	SDL_FreeSurface(TTF_SurfaceShadow2);


	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label.height=h;
	g_ctx.label.width=w;
/*
	g_ctx.label.sdl_rect.h=g_ctx.label.height;
	g_ctx.label.sdl_rect.w=g_ctx.label.width;
	g_ctx.label.sdl_rect.x=0;
	g_ctx.label.sdl_rect.y=g_config.height - h - offset;
*/

	int label_x = 0;
	int label_y = frame_height - h - offset;

	SDL_InitLabelRect(label_x, label_y);

	g_ctx.label.sdl_texture = SDL_CreateTextureFromSurface(g_pRenderer, temp2);

	bool ret = true;
	if(g_ctx.label.sdl_texture == NULL){
		LOG_ERROR( "SDL_CreateTextureFromSurface failed: %s", SDL_GetError());
		ret = false;
	}else{
		LOG_DEBUG( "created TrueType Text Overlay [size: %d x %d][%s][text RGBA: %d,%d,%d,%d][shadow RGBA: %d,%d,%d,%d]",  w, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, foregroundColor.a, shadowColor.r, shadowColor.g, shadowColor.b, shadowColor.a);
	}
	SDL_FreeSurface(temp2);
	return ret;

}


bool SDL_InitText1RowWithFloatingBand(){// LABEL_POLICY_1ROW_WITH_FLOATING_BAND 3
	if(g_config.label1.empty())
		return false;

	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}else{
		frame_width  = g_config.magnify_cols * g_config.width;
		frame_height = g_config.magnify_rows * g_config.height;
	}
	g_ctx.label.width = frame_width;
//	g_ctx.label.height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label.height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);

	LOG_INFO( "SDL_InitText1RowWithFloatingBand (frame %d x %d)(label %d x %d)", frame_width, frame_height, g_ctx.label.width, g_ctx.label.height);

	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label.height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)((fontsize/10.0) + 0.5); 

	std::string text = std::string(" ") + g_config.label1;

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_DEBUG( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);	


	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;	
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B;
	foregroundColor.a = g_config.text_color.A;
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.a = g_config.shadow_color.A;
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.a = g_config.background_color.A;

	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}	
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText, 255);
	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow, 255);
	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, frame_height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, frame_width-offset_x);


	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, frame_width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	SDL_FillRect(temp2, NULL, SDL_MapRGBA(temp2->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a));

	SDL_SetSurfaceAlphaMod(temp2, 255);


	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text..");
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label.height=h;
	g_ctx.label.width=frame_width;
/*
	g_ctx.label.sdl_rect.h=g_ctx.label.height;
	g_ctx.label.sdl_rect.w=g_ctx.label.width;
	g_ctx.label.sdl_rect.x=0;
	g_ctx.label.sdl_rect.y=g_config.height - h - offset;
*/
	int label_x = 0;
	int label_y = frame_height - h - offset;

	SDL_InitLabelRect(label_x, label_y);

	g_ctx.label.sdl_texture = SDL_CreateTextureFromSurface(g_pRenderer, temp2);

	g_ctx.label.sdl_texture = SDL_CreateTextureFromSurface(g_pRenderer, temp2);

	bool ret = true;
	if(g_ctx.label.sdl_texture == NULL){
		LOG_ERROR( "SDL_CreateTextureFromSurface failed: %s", SDL_GetError());
		ret = false;
	}else{
		LOG_DEBUG( "created TrueType Text Overlay [size: %d x %d][%s][text RGBA: %d,%d,%d,%d][shadow RGBA: %d,%d,%d,%d][band RGBA: %d,%d,%d,%d]",  g_config.width, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, foregroundColor.a, shadowColor.r, shadowColor.g, shadowColor.b, shadowColor.a, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a);
	}
	SDL_FreeSurface(temp2);

	return ret;
}

bool SDL_InitText1RowWithBackground(){// LABEL_POLICY_1ROW_WITH_BACK 4
	if(g_config.label1.empty())
		return false;


	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}else{
		frame_width  = g_config.magnify_cols * g_config.width;
		frame_height = g_config.magnify_rows * g_config.height;
	}
	g_ctx.label.width = frame_width;
//	g_ctx.label.height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label.height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label.height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)((fontsize/10.0) + 0.5); 

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_DEBUG( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);

	std::string text = std::string(" ") + g_config.label1 + std::string(" ");

	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	foregroundColor.a = g_config.text_color.A; 
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.a = g_config.shadow_color.A; 
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.a = g_config.background_color.A; 
	SDL_Color key;
	key.r = (shadowColor.r < 128) ? (shadowColor.r+40) : (shadowColor.r-40);
	key.g = (shadowColor.g < 128) ? (shadowColor.g+40) : (shadowColor.g-40);
	key.b = (shadowColor.b < 128) ? (shadowColor.b+40) : (shadowColor.b-40);

	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		TTF_CloseFont(ttfont);
		return false;	
	}	
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText, 255);
	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		TTF_CloseFont(ttfont);
		return false;	
	}
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow, 255);

	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, frame_height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, frame_width-offset_x);

	// create new image with alpha
	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	SDL_FillRect(temp2, NULL, SDL_MapRGBA(temp2->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a));
//	SDL_SetAlpha(surf, SDL_SRCALPHA, 255);
	SDL_SetSurfaceAlphaMod(temp2, 255);

//	g_ctx.label_surf = SDL_DisplayFormatAlpha(temp2);
	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text..");
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label.height=h;
	g_ctx.label.width=w;
/*
	g_ctx.label.sdl_rect.h=g_ctx.label.height;
	g_ctx.label.sdl_rect.w=g_ctx.label.width;
	g_ctx.label.sdl_rect.x=0;
	g_ctx.label.sdl_rect.y=g_config.height - h - offset;
*/
	int label_x = 0;
	int label_y = frame_height - h - offset;

	SDL_InitLabelRect(label_x, label_y);

	g_ctx.label.sdl_texture = SDL_CreateTextureFromSurface(g_pRenderer, temp2);

	bool ret = true;
	if(g_ctx.label.sdl_texture == NULL){
		LOG_ERROR( "SDL_CreateTextureFromSurface failed: %s", SDL_GetError());
		ret = false;
	}else{
		LOG_DEBUG( "created TrueType Text Overlay [size: %d x %d][%s][text RGBA: %d,%d,%d,%d][shadow RGBA: %d,%d,%d,%d]",  g_config.width, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, foregroundColor.a, shadowColor.r, shadowColor.g, shadowColor.b, shadowColor.a);
	}

	SDL_FreeSurface(temp2);
	return ret;

}


bool SDL_InitText2RowsWithBackground(){// LABEL_POLICY_2ROWS_WITH_BACK 5
	if(g_config.label1.empty())
		return false;

	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}else{
		frame_width  = g_config.magnify_cols * g_config.width;
		frame_height = g_config.magnify_rows * g_config.height;
	}

	std::string text = g_config.label1;

	std::string row1_text=std::string("");
	std::string row2_text=text;

	try{
		ltrim(text);

		//si splitta la stringa in pezzi separati da spazi
		//ci dovrebbero essere almeno 4 chunks
		//es. <A1 km. 343,0 Viadotto Caprenne>
		////////////////////////////////
		std::vector<std::string> chunks;  
		const char* delim = " ";
		char* token; 
		std::string str = text ;
		token = strtok((char*)str.c_str(), delim); 
		while (token != NULL){ 
			chunks.push_back(std::string(token));         
			token = strtok(NULL, delim); 
		} 
		if(chunks.size()<3){
			;//non si fa niente
		}else if(chunks[0].length() >= (text.length()/2)){
			row1_text=chunks[0];
			row2_text=chunks[1];
			for(int i=2; i<chunks.size(); i++){
				row2_text += std::string(" ") + chunks[i];
			}
		}
		else {
			row1_text=std::string("");
			row2_text=std::string("");
			std::string tmp1;
			bool km_found = false;
			bool nkm_found = false;
			for(int i=0; i<chunks.size(); i++){
				tmp1 = to_lowercase(chunks[i]);
				ltrim(tmp1);
				if(tmp1.length()<=0)//il chunk vuoto lo salto
					continue;

				if(!km_found){//dobbiamo ancora trovare la scritta 'km'
					size_t found;
					found = tmp1.find("km");
					if (found!=std::string::npos){
						//ho trovato la scritta 'km': 
						//quindi ora prendo la cifra successiva e spezzo
						km_found=true;
					}
					row1_text += std::string(" ") + chunks[i];
				}else if(!nkm_found){//dobbiamo prendere la cifra con i km
					nkm_found = true;
					row1_text += std::string(" ") + chunks[i];
				}else{//il resto va sulla seconda linea
					row2_text += std::string(" ") + chunks[i];
				}
			}
			ltrim(row1_text);
			ltrim(row2_text);
		}
		////////////////////////////////
	}catch(...){
	}

	if((row1_text.empty())||(row2_text.empty())){
		return SDL_InitText1RowWithBackground();
	}
	row1_text=std::string(" ") + row1_text + std::string(" ");
	row2_text=std::string(" ") + row2_text + std::string(" ");

	g_ctx.label.width = frame_width;
//	g_ctx.label.height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label.height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label.height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)((fontsize/10.0) + 0.5); 

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_DEBUG( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);

	SDL_Surface *TTF_SurfaceText1, *TTF_SurfaceShadow1;	
	SDL_Surface *TTF_SurfaceText2, *TTF_SurfaceShadow2;
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B;
	foregroundColor.a = g_config.text_color.A;
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.a = g_config.shadow_color.A;
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.a = g_config.background_color.A;

	if(!(TTF_SurfaceText1 = TTF_RenderText_Blended(ttfont, row1_text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText1, 255);
	if(!(TTF_SurfaceText2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		SDL_FreeSurface(TTF_SurfaceText2);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText2, 255);
	if(!(TTF_SurfaceShadow1 = TTF_RenderText_Blended(ttfont, row1_text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow1, 255);
	if(!(TTF_SurfaceShadow2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		SDL_FreeSurface(TTF_SurfaceShadow2);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		TTF_CloseFont(ttfont);
		return false;	
	}
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow2, 255);
	TTF_CloseFont(ttfont);

	int h1 = min(TTF_SurfaceText1->h, frame_height);
	int h2 = min(TTF_SurfaceText2->h, frame_height);
	//l'altezza deve essere pari
	h1 += h1 % 2;
	h2 += h2 % 2;
	int h = h1 + h2 + 2;
	int offset_x = 2;
	int w1 = min(TTF_SurfaceText1->w + 4, frame_width-offset_x);
	int w2 = min(TTF_SurfaceText2->w + 4, frame_width-offset_x);
	int w = max( w1, w2 );

	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
	SDL_FillRect(temp2, NULL, SDL_MapRGBA(temp2->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a));
	SDL_SetSurfaceAlphaMod(temp2, 255);

	SDL_Rect rc;
	rc.h=h1;
	rc.w=w1;
	rc.x=offset_x + shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "blitting shadow row1..");
	if(SDL_BlitSurface(TTF_SurfaceShadow1, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow1 failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "blitting text row1..");
	if(SDL_BlitSurface(TTF_SurfaceText1, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText1 failed: %s", SDL_GetError());


	rc.h=h2;
	rc.w=w2;
	rc.x=offset_x + shadow_distance;
	rc.y=h1 +2 + shadow_distance;

	LOG_DEBUG( "blitting shadow row2..");
	if(SDL_BlitSurface(TTF_SurfaceShadow2, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow2 failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=h1 +2;
	LOG_DEBUG( "blitting text row2..");
	if(SDL_BlitSurface(TTF_SurfaceText2, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText2 failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText1);
	SDL_FreeSurface(TTF_SurfaceText2);
	SDL_FreeSurface(TTF_SurfaceShadow1);
	SDL_FreeSurface(TTF_SurfaceShadow2);

	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label.height=h;
	g_ctx.label.width=w;
/*
	g_ctx.label.sdl_rect.h=g_ctx.label.height;
	g_ctx.label.sdl_rect.w=g_ctx.label.width;
	g_ctx.label.sdl_rect.x=0;
	g_ctx.label.sdl_rect.y=g_config.height - h - offset;
*/
	int label_x = 0;
	int label_y = frame_height - h - offset;

	SDL_InitLabelRect(label_x, label_y);

	g_ctx.label.sdl_texture = SDL_CreateTextureFromSurface(g_pRenderer, temp2);

	bool ret = true;
	if(g_ctx.label.sdl_texture == NULL){
		LOG_ERROR( "SDL_CreateTextureFromSurface failed: %s", SDL_GetError());
		ret = false;
	}else{
		LOG_DEBUG( "created TrueType Text Overlay [size: %d x %d][%s][text RGBA: %d,%d,%d,%d][shadow RGBA: %d,%d,%d,%d]",  w, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, foregroundColor.a, shadowColor.r, shadowColor.g, shadowColor.b, shadowColor.a);
	}

	SDL_FreeSurface(temp2);
	return ret;
}


bool SDL_InitText1RowWithLowerBand(){// LABEL_POLICY_1ROW_WITH_LOWER_BAND 6
	if(g_config.label1.empty())
		return false;

	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}else{
		frame_width  = g_config.magnify_cols * g_config.width;
		frame_height = g_config.magnify_rows * g_config.height;
	}


	g_ctx.label.width = frame_width;
//	g_ctx.label.height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label.height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);

	LOG_DEBUG( "SDL_InitText1RowWithLowerBand (frame %d x %d)(label %d x %d)", frame_width, frame_height, g_ctx.label.width, g_ctx.label.height);

	std::string font = g_config.fontpath;

//	int fontsize = (int) ((g_ctx.label.height * 14.0 / 16.0) + 0.5);
	int fontsize = (int) (g_ctx.label.height);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)((fontsize/10.0) + 0.5); 

	std::string text = std::string(" ") + g_config.label1;

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_DEBUG( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);	


	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;	
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	foregroundColor.a = g_config.text_color.A;
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.a = g_config.shadow_color.A;
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.a = g_config.background_color.A;


	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}	
	SDL_SetSurfaceAlphaMod(TTF_SurfaceText, 255);
	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}
	SDL_SetSurfaceAlphaMod(TTF_SurfaceShadow, 255);
	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, g_config.height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
//	int w = min(TTF_SurfaceText->w, g_config.width-offset_x);
	int w = min(TTF_SurfaceText->w, frame_width-offset_x);


//	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, g_config.width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );
	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, frame_width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	SDL_FillRect(temp2, NULL, SDL_MapRGBA(temp2->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a));

	SDL_SetSurfaceAlphaMod(temp2, 255);


	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_TRACE( "SDL_InitTextBand: blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=1;
	LOG_TRACE( "SDL_InitTextBand: blitting text..");
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, temp2, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = g_config.height / 100;
	offset += offset % 2;

	g_ctx.label.height=h;
//	g_ctx.label.width=g_config.width;
	g_ctx.label.width=frame_width;
/*
	g_ctx.label.sdl_rect.h=g_ctx.label.height;
	g_ctx.label.sdl_rect.w=g_ctx.label.width;
	g_ctx.label.sdl_rect.x=0;
	g_ctx.label.sdl_rect.y=frame_height - h;
*/

	int label_x = 0;
	int label_y = frame_height - h;

	SDL_InitLabelRect(label_x, label_y);


	g_ctx.label.sdl_texture = SDL_CreateTextureFromSurface(g_pRenderer, temp2);

	bool ret = true;
	if(g_ctx.label.sdl_texture == NULL){
		LOG_ERROR( "SDL_CreateTextureFromSurface failed: %s", SDL_GetError());
		ret = false;
	}else{
		LOG_DEBUG( "created TrueType Text Overlay [size: %d x %d][%s][text RGBA: %d,%d,%d,%d][shadow RGBA: %d,%d,%d,%d][band RGBA: %d,%d,%d,%d]",  frame_width, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, foregroundColor.a, shadowColor.r, shadowColor.g, shadowColor.b, shadowColor.a, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a);
	}
	SDL_FreeSurface(temp2);
	return ret;
}


bool SDL_InitTextOverlay(){
	if(g_ctx.label.sdl_texture){
		LOG_DEBUG( "SDL_DestroyTexture of label..");
		SDL_DestroyTexture(g_ctx.label.sdl_texture);
		g_ctx.label.sdl_texture = NULL;
	}
	if(g_config.label_policy == LABEL_POLICY_NONE){
		return false;
	}

//	if((g_config.label1.empty())&&(g_config.label2.empty()))
	if(g_config.label1.empty())
		return false;
	LOG_DEBUG( "SDL_InitTextOverlay..");

	switch(g_config.label_policy)
	{
		case LABEL_POLICY_1ROW_TRANSPARENT:
			SDL_InitText1RowTransparent();
			break;
		case LABEL_POLICY_2ROWS_TRANSPARENT:
			SDL_InitText2RowsTransparent();
			break;
		case LABEL_POLICY_1ROW_WITH_FLOATING_BAND:
			SDL_InitText1RowWithFloatingBand();
			break;
		case LABEL_POLICY_1ROW_WITH_BACK:
			SDL_InitText1RowWithBackground();
			break;
		case LABEL_POLICY_2ROWS_WITH_BACK:
			SDL_InitText2RowsWithBackground();
			break;
		case LABEL_POLICY_1ROW_WITH_LOWER_BAND:
			SDL_InitText1RowWithLowerBand();
			break;
	}

	return true;
}


void SDL_SaveShot(){
	if(g_config.screenshot.empty())
		return;

	time_t entry = time(NULL);
	if (entry - g_timeSaveScreenshot <= g_config.screenshotFreq)
		return;

 	LOG_DEBUG( "saving screenshot..");
	CxImage img;
	bool saved = false;

	if(g_ctx.screenshot_surf && g_pRenderer){
		SDL_RenderReadPixels(g_pRenderer, NULL, g_ctx.screenshot_surf->format->format, g_ctx.screenshot_surf->pixels, g_ctx.screenshot_surf->pitch);
    
		img.CreateFromArray((BYTE*)g_ctx.screenshot_surf->pixels, 
							g_ctx.screenshot_surf->w, 
							g_ctx.screenshot_surf->h, 
							g_ctx.screenshot_surf->format->BitsPerPixel,
							g_ctx.screenshot_surf->pitch,
							false);
	}


	if(img.IsValid())
	{
		img.Flip();
		std::string shotpath = g_config.screenshot;
		if((g_ctx.nSnapshotHeight != g_ctx.screenshot_surf->h)||(g_ctx.nSnapshotWidth != g_ctx.screenshot_surf->w)){
			CxImage scaled_img;
			img.Resample(g_ctx.nSnapshotWidth, g_ctx.nSnapshotHeight, 1, &scaled_img);
			if(scaled_img.Save(shotpath.c_str()))
			{
				LOG_VERBOSE( "image %s saved", g_config.screenshot.c_str());
				saved = true;
			}
			else
			{
				LOG_WARNING( "save image %s failed", shotpath.c_str());
			}

			if(!g_config.thumb.empty()){
				RGBQUAD q={128,128,128,0};
				if(scaled_img.Thumbnail((scaled_img.GetWidth()/2), (scaled_img.GetHeight()/2), q)){
					shotpath = g_config.thumb;
					if(scaled_img.Save(shotpath.c_str()))
					{
						LOG_VERBOSE( "image %s saved", g_config.thumb.c_str());
					}
					else
					{
						LOG_WARNING( "save image %s failed", shotpath.c_str());
					}
				}
				else
				{
					LOG_INFO( "thumbnail image not valid");
				}
			}
		}else{
			if(img.Save(shotpath.c_str()))
			{
				LOG_VERBOSE( "image %s saved", g_config.screenshot.c_str());
				saved = true;
			}
			else
			{
				LOG_WARNING( "save image %s failed", shotpath.c_str());
			}

			if(!g_config.thumb.empty()){
				RGBQUAD q={128,128,128,0};
				if(img.Thumbnail((img.GetWidth()/2), (img.GetHeight()/2), q)){
					shotpath = g_config.thumb;
					if(img.Save(shotpath.c_str()))
					{
						LOG_VERBOSE( "image %s saved", g_config.thumb.c_str());
					}
					else
					{
						LOG_WARNING( "save image %s failed", shotpath.c_str());
					}
				}
				else
				{
					LOG_INFO( "thumbnail image not valid");
				}
			}
		}
	}
	else
	{
		LOG_INFO( "preview image not valid");
	}
	g_timeSaveScreenshot = time(NULL);
	LOG_DEBUG( "Screenshot %s: duration %ld millis", (saved?"saved":"not saved"), g_timeSaveScreenshot - entry);

}

void SDL_PrintVersions() {
	SDL_version ver;

	// Prints the compile time version
	SDL_VERSION(&ver);
	LOG_DEBUG( "%s %u.%u.%u", "SDL compile-time version", ver.major, ver.minor, ver.patch);

}
void SDL_TTF_PrintVersions() {
	SDL_version ver;
	// Prints the compile time version
	TTF_VERSION(&ver);
	LOG_DEBUG( "%s %u.%u.%u", "SDL TTF compile-time version", ver.major, ver.minor, ver.patch);

	// Prints the run-time version
	ver = *TTF_Linked_Version();
	LOG_DEBUG( "%s %u.%u.%u", "SDL TTF runtime version", ver.major, ver.minor, ver.patch);
}

void SDL_InitLogoTexture(){
	if(!g_pRenderer)
		return;
	if(g_config.logoImgPath.empty()){
		return;
	}
	LOG_INFO( "init logo overlay..");

	std::string logopath = g_config.logoImgPath;
	SDL_Surface *temp = NULL;
	temp = IMG_Load(logopath.c_str());

	if ( !temp ){
		LOG_INFO( "IMG_Load [%s] failed: %s", logopath.c_str(), SDL_GetError () );
	}else{
		g_ctx.logo.width=temp->w;
		g_ctx.logo.height=temp->h;

		//le dimensioni del logo vengono accordate in rapporto ad un video largo 800 pixel
		g_ctx.logo.sdl_rect.h = (int)(g_ctx.logo.height * (g_config.width / 800.0));
		g_ctx.logo.sdl_rect.w = (int)(g_ctx.logo.width * (g_config.width / 800.0));
		switch(g_config.logoPosition){ 
			case LOGO_TOP_LEFT:
				g_ctx.logo.sdl_rect.y = 0;
				g_ctx.logo.sdl_rect.x = 0;
				break;
			case LOGO_TOP_RIGHT:
			default:
				g_ctx.logo.sdl_rect.y = 0;
				g_ctx.logo.sdl_rect.x = g_config.width - (g_ctx.logo.width * (g_config.width / 800.0));
				break;
			case LOGO_BOTTOM_LEFT:
				g_ctx.logo.sdl_rect.y =  g_config.height - g_ctx.logo.height * (g_config.width / 800.0);
				g_ctx.logo.sdl_rect.x = 0;
				break;
			case LOGO_BOTTOM_RIGHT:
				g_ctx.logo.sdl_rect.y = g_config.height - g_ctx.logo.height * (g_config.width / 800.0);
				g_ctx.logo.sdl_rect.x = g_config.width - (g_ctx.logo.width * (g_config.width / 800.0));
				break;
		}

		LOG_INFO(  "IMG_Load [%s] [%d x %d][%d BitsPerPixel][%d BytesPerPixel]", logopath.c_str(), temp->w, temp->h, temp->format->BitsPerPixel, temp->format->BytesPerPixel);
		LOG_INFO(  "SDL_InitLogoTexture [logoPosition:%d] [x:%d, y:%d, w:%d, h:%d]", g_config.logoPosition, g_ctx.logo.sdl_rect.x, g_ctx.logo.sdl_rect.y, g_ctx.logo.sdl_rect.w, g_ctx.logo.sdl_rect.h);
 
		g_ctx.logo.sdl_texture = SDL_CreateTextureFromSurface(g_pRenderer, temp);

		SDL_FreeSurface(temp);

	}
}

void SDL_InitMaskTexture(){
	if(!g_pRenderer)
		return;
	if(g_config.maskImgPath.empty()){
		return;
	}
	LOG_INFO( "init mask overlay..");

	std::string maskpath = g_config.maskImgPath;
	SDL_Surface *temp = NULL;
	temp = IMG_Load(maskpath.c_str());

	if ( !temp ){
		LOG_INFO( "IMG_Load [%s] failed: %s", maskpath.c_str(), SDL_GetError () );
	}else{
		g_ctx.mask.width=temp->w;
		g_ctx.mask.height=temp->h;

		LOG_INFO(  "IMG_Load [%s] [%d x %d][%d BitsPerPixel][%d BytesPerPixel]", maskpath.c_str(), temp->w, temp->h, temp->format->BitsPerPixel, temp->format->BytesPerPixel);

		g_ctx.mask.sdl_texture = SDL_CreateTextureFromSurface(g_pRenderer, temp);

		SDL_FreeSurface(temp);

	}
}








void SDL_InitSplash(){
	if(!g_pRenderer)
		return;
	std::string splashdir = g_config.splashImgDir;
	std::string splashpath = "";
	SDL_Surface *temp = NULL;
	if(splashdir == ""){
		char* dir;
		dir =new char[1000];
		GetModuleFileName(NULL, dir, 1000);

		if(dir != NULL){
			std::string exepath = dir;
			std::size_t found = exepath.find_last_of("/\\");

			if(found != string::npos){
				splashdir = exepath.substr(0, found+1);
			}else{
				splashdir = std::string("./");
			}
		}else{
			splashdir = std::string("./");
		}
		delete dir;
		dir=NULL;

		splashpath = splashdir + std::string("splash.bmp");
		temp = SDL_LoadBMP ( splashpath.c_str() );
	}else{
		splashpath = splashdir + std::string("splash.bmp");
		temp = SDL_LoadBMP ( splashpath.c_str() );
		if ( !temp ){
			LOG_INFO( "SDL_LoadBMP [%s] failed: %s; retry with default", splashpath.c_str(), SDL_GetError () );

			char* dir;
			dir =new char[1000];
			GetModuleFileName(NULL, dir, 1000);

			if(dir != NULL){
				std::string exepath = dir;
				std::size_t found = exepath.find_last_of("/\\");

				if(found != string::npos){
					splashdir = exepath.substr(0, found+1);
				}else{
					splashdir = std::string("./");
				}
			}else{
				splashdir = std::string("./");
			}
			delete dir;
			dir=NULL;

			splashpath = splashdir + std::string("splash.bmp");
			temp = SDL_LoadBMP ( splashpath.c_str() );
		}
	}
	if ( !temp ){
		LOG_DEBUG( "SDL_LoadBMP [%s] failed: %s", splashpath.c_str(), SDL_GetError () );
	}else{
//		SDL_Surface *temp2 = SDL_ConvertSurfaceFormat(temp, SDL_PIXELFORMAT_RGB24, 0);
//		g_ctx.splash_surf = SDL_ScaleSurface(temp2, g_config.width, g_config.height);
//		LOG_DEBUG( "SDL_LoadBMP: loaded %s", splashpath.c_str());
		g_ctx.splash.sdl_texture = SDL_CreateTextureFromSurface(g_pRenderer, temp);
		LOG_DEBUG( "SDL_LoadBMP: loaded %s", splashpath.c_str());
//		SDL_FreeSurface(temp2);
		SDL_FreeSurface(temp);
	}
}

void SDL_ShowLogo(){
	if(!g_pRenderer){
		return;
	}
	if(g_ctx.logo.sdl_texture){
		if(g_config.bLogoBlink){
			time_t now = time(NULL);
			if(now % 2) return;
		}
		if(SDL_RenderCopy(g_pRenderer, g_ctx.logo.sdl_texture, NULL, &g_ctx.logo.sdl_rect) < 0){
			LOG_ERROR( "SDL_RenderCopy of logo texture FAILED: %s", SDL_GetError());
		}
	}
}

void SDL_ShowMask(){
	if(!g_pRenderer){
		return;
	}
	if(g_ctx.mask.sdl_texture){
		if(SDL_RenderCopy(g_pRenderer, g_ctx.mask.sdl_texture, NULL, &g_ctx.displayRect) < 0){
			LOG_ERROR( "SDL_RenderCopy of mask texture FAILED: %s", SDL_GetError());
		}
	}
}







void SDL_ShowBorder(){
	if(!g_pRenderer){
		return;
	}
	if(g_config.border_size > 0){
		int R=g_config.border_color.R;
		int G=g_config.border_color.G;
		int B=g_config.border_color.B;

        SDL_SetRenderDrawColor(g_pRenderer, R, G, B, SDL_ALPHA_OPAQUE);
		for(int i=0; i<g_config.border_size; i++){
			//up horz
			SDL_RenderDrawLine(g_pRenderer, 0, i, g_config.width, i);
			//right vert
			SDL_RenderDrawLine(g_pRenderer, g_config.width-1-i, 0, g_config.width-1-i, g_config.height-1);
			//down horz
			SDL_RenderDrawLine(g_pRenderer, 0, g_config.height-1-i, g_config.width, g_config.height-1-i);
			//left vert
			SDL_RenderDrawLine(g_pRenderer, i, 0, i, g_config.height-1);
		}

	}
}



void SDL_ShowLabel(){
	if(g_ctx.label_changed)
	{
		SDL_InitTextOverlay();
		g_ctx.label_changed=false;
	}
	if(!g_pRenderer){
		return;
	}
	if((g_ctx.label.sdl_texture)&&(g_ctx.label.sdl_rect.y < g_config.height)){
#ifdef LOG_ALL
		LOG_PARANOIC("blitting label.. ");
#endif
		if(SDL_RenderCopy(g_pRenderer, g_ctx.label.sdl_texture, NULL, &g_ctx.label.sdl_rect) < 0){
			LOG_ERROR( "SDL_RenderCopy of overlay text texture FAILED: %s", SDL_GetError());
		}
	}
}
void SDL_ShowSplash(){
	if(!g_pRenderer){
	 	LOG_ERROR( "none renderer to write in");
		return;
	}
	if(g_ctx.splash.sdl_texture){
//	 	LOG_INFO( "blitting splash image..");


		if(SDL_RenderCopy(g_pRenderer, g_ctx.splash.sdl_texture, NULL, &g_ctx.displayRect) < 0){
			LOG_ERROR( "SDL_RenderCopy of splash texture FAILED: %s", SDL_GetError());
		}

		if(g_ctx.label.sdl_texture){
			if(SDL_RenderCopy(g_pRenderer, g_ctx.label.sdl_texture, NULL, &g_ctx.label.sdl_rect) < 0){
				LOG_ERROR( "SDL_RenderCopy of label texture FAILED: %s", SDL_GetError());
			}	
		}
		g_timeRenderSplash = time(NULL);
        SDL_RenderPresent(g_pRenderer);
//		SDL_Delay(200);
	}else{
	 	LOG_ERROR( "none splash image to display");
		SDL_Delay(200);
	}
}

void SDL_Release(){
    /*
     * Close window and clean up libSDL
     */
	FreeVideoTexture(&g_ctx.splash);
	FreeVideoTexture(&g_ctx.label);
	FreeVideoTexture(&g_ctx.logo);
	FreeVideoTexture(&g_ctx.mask);

	if(g_ctx.mutex){
		LOG_DEBUG( "SDL_DestroyMutex..");
		SDL_DestroyMutex(g_ctx.mutex);
	}

	if(g_ctx.screenshot_surf){
		LOG_DEBUG(  "SDL_FreeSurface of screenshot..");
		SDL_FreeSurface(g_ctx.screenshot_surf);
		g_ctx.screenshot_surf=NULL;
	}

	LOG_DEBUG( "SDL_Quit..");
    SDL_Quit();
//    SDL_QuitSubSystem(SDL_INIT_VIDEO); 
	LOG_DEBUG( "TTF_Quit..");
	TTF_Quit();
}

//funzione per l'always on top
static HWND GetSDLWindow(void)
{
	if(g_pWindow == NULL)
		return NULL;
	SDL_SysWMinfo wmInfo;
	SDL_VERSION(&wmInfo.version);
	if(SDL_GetWindowWMInfo(g_pWindow, &wmInfo) == SDL_TRUE)
		return wmInfo.info.win.window;
	return NULL;
}


bool SDL_Configure(int x, int y, int w, int h)
{
	LOG_DEBUG( "SDL_Configure..");
	g_ctx.mutex = SDL_CreateMutex();
	// disattiva il cursore del mouse sopra 
	SDL_ShowCursor(SDL_DISABLE);


	int options = 0;
//	options |=   SDL_WINDOW_ALLOW_HIGHDPI;
	if(g_config.borderLess)
		options |=   SDL_WINDOW_BORDERLESS;
	g_pWindow = SDL_CreateWindow("AutostradeTech Live FFviewer", x, y, w, h, options);
    if(!g_pWindow)
    {
        LOG_INFO( "cannot create window");
        return false;
    }

//	g_pRenderer = SDL_CreateRenderer( g_pWindow, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_TARGETTEXTURE);
//	g_pRenderer = SDL_CreateRenderer( g_pWindow, -1, SDL_RENDERER_SOFTWARE );
	g_pRenderer = SDL_CreateRenderer( g_pWindow, -1, SDL_RENDERER_ACCELERATED );
/*
	int h1, w1;
	SDL_GetWindowSize(g_pWindow, &w1, &h1);
	LOG_DEBUG(  "SDL_GetWindowSize [w=%d, h=%d]..", w1, h1);
	SDL_GL_GetDrawableSize(g_pWindow, &w1, &h1);
	LOG_DEBUG(  "SDL_GL_GetDrawableSize [w=%d, h=%d]..", w1, h1);
	SDL_GetRendererOutputSize(g_pRenderer, &w1, &h1);
	LOG_DEBUG(  "SDL_GetRendererOutputSize [w=%d, h=%d]..", w1, h1);
*/
	HWND hWnd   = GetSDLWindow();
	if(g_config.topmost){
		//always on top
//		SetWindowPos(hWnd, HWND_NOTOPMOST, x, y, w, h, SWP_NOMOVE|SWP_NOSIZE);
		SetWindowPos(hWnd, HWND_TOPMOST, x, y, w, h, SWP_NOMOVE|SWP_NOSIZE);
	}else{
		LOG_INFO( "Disabilito la finestra TOPMOST");
		SetWindowPos(hWnd, HWND_NOTOPMOST, x, y, w, h, SWP_NOMOVE|SWP_NOSIZE|SWP_NOOWNERZORDER);
	}
/*
	//infine allo screenshot
	if(g_config.screenshot != ""){
		g_ctx.screenshot_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

		g_ctx.nSnapshotWidth = w;
		g_ctx.nSnapshotHeight = h;
		if((h > 0)&&(w > 500)){
			if((w / (h * 1.0)) > 1.5){ //16:9
				g_ctx.nSnapshotWidth = 640;
				g_ctx.nSnapshotHeight = 360;
			}else{ // 4:3
				g_ctx.nSnapshotWidth = 352;
				g_ctx.nSnapshotHeight = 288;
			}
		}
	}
*/
	//infine allo screenshot
	if(g_config.screenshot != ""){
		LOG_PARANOIC("creating RGB screenshot surface..");
		g_ctx.screenshot_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

		g_ctx.nSnapshotWidth = w;
		g_ctx.nSnapshotHeight = h;
		if((h > 0)&&(w > 500)){
			if((w / (h * 1.0)) > 1.5){ //16:9
				g_ctx.nSnapshotWidth = 640;
				g_ctx.nSnapshotHeight = 360;
			}else{ // 4:3
				g_ctx.nSnapshotWidth = 352;
				g_ctx.nSnapshotHeight = 288;
			}
		}
	}
	return true;
}



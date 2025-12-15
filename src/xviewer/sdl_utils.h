#pragma once

#include "stdafx.h"
#include "xviewer_common.h"
#include "common_utils.h"
#include "SDL_image.h"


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

bool SDL_InitText1RowWithLowerBand(){
	if(g_config.label1.empty())
		return false;

	g_ctx.label_width = g_config.width;
	g_ctx.label_height = (int)(((g_config.height * 15.0)/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)fontsize/10; 

	std::string text = std::string(" ") + g_config.label1;

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_INFO( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);	


	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;	
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 

//	if(!(TTF_SurfaceText = TTF_RenderText_Shaded(ttfont, text.c_str(), g_textOverlay.foregroundColor, g_textOverlay.backgroundColor)))	
	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}	
	if(!(TTF_SurfaceShadow = TTF_RenderText_Shaded(ttfont, text.c_str(), shadowColor, backgroundColor)))	
//	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), g_textOverlay.shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());		
		return false;	
	}
	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, g_config.height);
	h += g_config.height / 100;
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, g_config.width-offset_x);


	g_ctx.label_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, g_config.width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	SDL_FillRect(g_ctx.label_surf, NULL, SDL_MapRGB(g_ctx.label_surf->format, backgroundColor.r, backgroundColor.g, backgroundColor.b));

	SDL_SetAlpha(TTF_SurfaceText, SDL_SRCALPHA, 128);


	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text..");
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	g_ctx.label_height=h;
	g_ctx.label_width=g_config.width;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y=g_config.height - h;
	g_ctx.label_rect.h=g_ctx.label_height;
	g_ctx.label_rect.w=g_ctx.label_width;
	g_ctx.label_rect.x=g_ctx.label_x;
	g_ctx.label_rect.y=g_ctx.label_y;

	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][band RGB: %d,%d,%d][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]",  g_config.width, h, text.c_str(), backgroundColor.r, backgroundColor.g, backgroundColor.b, foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	return true;
}

bool SDL_InitText1RowWithFloatingBand(){
	if(g_config.label1.empty())
		return false;

	int frame_width = g_config.width;
	int frame_height = g_config.height;
	if((g_config.zoom_w > 0) && (g_config.zoom_h > 0)){
		frame_width  = (int)((100.0 / g_config.zoom_w) * g_config.width);
		frame_height = (int)((100.0 / g_config.zoom_h) * g_config.height);
	}
	g_ctx.label_width = frame_width;
//	g_ctx.label_height = (int)(((frame_height * 15.0)/300.0) + 0.5);
	g_ctx.label_height = (int)(((frame_height * (14.0 + g_config.font))/300.0) + 0.5);

	LOG_INFO( "SDL_InitText1RowWithFloatingBand (frame %d x %d)(label %d x %d)", frame_width, frame_height, g_ctx.label_width, g_ctx.label_height);

	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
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
	LOG_INFO( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);	


	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;	
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	foregroundColor.unused = g_config.text_color.A;
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	shadowColor.unused = g_config.shadow_color.A;
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
	backgroundColor.unused = g_config.background_color.A;

	if(!(TTF_SurfaceText = TTF_RenderText_Shaded(ttfont, text.c_str(), foregroundColor, backgroundColor)))	
//	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());		
		return false;	
	}	
	if(!(TTF_SurfaceShadow = TTF_RenderText_Shaded(ttfont, text.c_str(), shadowColor, backgroundColor)))	
//	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), g_textOverlay.shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());		
		return false;	
	}
	SDL_SetAlpha(TTF_SurfaceText, SDL_SRCALPHA, 255);
	SDL_SetColorKey(TTF_SurfaceText, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceText->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));
	SDL_SetAlpha(TTF_SurfaceShadow, SDL_SRCALPHA, 255);
	SDL_SetColorKey(TTF_SurfaceShadow, SDL_SRCCOLORKEY, SDL_MapRGBA(TTF_SurfaceShadow->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));

	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, frame_height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, frame_width-offset_x);


	g_ctx.label_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, frame_width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	SDL_FillRect(g_ctx.label_surf, NULL, SDL_MapRGBA(g_ctx.label_surf->format, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.unused));

	SDL_SetAlpha(g_ctx.label_surf, SDL_SRCALPHA, 255);


	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow.. [bpp:%d][alpha:%d]", TTF_SurfaceShadow->format->BytesPerPixel, TTF_SurfaceShadow->format->alpha);
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text.. [bpp:%d][alpha:%d]", TTF_SurfaceText->format->BytesPerPixel, TTF_SurfaceText->format->alpha);
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = frame_height / 100;
	offset += offset % 2;
	g_ctx.label_height = h;
	g_ctx.label_width = frame_width;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y = frame_height - h - offset;
	g_ctx.label_rect.h=g_ctx.label_height;
	g_ctx.label_rect.w=g_ctx.label_width;
	g_ctx.label_rect.x=g_ctx.label_x;
	g_ctx.label_rect.y=g_ctx.label_y;

	LOG_INFO( "created TrueType Text Overlay [pos: x=%d y=%d][size: %d x %d][%s][band RGB: %d,%d,%d][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]", g_ctx.label_x, g_ctx.label_y,  g_config.width, h, text.c_str(), backgroundColor.r, backgroundColor.g, backgroundColor.b, foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	LOG_INFO( "label_rect [pos: x=%d y=%d][size: %d x %d]", g_ctx.label_rect.x, g_ctx.label_rect.y, g_ctx.label_rect.w, g_ctx.label_rect.h);
	return true;
}



bool SDL_InitText1RowWithFloatingBand_old(){
	if(g_config.label1.empty())
		return false;

	g_ctx.label_width = g_config.width;
	g_ctx.label_height = (int)(((g_config.height * 15.0)/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)fontsize/10; 

	std::string text = std::string(" ") + g_config.label1;

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_INFO( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);	


	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;	
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 

//	if(!(TTF_SurfaceText = TTF_RenderText_Shaded(ttfont, text.c_str(), g_textOverlay.foregroundColor, g_textOverlay.backgroundColor)))	
	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}	
	if(!(TTF_SurfaceShadow = TTF_RenderText_Shaded(ttfont, text.c_str(), shadowColor, backgroundColor)))	
//	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), g_textOverlay.shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());		
		return false;	
	}
	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, g_config.height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, g_config.width-offset_x);


	g_ctx.label_surf = SDL_CreateRGBSurface(SDL_SWSURFACE, g_config.width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	SDL_FillRect(g_ctx.label_surf, NULL, SDL_MapRGB(g_ctx.label_surf->format, backgroundColor.r, backgroundColor.g, backgroundColor.b));

	SDL_SetAlpha(TTF_SurfaceText, SDL_SRCALPHA, 128);


	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text..");
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = g_config.height / 100;
	offset += offset % 2;
	g_ctx.label_height=h;
	g_ctx.label_width=g_config.width;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y=g_config.height - h - offset;
	g_ctx.label_rect.h=g_ctx.label_height;
	g_ctx.label_rect.w=g_ctx.label_width;
	g_ctx.label_rect.x=g_ctx.label_x;
	g_ctx.label_rect.y=g_ctx.label_y;

	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][band RGB: %d,%d,%d][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]",  g_config.width, h, text.c_str(), backgroundColor.r, backgroundColor.g, backgroundColor.b, foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	return true;
}

bool SDL_InitText1RowWithBackground(){
	if(g_config.label1.empty())
		return false;
	g_ctx.label_width = g_config.width;
	g_ctx.label_height = (int)(((g_config.height * 15.0)/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)fontsize/10; 

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_INFO( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);

	std::string text = std::string(" ") + g_config.label1 + std::string(" ");

	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 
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
	if(!(TTF_SurfaceShadow = TTF_RenderText_Shaded(ttfont, text.c_str(), shadowColor, backgroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());		
		TTF_CloseFont(ttfont);
		return false;	
	}

	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, g_config.height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, g_config.width-offset_x);

	// create new image with alpha
	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	SDL_SetAlpha(temp2, 0, 0);
	SDL_SetAlpha(TTF_SurfaceShadow, 0, 0);

	g_ctx.label_surf = SDL_DisplayFormatAlpha(temp2);
	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text..");
	if(SDL_BlitSurface(TTF_SurfaceText, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = g_config.height / 100;
	offset += offset % 2;
	g_ctx.label_height=h;
	g_ctx.label_width=w;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y=g_config.height - h - offset;
	g_ctx.label_rect.h=g_ctx.label_height;
	g_ctx.label_rect.w=g_ctx.label_width;
	g_ctx.label_rect.x=g_ctx.label_x;
	g_ctx.label_rect.y=g_ctx.label_y;

	SDL_FreeSurface(temp2);

	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]",  g_config.width, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	return true;
}


bool SDL_InitText1RowTransparent(){
	if(g_config.label1.empty())
		return false;
	std::string text = std::string(" ") + g_config.label1;

	g_ctx.label_width = g_config.width;
	g_ctx.label_height = (int)(((g_config.height * 15.0)/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)fontsize/10; 

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_INFO( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);	

	SDL_Surface *TTF_SurfaceText, *TTF_SurfaceShadow;
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 

	if(!(TTF_SurfaceText = TTF_RenderText_Blended(ttfont, text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		TTF_CloseFont(ttfont);
		return false;	
	}	
	if(!(TTF_SurfaceShadow = TTF_RenderText_Blended(ttfont, text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText);	
		SDL_FreeSurface(TTF_SurfaceShadow);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}

	TTF_CloseFont(ttfont);

	int h = min(TTF_SurfaceText->h, g_config.height);
	//l'altezza deve essere pari
	h += h % 2;
	int offset_x = 2;
	int w = min(TTF_SurfaceText->w, g_config.width-offset_x);

	// create new image with alpha
	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, g_config.width, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );


	Uint32 transparentColor = SDL_MapRGBA(temp2->format, 
								(shadowColor.r < 128) ? (shadowColor.r+40) : (shadowColor.r-40), 
								(shadowColor.g < 128) ? (shadowColor.g+40) : (shadowColor.g-40),
								(shadowColor.b < 128) ? (shadowColor.b+40) : (shadowColor.b-40),
								0);
	SDL_FillRect(temp2, NULL, transparentColor);
	SDL_SetAlpha(TTF_SurfaceShadow, 0, 0);

	g_ctx.label_surf = SDL_DisplayFormatAlpha(temp2);
	SDL_Rect rc;
	rc.h=h;
	rc.w=w;
	rc.x=offset_x + shadow_distance;
	rc.y=shadow_distance;

	LOG_DEBUG( "SDL_InitTextBand: blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_DEBUG( "SDL_InitTextBand: blitting text..");
	if(!SDL_BlitNonTransparent(g_ctx.label_surf, TTF_SurfaceText, rc.x, rc.y))
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceText failed");


	SDL_FreeSurface(TTF_SurfaceText);
	SDL_FreeSurface(TTF_SurfaceShadow);

	int offset = g_config.height / 100;
	offset += offset % 2;
	g_ctx.label_height=h;
	g_ctx.label_width=g_config.width;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y=g_config.height - h - offset;
	g_ctx.label_rect.h=g_ctx.label_height;
	g_ctx.label_rect.w=g_ctx.label_width;
	g_ctx.label_rect.x=g_ctx.label_x;
	g_ctx.label_rect.y=g_ctx.label_y;

	SDL_FreeSurface(temp2);

	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]",  g_config.width, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	return true;
}

bool SDL_InitText2RowsTransparent(){
	std::string text = g_config.label1;
	if(text.empty())
		return false;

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

	g_ctx.label_width = g_config.width;
	g_ctx.label_height = (int)(((g_config.height * 15.0)/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)fontsize/10; 


	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_INFO( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);		

	SDL_Surface *TTF_SurfaceText1, *TTF_SurfaceShadow1;	
	SDL_Surface *TTF_SurfaceText2, *TTF_SurfaceShadow2;
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	SDL_Color key;
	key.r = (shadowColor.r < 128) ? (shadowColor.r+40) : (shadowColor.r-40);
	key.g = (shadowColor.g < 128) ? (shadowColor.g+40) : (shadowColor.g-40);
	key.b = (shadowColor.b < 128) ? (shadowColor.b+40) : (shadowColor.b-40);


	if(!(TTF_SurfaceText1 = TTF_RenderText_Blended(ttfont, row1_text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}
	if(!(TTF_SurfaceText2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		SDL_FreeSurface(TTF_SurfaceText2);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());		
		return false;	
	}
	if(!(TTF_SurfaceShadow1 = TTF_RenderText_Blended(ttfont, row1_text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());		
		return false;	
	}
	if(!(TTF_SurfaceShadow2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), shadowColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		SDL_FreeSurface(TTF_SurfaceShadow2);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());		
		return false;	
	}
	TTF_CloseFont(ttfont);

	int h1 = min(TTF_SurfaceText1->h, g_config.height);
	int h2 = min(TTF_SurfaceText2->h, g_config.height);
	//l'altezza deve essere pari
	h1 += h1 % 2;
	h2 += h2 % 2;
	int h = h1 + h2 + 2;
	int offset_x = 2;
	int w1 = min(TTF_SurfaceText1->w + 4, g_config.width-offset_x);
	int w2 = min(TTF_SurfaceText2->w + 4, g_config.width-offset_x);
	int w = max( w1, w2 );

	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	Uint32 transparentColor = SDL_MapRGBA(temp2->format, 
								(shadowColor.r < 128) ? (shadowColor.r+40) : (shadowColor.r-40), 
								(shadowColor.g < 128) ? (shadowColor.g+40) : (shadowColor.g-40),
								(shadowColor.b < 128) ? (shadowColor.b+40) : (shadowColor.b-40),
								0);
	SDL_FillRect(temp2, NULL, transparentColor);
	SDL_SetAlpha(TTF_SurfaceShadow1, 0, 0);
	SDL_SetAlpha(TTF_SurfaceShadow2, 0, 0);

	g_ctx.label_surf = SDL_DisplayFormatAlpha(temp2);
	SDL_Rect rc;
	rc.h=h1;
	rc.w=w1;
	rc.x=offset_x+shadow_distance;
	rc.y=shadow_distance;

	LOG_INFO( "blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow1, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow1 failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_INFO( "blitting text..");
	if(!SDL_BlitNonTransparent(g_ctx.label_surf, TTF_SurfaceText1, rc.x, rc.y))
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceText2 failed");


	rc.h=h2;
	rc.w=w2;
	rc.x=offset_x+shadow_distance;
	rc.y=h1 +2 +shadow_distance;

	LOG_INFO( "blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow2, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow2 failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=h1 +2;
	LOG_INFO( "blitting text..");
	if(!SDL_BlitNonTransparent(g_ctx.label_surf, TTF_SurfaceText2, rc.x, rc.y))
		LOG_ERROR( "SDL_BlitNonTransparent of TTF_SurfaceText2 failed");


	SDL_FreeSurface(TTF_SurfaceText1);
	SDL_FreeSurface(TTF_SurfaceText2);
	SDL_FreeSurface(TTF_SurfaceShadow1);
	SDL_FreeSurface(TTF_SurfaceShadow2);


	int offset = g_config.height / 100;
	offset += offset % 2;
	g_ctx.label_height=h;
	g_ctx.label_width=w;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y=g_config.height - h - offset;
	g_ctx.label_rect.h=g_ctx.label_height;
	g_ctx.label_rect.w=g_ctx.label_width;
	g_ctx.label_rect.x=g_ctx.label_x;
	g_ctx.label_rect.y=g_ctx.label_y;

	SDL_FreeSurface(temp2);

	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]",  w, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	return true;
}

bool SDL_InitText2RowsWithBackground(){
	if(g_config.label1.empty())
		return false;
	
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

	g_ctx.label_width = g_config.width;
	g_ctx.label_height = (int)(((g_config.height * 15.0)/300.0) + 0.5);
	std::string font = g_config.fontpath;
	int fontsize = (int) ((g_ctx.label_height * 14.0 / 16.0) + 0.5);
	if(fontsize < 12)
		fontsize = 12;
	//la spaziatura dell'ombra seve essere proporzionale alla grandendezza del font
	int shadow_distance = (int)fontsize/10; 

	TTF_Font *ttfont = TTF_OpenFont(font.c_str(), fontsize);	
	if(!ttfont)	
	{		
		LOG_ERROR( "the font could not be opened: %s", TTF_GetError());	
		return false;	
	}
	LOG_INFO( "loaded font: %s (size %d; shadow distance %d)", font.c_str(), fontsize, shadow_distance);

	SDL_Surface *TTF_SurfaceText1, *TTF_SurfaceShadow1;	
	SDL_Surface *TTF_SurfaceText2, *TTF_SurfaceShadow2;
	SDL_Color foregroundColor;
	foregroundColor.r = g_config.text_color.R;
	foregroundColor.g = g_config.text_color.G;
	foregroundColor.b = g_config.text_color.B; 
	SDL_Color shadowColor;
	shadowColor.r = g_config.shadow_color.R;
	shadowColor.g = g_config.shadow_color.G;
	shadowColor.b = g_config.shadow_color.B; 
	SDL_Color backgroundColor;
	backgroundColor.r = g_config.background_color.R;
	backgroundColor.g = g_config.background_color.G;
	backgroundColor.b = g_config.background_color.B; 

	if(!(TTF_SurfaceText1 = TTF_RenderText_Blended(ttfont, row1_text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	if(!(TTF_SurfaceText2 = TTF_RenderText_Blended(ttfont, row2_text.c_str(), foregroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);		
		SDL_FreeSurface(TTF_SurfaceText2);		
		LOG_ERROR( "TTF_RenderText_Blended FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	if(!(TTF_SurfaceShadow1 = TTF_RenderText_Shaded(ttfont, row1_text.c_str(), shadowColor, backgroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());	
		TTF_CloseFont(ttfont);
		return false;	
	}
	if(!(TTF_SurfaceShadow2 = TTF_RenderText_Shaded(ttfont, row2_text.c_str(), shadowColor, backgroundColor)))	
	{		
		SDL_FreeSurface(TTF_SurfaceText1);	
		SDL_FreeSurface(TTF_SurfaceText2);	
		SDL_FreeSurface(TTF_SurfaceShadow1);
		SDL_FreeSurface(TTF_SurfaceShadow2);
		LOG_ERROR( "TTF_RenderText_Shaded FAILED: %s", TTF_GetError());		
		TTF_CloseFont(ttfont);
		return false;	
	}
	TTF_CloseFont(ttfont);

	int h1 = min(TTF_SurfaceText1->h, g_config.height);
	int h2 = min(TTF_SurfaceText2->h, g_config.height);
	//l'altezza deve essere pari
	h1 += h1 % 2;
	h2 += h2 % 2;
	int h = h1 + h2 + 2;
	int offset_x = 2;
	int w1 = min(TTF_SurfaceText1->w + 4, g_config.width-offset_x);
	int w2 = min(TTF_SurfaceText2->w + 4, g_config.width-offset_x);
	int w = max( w1, w2 );

	SDL_Surface* temp2 = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32, g_ctx.bmask, g_ctx.gmask, g_ctx.rmask, g_ctx.amask );

	Uint32 transparentColor = SDL_MapRGBA(temp2->format, 
								(shadowColor.r < 128) ? (shadowColor.r+40) : (shadowColor.r-40), 
								(shadowColor.g < 128) ? (shadowColor.g+40) : (shadowColor.g-40),
								(shadowColor.b < 128) ? (shadowColor.b+40) : (shadowColor.b-40),
								0);
	SDL_FillRect(temp2, NULL, transparentColor);
	SDL_SetAlpha(TTF_SurfaceShadow1, 0, 0);
	SDL_SetAlpha(TTF_SurfaceShadow2, 0, 0);

	g_ctx.label_surf = SDL_DisplayFormatAlpha(temp2);

	SDL_Rect rc;
	rc.h=h1;
	rc.w=w1;
	rc.x=offset_x + shadow_distance;
	rc.y=shadow_distance;

	LOG_INFO( "blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow1, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow1 failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=0;
	LOG_INFO( "blitting text..");
	if(SDL_BlitSurface(TTF_SurfaceText1, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText1 failed: %s", SDL_GetError());


	rc.h=h2;
	rc.w=w2;
	rc.x=offset_x + shadow_distance;
	rc.y=h1 +2 + shadow_distance;

	LOG_INFO( "blitting shadow..");
	if(SDL_BlitSurface(TTF_SurfaceShadow2, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceShadow2 failed: %s", SDL_GetError());

	rc.x=offset_x;
	rc.y=h1 +2;
	LOG_INFO( "blitting text..");
	if(SDL_BlitSurface(TTF_SurfaceText2, NULL, g_ctx.label_surf, &rc) < 0)
		LOG_ERROR( "SDL_BlitSurface of TTF_SurfaceText2 failed: %s", SDL_GetError());


	SDL_FreeSurface(TTF_SurfaceText1);
	SDL_FreeSurface(TTF_SurfaceText2);
	SDL_FreeSurface(TTF_SurfaceShadow1);
	SDL_FreeSurface(TTF_SurfaceShadow2);

	int offset = g_config.height / 100;
	offset += offset % 2;
	g_ctx.label_height=h;
	g_ctx.label_width=w;
	g_ctx.label_x=0;
//	g_ctx.label_y=offset;
	g_ctx.label_y=g_config.height - h - offset;
	g_ctx.label_rect.h=g_ctx.label_height;
	g_ctx.label_rect.w=g_ctx.label_width;
	g_ctx.label_rect.x=g_ctx.label_x;
	g_ctx.label_rect.y=g_ctx.label_y;

	SDL_FreeSurface(temp2);


	LOG_INFO( "created TrueType Text Overlay [size: %d x %d][%s][text RGB: %d,%d,%d][text shadow RGB: %d,%d,%d]",  w, h, text.c_str(), foregroundColor.r, foregroundColor.g, foregroundColor.b, shadowColor.r, shadowColor.g, shadowColor.b);
	return true;
}


bool SDL_InitTextOverlay(){
	if(g_config.label_policy == LABEL_POLICY_NONE){
		return false;
	}

	if(g_ctx.label_surf){
		LOG_INFO( "SDL_FreeSurface of label..");
		SDL_FreeSurface(g_ctx.label_surf);
		g_ctx.label_surf = NULL;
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


bool SDL_ChangeTextOverlay(std::string newlabel){
	if(g_config.label_policy == LABEL_POLICY_NONE){
		return false;
	}
	if(newlabel.empty())
		return false;


	g_config.label1 = newlabel;

    SDL_LockMutex(g_ctx.mutex);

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

    SDL_UnlockMutex(g_ctx.mutex);

	return true;
}


void SDL_SaveShot(){
	if(g_config.screenshot == "")
		return;

	time_t entry = time(NULL);
	if (entry - g_timeSaveScreenshot <= g_config.screenshotFreq)
		return;

 	LOG_DEBUG( "saving screenshot..");
	CxImage img;
	if((g_ctx.screenshot_surf)&&(g_pScreen)){
		if(SDL_BlitSurface(g_pScreen, NULL, g_ctx.screenshot_surf, NULL) < 0){
			LOG_INFO( "SDL_BlitSurface of screenshot failed: %s", SDL_GetError());
			return;
		}
		img.CreateFromArray((BYTE*)g_ctx.screenshot_surf->pixels, 
							g_ctx.screenshot_surf->w, 
							g_ctx.screenshot_surf->h, 
							g_ctx.screenshot_surf->format->BitsPerPixel,
							g_ctx.screenshot_surf->pitch,
							true);
	}

//		SDL_SaveBMP(g_pScreen, g_config.screenshot.c_str());



	if(img.IsValid())
	{
		std::string shotpath = g_config.screenshot;
		if((g_ctx.nSnapshotHeight != g_ctx.screenshot_surf->h)||(g_ctx.nSnapshotWidth != g_ctx.screenshot_surf->w)){
			CxImage scaled_img;
			img.Resample(g_ctx.nSnapshotWidth, g_ctx.nSnapshotHeight, 1, &scaled_img);
			if(scaled_img.Save(shotpath.c_str()))
			{
				LOG_VERBOSE( "image %s saved", g_config.screenshot.c_str());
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
	LOG_DEBUG( "screenshot duration: %ld millis", g_timeSaveScreenshot - entry);

}

void SDL_PrintVersions() {
	SDL_version ver;

	// Prints the compile time version
	SDL_VERSION(&ver);
	LOG_INFO( "%s %u.%u.%u", "SDL compile-time version", ver.major, ver.minor, ver.patch);

	// Prints the run-time version
	ver = *SDL_Linked_Version();
	LOG_INFO( "%s %u.%u.%u", "SDL runtime version", ver.major, ver.minor, ver.patch);

}
void SDL_TTF_PrintVersions() {
	SDL_version ver;

	// Prints the compile time version
	TTF_VERSION(&ver);
	LOG_INFO( "%s %u.%u.%u", "SDL TTF compile-time version", ver.major, ver.minor, ver.patch);

	// Prints the run-time version
	ver = *TTF_Linked_Version();
	LOG_INFO( "%s %u.%u.%u", "SDL TTF runtime version", ver.major, ver.minor, ver.patch);

}

void SDL_InitLogo(){
	if(g_config.logoImgPath.empty())
		return;
	std::string logopath = g_config.logoImgPath;
//	g_ctx.logo_surf = IMG_Load(logopath.c_str());
	SDL_Surface *temp = IMG_Load(logopath.c_str());
//	textureImage = SDL_LoadBMP ( logopath.c_str() );

	if ( !temp ){
		LOG_INFO( "IMG_Load [%s] failed: %s", logopath.c_str(), SDL_GetError () );
	}else{
		g_ctx.logo_width=temp->w;
		g_ctx.logo_height=temp->h;

		//le dimensioni del logo vengono accordate in rapporto ad un video largo 800 pixel
		switch(g_config.logoPosition){ 
			case LOGO_TOP_LEFT:
				g_ctx.logo_rect.top = 0;
				g_ctx.logo_rect.left = 0;
				g_ctx.logo_rect.bottom = g_ctx.logo_height * (g_config.width / 800.0);
				g_ctx.logo_rect.right = g_ctx.logo_width * (g_config.width / 800.0);
				break;
			case LOGO_TOP_RIGHT:
			default:
				g_ctx.logo_rect.top = 0;
				g_ctx.logo_rect.left = g_config.width - (g_ctx.logo_width * (g_config.width / 800.0));
				g_ctx.logo_rect.bottom = g_ctx.logo_height * (g_config.width / 800.0);
				g_ctx.logo_rect.right = g_config.width;
				break;
			case LOGO_BOTTOM_LEFT:
				g_ctx.logo_rect.top =  g_config.height - g_ctx.logo_height * (g_config.width / 800.0);
				g_ctx.logo_rect.left = 0;
				g_ctx.logo_rect.bottom = g_config.height;
				g_ctx.logo_rect.right = g_ctx.logo_width * (g_config.width / 800.0);
				break;
			case LOGO_BOTTOM_RIGHT:
				g_ctx.logo_rect.top = g_config.height - g_ctx.logo_height * (g_config.width / 800.0);
				g_ctx.logo_rect.left = g_config.width - (g_ctx.logo_width * (g_config.width / 800.0));
				g_ctx.logo_rect.bottom = g_config.height;
				g_ctx.logo_rect.right = g_config.width;
				break;
		}
		g_ctx.logo_x = (int)g_ctx.logo_rect.left;
		g_ctx.logo_y = (int)g_ctx.logo_rect.top;
		g_ctx.logo_width = (int)(g_ctx.logo_rect.right - g_ctx.logo_rect.left);
		g_ctx.logo_height = (int)(g_ctx.logo_rect.bottom - g_ctx.logo_rect.top);

		LOG_INFO(  "IMG_Load [%s] [%d x %d][%d BitsPerPixel][%d BytesPerPixel][%d alpha]", logopath.c_str(), temp->w, temp->h, temp->format->BitsPerPixel, temp->format->BytesPerPixel, temp->format->alpha);
//		SDL_Surface *temp2 = SDL_DisplayFormat(temp);
		SDL_Surface *temp2 = SDL_DisplayFormatAlpha(temp);
		
		SDL_FreeSurface(temp);
		g_ctx.logo_surf = SDL_ScaleSurface(temp2, g_ctx.logo_width, g_ctx.logo_height);
		SDL_FreeSurface(temp2);

		LOG_INFO(  "SDL_InitLogo [logoPosition:%d] [x:%d, y:%d, w:%d, h:%d]", g_config.logoPosition, g_ctx.logo_x, g_ctx.logo_y, g_ctx.logo_width, g_ctx.logo_height);
 

	}
}



void SDL_InitSplash(){
	std::string splashdir = g_config.splashImgDir;
	std::string splashpath = "";
	SDL_Surface *temp = NULL;
	if(!g_config.splashImgPath.empty()){
		splashpath = g_config.splashImgPath;
		temp = SDL_LoadBMP ( splashpath.c_str() );
	}else if(splashdir == ""){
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
		LOG_INFO( "SDL_LoadBMP [%s] failed: %s", splashpath.c_str(), SDL_GetError () );
	}else{
		SDL_Surface *temp2 = SDL_DisplayFormat(temp);
		SDL_FreeSurface(temp);
		g_ctx.splash_surf = SDL_ScaleSurface(temp2, g_config.width, g_config.height);
		LOG_INFO( "SDL_LoadBMP: loaded %s", splashpath.c_str());
		SDL_FreeSurface(temp2);
	}
}
bool SDL_ShowVideoTexture(CVlcPlayer *pPlayer){
	if(!pPlayer)
		return false;
	SDL_LockMutex(pPlayer->mutex);
	if(pPlayer->put_count <= pPlayer->get_count){
		LOG_PARANOIC( "SDL_ShowVideoTexture skip");
		SDL_UnlockMutex(pPlayer->mutex);
		return false;
	}
	if(pPlayer->packed_surf){
		LOG_PARANOIC( "SDL_ShowVideoTexture src [pos: x=%d, y=%d, size: %d x %d] ->  SDL_BlitSurface   dst [pos: x=%d, y=%d, size: %d x %d]..", pPlayer->frame_rect.x, pPlayer->frame_rect.y, pPlayer->frame_rect.w, pPlayer->frame_rect.h, pPlayer->displayRect.x, pPlayer->displayRect.y, pPlayer->displayRect.w, pPlayer->displayRect.h);
		SDL_Rect dst = pPlayer->displayRect;
		if(SDL_BlitSurface(pPlayer->packed_surf, &pPlayer->frame_rect, g_pScreen, &pPlayer->displayRect) < 0){
//		if(SDL_BlitScaled(pPlayer->packed_surf, &pPlayer->frame_rect, g_pScreen, NULL) < 0){
			LOG_INFO( "SDL_BlitSurface of video failed: %s", SDL_GetError());
		}
	}else if(pPlayer->overlay){
		LOG_PARANOIC( "SDL_ShowVideoTexture  ->  SDL_DisplayYUVOverlay..");
		SDL_DisplayYUVOverlay(pPlayer->overlay, &pPlayer->displayRect);
	}
	pPlayer->get_count = pPlayer->put_count;
	g_timeRenderLastFrame = time(NULL);
    SDL_UnlockMutex(pPlayer->mutex);
	return true;
}
void SDL_ShowLabel(){
	if(!g_pScreen){
	 	LOG_ERROR( "none screen surface to write in");
		return;
	}
	if(g_ctx.label_changed)
	{
		SDL_InitTextOverlay();
		g_ctx.label_changed=false;
//		if(!ret)
//			return;
	}
	if(g_ctx.label_surf){
		if(SDL_BlitSurface(g_ctx.label_surf, NULL, g_pScreen, &g_ctx.label_rect) < 0)
			LOG_ERROR( "SDL_BlitSurface of overlay text failed: %s", SDL_GetError())
		else
			LOG_PARANOIC( "overlay text displayed");
		
	}

}

void SDL_ShowBorder(){
	if(g_config.border_size > 0){
		if(!g_pScreen){
	 		LOG_ERROR( "none screen surface to write in");
			return;
		}
		int R=g_config.border_color.R;
		int G=g_config.border_color.G;
		int B=g_config.border_color.B;
		float curr_color[4];

		//riga superiore
		for (int y = 0; y < g_config.border_size; y++) {
			for (int x = 0; x < g_config.width; x++) {
				SDL_SetPixel(g_pScreen, x, y, SDL_MapRGB(g_pScreen->format, (Uint8)R, (Uint8)G, (Uint8)B), false);
			}
		}
		//righe laterali
		for (int y = g_config.border_size; y < (g_config.height-g_config.border_size); y++) {
			for (int x = 0; x < g_config.border_size; x++) {
				SDL_SetPixel(g_pScreen, x, y, SDL_MapRGB(g_pScreen->format, (Uint8)R, (Uint8)G, (Uint8)B), false);
			}
			for (int x = (g_config.width-g_config.border_size); x < g_config.width; x++) {
				SDL_SetPixel(g_pScreen, x, y, SDL_MapRGB(g_pScreen->format, (Uint8)R, (Uint8)G, (Uint8)B), false);
			}
		}
		//riga inferiore
		for (int y = (g_config.height-g_config.border_size); y < g_config.height; y++) {
			for (int x = 0; x < g_config.width; x++) {
				SDL_SetPixel(g_pScreen, x, y, SDL_MapRGB(g_pScreen->format, (Uint8)R, (Uint8)G, (Uint8)B), false);
			}
		}

/*
//		glEnable(GL_BLEND);
//		glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

//		glDisable(GL_TEXTURE_RECTANGLE_ARB);


		glGetFloatv(GL_CURRENT_COLOR, curr_color);
		glColor4f ((GLfloat)(R/255.0), (GLfloat)(G/255.0), (GLfloat)(B/255.0), 1.0);
//		glLineWidth((GLfloat)g_config.border_size);
		glBegin(GL_LINE_LOOP);
			glVertex2f(1.0, 0.0);
			glVertex2f(1.0,(GLfloat) (g_config.height-1.0));
			glVertex2f((GLfloat)g_config.width, (GLfloat) (g_config.height-1.0));
			glVertex2f((GLfloat)g_config.width, 0.0);
		glEnd();
//		glLineWidth(1.0f);
		glColor4f(curr_color[0], curr_color[1], curr_color[2], curr_color[3]);
//		glDisable(GL_BLEND);
*/
	}
}


void SDL_ShowLogo(){
	if(!g_pScreen){
	 	LOG_ERROR( "none screen surface to write in");
		return;
	}
	if(g_ctx.logo_surf){
		if(g_config.bLogoBlink){
			time_t now = time(NULL);
			if(now % 2) return;
		}
		SDL_Rect rect;
		rect.x = g_ctx.logo_x;
		rect.y = g_ctx.logo_y;
		rect.w = g_ctx.logo_width;
		rect.h = g_ctx.logo_height;
		if(SDL_BlitSurface(g_ctx.logo_surf, NULL, g_pScreen, &rect) < 0)
			LOG_ERROR( "SDL_BlitSurface of logo failed: %s", SDL_GetError())
		else
			LOG_PARANOIC( "logo image displayed");
	}
}


void SDL_ShowSplash(){
	if(!g_pScreen){
	 	LOG_ERROR( "none screen surface to write in");
		return;
	}
	if(g_ctx.splash_surf){
//	 	LOG_INFO( "blitting splash image..");

		if(SDL_BlitSurface(g_ctx.splash_surf, NULL, g_pScreen, NULL) < 0){
			LOG_ERROR( "SDL_BlitSurface of splash failed: %s", SDL_GetError());
		}else{
			LOG_PARANOIC( "splash image displayed");
		}
		if(g_ctx.label_surf){
			if(SDL_BlitSurface(g_ctx.label_surf, NULL, g_pScreen, &g_ctx.label_rect) < 0)
				LOG_ERROR( "SDL_BlitSurface of overlay text failed: %s", SDL_GetError())
			else
				LOG_PARANOIC( "overlay text on splash image displayed");
			
		}
        SDL_Flip(g_pScreen);
		SDL_Delay(1000);
	}else
	 	LOG_ERROR( "none splash image to display");
}



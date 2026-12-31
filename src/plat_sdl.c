/* The PC and any handheld with SDL2: keyboard or controller, a window that grows in whole steps. */
#include "ui.h"
#include <SDL.h>
static SDL_Window*w;static SDL_Renderer*r;static SDL_Texture*t;static SDL_GameController*g;static bool quit;
bool pf_init(void){
	if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER))return false;
	w=SDL_CreateWindow("ShandalarGodotDX " VERSION,SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,SW*3,SH*3,SDL_WINDOW_RESIZABLE);if(!w)return false;
	r=SDL_CreateRenderer(w,-1,0);if(!r)return false;
	SDL_RenderSetLogicalSize(r,SW,SH);SDL_RenderSetIntegerScale(r,SDL_TRUE);t=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGB888,SDL_TEXTUREACCESS_STREAMING,SW,SH);SDL_ShowCursor(0);return t!=0;
}
void pf_show(const uint32_t*p){
	static uint32_t nx;SDL_UpdateTexture(t,0,p,SW*4);SDL_RenderClear(r);SDL_RenderCopy(r,t,0,0);SDL_RenderPresent(r);
	uint32_t n=SDL_GetTicks();if(n<nx)SDL_Delay(nx-n);else nx=n;nx+=33;
}
int pf_keys(void){
	SDL_Event e;static int full;int hit=0;
	static const struct{int k,b;}m[]={{SDL_SCANCODE_UP,B_UP},{SDL_SCANCODE_DOWN,B_DOWN},{SDL_SCANCODE_LEFT,B_LEFT},{SDL_SCANCODE_RIGHT,B_RIGHT},{SDL_SCANCODE_Z,B_A},{SDL_SCANCODE_RETURN,B_A},{SDL_SCANCODE_X,B_B},{SDL_SCANCODE_BACKSPACE,B_B},{SDL_SCANCODE_A,B_X},{SDL_SCANCODE_S,B_Y},{SDL_SCANCODE_SPACE,B_Y},{SDL_SCANCODE_Q,B_L},{SDL_SCANCODE_W,B_R},{SDL_SCANCODE_TAB,B_SEL},{SDL_SCANCODE_ESCAPE,B_START}};
	while(SDL_PollEvent(&e)){
		if(e.type==SDL_QUIT)quit=true;
		if(e.type==SDL_CONTROLLERDEVICEADDED&&!g)g=SDL_GameControllerOpen(e.cdevice.which);
		if(e.type==SDL_CONTROLLERDEVICEREMOVED&&g){SDL_GameControllerClose(g);g=0;}
		if(e.type==SDL_KEYDOWN&&!e.key.repeat){if(e.key.keysym.scancode==SDL_SCANCODE_F)SDL_SetWindowFullscreen(w,(full^=1)?SDL_WINDOW_FULLSCREEN_DESKTOP:0);for(unsigned i=0;i<sizeof m/sizeof*m;i++)if(m[i].k==(int)e.key.keysym.scancode)hit|=m[i].b;}
	}
	const uint8_t*k=SDL_GetKeyboardState(0);for(unsigned i=0;i<sizeof m/sizeof*m;i++)if(k[m[i].k])hit|=m[i].b;
	if(g){static const int c[][2]={{SDL_CONTROLLER_BUTTON_DPAD_UP,B_UP},{SDL_CONTROLLER_BUTTON_DPAD_DOWN,B_DOWN},{SDL_CONTROLLER_BUTTON_DPAD_LEFT,B_LEFT},{SDL_CONTROLLER_BUTTON_DPAD_RIGHT,B_RIGHT},{SDL_CONTROLLER_BUTTON_A,B_A},{SDL_CONTROLLER_BUTTON_B,B_B},{SDL_CONTROLLER_BUTTON_X,B_X},{SDL_CONTROLLER_BUTTON_Y,B_Y},{SDL_CONTROLLER_BUTTON_LEFTSHOULDER,B_L},{SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,B_R},{SDL_CONTROLLER_BUTTON_BACK,B_SEL},{SDL_CONTROLLER_BUTTON_START,B_START}};
		for(unsigned i=0;i<sizeof c/sizeof*c;i++)if(SDL_GameControllerGetButton(g,(SDL_GameControllerButton)c[i][0]))hit|=c[i][1];
		int x=SDL_GameControllerGetAxis(g,SDL_CONTROLLER_AXIS_LEFTX),y=SDL_GameControllerGetAxis(g,SDL_CONTROLLER_AXIS_LEFTY);if(x<-14000)hit|=B_LEFT;if(x>14000)hit|=B_RIGHT;if(y<-14000)hit|=B_UP;if(y>14000)hit|=B_DOWN;}
	return quit?B_QUIT:hit;
}
void pf_done(void){SDL_Quit();}

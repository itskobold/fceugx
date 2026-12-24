/****************************************************************************
 * FCE Ultra GX
 *
 * Daryl Borth 2008-2026
 *
 * pad.cpp
 *
 * Controller input
 ****************************************************************************/

#include "fceugx.h"
#include "fceusupport.h"
#include "pad.h"
#include "menu/menu.h"
#include "videosupport.h"
#include "filebrowser.h"
#include "button_mapping.h"
#include "fceuload.h"
#include "libgui/Gui.h"
#include "drivers/Platform.h"
#include "drivers/VideoDriver.h"
#include "drivers/EmulatorVideoDriver.h"
#include "gcmenucombo.h"

#define ANALOG_SENSITIVITY 30
#define RAPID_A 		256
#define RAPID_B			512

int playerMapping[4] = {0,1,2,3};

static uint32 JSReturn = 0;
void *InputDPR;

static INPUTC *zapperdata[2];
static unsigned int myzappers[2][3];

uint32_t nespadmap[MAXJP]; // Original NES controller buttons
uint32_t zapperpadmap[MAXJP]; // Original NES Zapper controller buttons
uint32_t btnmap[CTRL_BTN_MAPPINGS][INPUT_HW_MAX][MAXJP]; // button mapping

void ResetControls(int consoleCtrl, int hardwareProfile)
{
	int i;

	// Original NES controller buttons
	// All other pads are mapped to this
	i=0;
	nespadmap[i++] = JOY_B;
	nespadmap[i++] = JOY_A;
	nespadmap[i++] = RAPID_B;
	nespadmap[i++] = RAPID_A; // rapid press A/B buttons
	nespadmap[i++] = JOY_SELECT;
	nespadmap[i++] = JOY_START;
	nespadmap[i++] = JOY_UP;
	nespadmap[i++] = JOY_DOWN;
	nespadmap[i++] = JOY_LEFT;
	nespadmap[i++] = JOY_RIGHT;
	nespadmap[i++] = 0; // insert coin for VS games, insert/eject/select disk for FDS

	/*** Gamecube controller Padmap ***/
	if(consoleCtrl == -1 || (consoleCtrl == CTRL_PAD && hardwareProfile == INPUT_HW_GAMECUBE))
	{
		i=0;
		btnmap[CTRL_PAD][INPUT_HW_GAMECUBE][i++] = INPUT_BTN_B;
		btnmap[CTRL_PAD][INPUT_HW_GAMECUBE][i++] = INPUT_BTN_A;
		btnmap[CTRL_PAD][INPUT_HW_GAMECUBE][i++] = INPUT_BTN_Y;
		btnmap[CTRL_PAD][INPUT_HW_GAMECUBE][i++] = INPUT_BTN_X;
		btnmap[CTRL_PAD][INPUT_HW_GAMECUBE][i++] = INPUT_TRIGGER_ZR; // GC Z button (the GameCube pad reports Z as ZR)
		btnmap[CTRL_PAD][INPUT_HW_GAMECUBE][i++] = INPUT_BTN_PLUS;   // GC Start
		btnmap[CTRL_PAD][INPUT_HW_GAMECUBE][i++] = INPUT_BTN_UP;
		btnmap[CTRL_PAD][INPUT_HW_GAMECUBE][i++] = INPUT_BTN_DOWN;
		btnmap[CTRL_PAD][INPUT_HW_GAMECUBE][i++] = INPUT_BTN_LEFT;
		btnmap[CTRL_PAD][INPUT_HW_GAMECUBE][i++] = INPUT_BTN_RIGHT;
		btnmap[CTRL_PAD][INPUT_HW_GAMECUBE][i++] = INPUT_TRIGGER_L;
	}

	/*** Wiimote Padmap (Sideways NES mapping) ***/
	if(consoleCtrl == -1 || (consoleCtrl == CTRL_PAD && hardwareProfile == INPUT_HW_WIIMOTE))
	{
		i=0;
		btnmap[CTRL_PAD][INPUT_HW_WIIMOTE][i++] = INPUT_BTN_1;
		btnmap[CTRL_PAD][INPUT_HW_WIIMOTE][i++] = INPUT_BTN_2;
		btnmap[CTRL_PAD][INPUT_HW_WIIMOTE][i++] = 0;
		btnmap[CTRL_PAD][INPUT_HW_WIIMOTE][i++] = 0;
		btnmap[CTRL_PAD][INPUT_HW_WIIMOTE][i++] = INPUT_BTN_MINUS;
		btnmap[CTRL_PAD][INPUT_HW_WIIMOTE][i++] = INPUT_BTN_PLUS;
		btnmap[CTRL_PAD][INPUT_HW_WIIMOTE][i++] = INPUT_BTN_RIGHT;
		btnmap[CTRL_PAD][INPUT_HW_WIIMOTE][i++] = INPUT_BTN_LEFT;
		btnmap[CTRL_PAD][INPUT_HW_WIIMOTE][i++] = INPUT_BTN_UP;
		btnmap[CTRL_PAD][INPUT_HW_WIIMOTE][i++] = INPUT_BTN_DOWN;
		btnmap[CTRL_PAD][INPUT_HW_WIIMOTE][i++] = INPUT_BTN_A;
	}

	/*** Classic Controller Padmap ***/
	// NES B / A on b / a, where Nintendo's own Classic Controller games put them (a DS4: cross / circle);
	// turbo B / A on y / x
	if(consoleCtrl == -1 || (consoleCtrl == CTRL_PAD && hardwareProfile == INPUT_HW_CLASSIC))
	{
		i=0;
		btnmap[CTRL_PAD][INPUT_HW_CLASSIC][i++] = INPUT_BTN_B;
		btnmap[CTRL_PAD][INPUT_HW_CLASSIC][i++] = INPUT_BTN_A;
		btnmap[CTRL_PAD][INPUT_HW_CLASSIC][i++] = INPUT_BTN_Y;
		btnmap[CTRL_PAD][INPUT_HW_CLASSIC][i++] = INPUT_BTN_X;
		btnmap[CTRL_PAD][INPUT_HW_CLASSIC][i++] = INPUT_BTN_MINUS;
		btnmap[CTRL_PAD][INPUT_HW_CLASSIC][i++] = INPUT_BTN_PLUS;
		btnmap[CTRL_PAD][INPUT_HW_CLASSIC][i++] = INPUT_BTN_UP;
		btnmap[CTRL_PAD][INPUT_HW_CLASSIC][i++] = INPUT_BTN_DOWN;
		btnmap[CTRL_PAD][INPUT_HW_CLASSIC][i++] = INPUT_BTN_LEFT;
		btnmap[CTRL_PAD][INPUT_HW_CLASSIC][i++] = INPUT_BTN_RIGHT;
		btnmap[CTRL_PAD][INPUT_HW_CLASSIC][i++] = INPUT_TRIGGER_L;
	}

	/*** Wii U Pro Controller Padmap ***/
	if(consoleCtrl == -1 || (consoleCtrl == CTRL_PAD && hardwareProfile == INPUT_HW_WUPC))
	{
		i=0;
		btnmap[CTRL_PAD][INPUT_HW_WUPC][i++] = INPUT_BTN_Y;
		btnmap[CTRL_PAD][INPUT_HW_WUPC][i++] = INPUT_BTN_B;
		btnmap[CTRL_PAD][INPUT_HW_WUPC][i++] = INPUT_BTN_X;
		btnmap[CTRL_PAD][INPUT_HW_WUPC][i++] = INPUT_BTN_A;
		btnmap[CTRL_PAD][INPUT_HW_WUPC][i++] = INPUT_BTN_MINUS;
		btnmap[CTRL_PAD][INPUT_HW_WUPC][i++] = INPUT_BTN_PLUS;
		btnmap[CTRL_PAD][INPUT_HW_WUPC][i++] = INPUT_BTN_UP;
		btnmap[CTRL_PAD][INPUT_HW_WUPC][i++] = INPUT_BTN_DOWN;
		btnmap[CTRL_PAD][INPUT_HW_WUPC][i++] = INPUT_BTN_LEFT;
		btnmap[CTRL_PAD][INPUT_HW_WUPC][i++] = INPUT_BTN_RIGHT;
		btnmap[CTRL_PAD][INPUT_HW_WUPC][i++] = INPUT_TRIGGER_L;
	}

	/*** Wii U Gamepad (DRC) Padmap ***/
	if(consoleCtrl == -1 || (consoleCtrl == CTRL_PAD && hardwareProfile == INPUT_HW_DRC))
	{
		i=0;
		btnmap[CTRL_PAD][INPUT_HW_DRC][i++] = INPUT_BTN_Y;
		btnmap[CTRL_PAD][INPUT_HW_DRC][i++] = INPUT_BTN_B;
		btnmap[CTRL_PAD][INPUT_HW_DRC][i++] = INPUT_BTN_X;
		btnmap[CTRL_PAD][INPUT_HW_DRC][i++] = INPUT_BTN_A;
		btnmap[CTRL_PAD][INPUT_HW_DRC][i++] = INPUT_BTN_PLUS;
		btnmap[CTRL_PAD][INPUT_HW_DRC][i++] = INPUT_BTN_MINUS;
		btnmap[CTRL_PAD][INPUT_HW_DRC][i++] = INPUT_BTN_UP;
		btnmap[CTRL_PAD][INPUT_HW_DRC][i++] = INPUT_BTN_DOWN;
		btnmap[CTRL_PAD][INPUT_HW_DRC][i++] = INPUT_BTN_LEFT;
		btnmap[CTRL_PAD][INPUT_HW_DRC][i++] = INPUT_BTN_RIGHT;
		btnmap[CTRL_PAD][INPUT_HW_DRC][i++] = INPUT_TRIGGER_L;
	}

	/*** Nunchuk + Wiimote Padmap ***/
	// B / A on the Remote's B / A, turbo B / A on Z / C, coin / disk on 1
	if(consoleCtrl == -1 || (consoleCtrl == CTRL_PAD && hardwareProfile == INPUT_HW_NUNCHUK))
	{
		i=0;
		btnmap[CTRL_PAD][INPUT_HW_NUNCHUK][i++] = INPUT_BTN_B;
		btnmap[CTRL_PAD][INPUT_HW_NUNCHUK][i++] = INPUT_BTN_A;
		btnmap[CTRL_PAD][INPUT_HW_NUNCHUK][i++] = INPUT_TRIGGER_ZL; // Nunchuk Z
		btnmap[CTRL_PAD][INPUT_HW_NUNCHUK][i++] = INPUT_TRIGGER_L;  // Nunchuk C
		btnmap[CTRL_PAD][INPUT_HW_NUNCHUK][i++] = INPUT_BTN_MINUS;
		btnmap[CTRL_PAD][INPUT_HW_NUNCHUK][i++] = INPUT_BTN_PLUS;
		btnmap[CTRL_PAD][INPUT_HW_NUNCHUK][i++] = INPUT_BTN_UP;
		btnmap[CTRL_PAD][INPUT_HW_NUNCHUK][i++] = INPUT_BTN_DOWN;
		btnmap[CTRL_PAD][INPUT_HW_NUNCHUK][i++] = INPUT_BTN_LEFT;
		btnmap[CTRL_PAD][INPUT_HW_NUNCHUK][i++] = INPUT_BTN_RIGHT;
		btnmap[CTRL_PAD][INPUT_HW_NUNCHUK][i++] = INPUT_BTN_1;
	}

	/*** Zapper : GC controller button mapping ***/
	if(consoleCtrl == -1 || (consoleCtrl == CTRL_ZAPPER && hardwareProfile == INPUT_HW_GAMECUBE))
	{
		btnmap[CTRL_ZAPPER][INPUT_HW_GAMECUBE][0] = INPUT_BTN_A; // shoot
		btnmap[CTRL_ZAPPER][INPUT_HW_GAMECUBE][1] = INPUT_BTN_B; // insert coin
	}

	/*** Zapper : Wiimote button mapping ***/
	if(consoleCtrl == -1 || (consoleCtrl == CTRL_ZAPPER && hardwareProfile == INPUT_HW_WIIMOTE))
	{
		btnmap[CTRL_ZAPPER][INPUT_HW_WIIMOTE][0] = INPUT_BTN_B; // shoot
		btnmap[CTRL_ZAPPER][INPUT_HW_WIIMOTE][1] = INPUT_BTN_A; // insert coin
	}
}

/****************************************************************************
 * SetControllers
 ***************************************************************************/
void SetControllers()
{
	if(!romLoaded)
		return;

	InputDPR = &JSReturn;

	if(EmuSettings.controller == CTRL_PAD4)
		FCEUI_SetInputFourscore(1);
	else
		FCEUI_SetInputFourscore(0);

	// set defaults
	zapperdata[0]=nullptr;
	zapperdata[1]=nullptr;
	myzappers[0][0]=myzappers[1][0]=128;
	myzappers[0][1]=myzappers[1][1]=120;
	myzappers[0][2]=myzappers[1][2]=0;

	// Default ports back to gamepad
	FCEUI_SetInput(0, SI_GAMEPAD, InputDPR, 0);
	FCEUI_SetInput(1, SI_GAMEPAD, InputDPR, 0);

	if(EmuSettings.controller == CTRL_ZAPPER)
	{
		int p;
		if(GameInfo->type == GIT_VSUNI) p = 0;
		else p = 1;
		zapperdata[p] = FCEU_InitZapper(p);
		FCEUI_SetInput(p, SI_ZAPPER, myzappers[p], 1);
	}
}

// hold zapper cursor positions
static int pos_x = 0;
static int pos_y = 0;

static void UpdateCursorPosition(int chan)
{
	if (!controller[chan]) return;
	const InputPadData& pad = controller[chan]->getPadData();

	EmulatorVideoDriver* emuVideo = platform->getVideo()->getEmulatorVideo();

	// If we have an active IR pointer / touch, snap directly to coordinates
	if (pad.validPointer)
	{
		int frameX, frameY;

		// The video driver maps through the game's real on-screen placement
		// (aspect correction, zoom, shift, cropping)
		if (emuVideo && emuVideo->mapPointerToFrame(pad.cursor_x, pad.cursor_y, pad.isTouch, &frameX, &frameY))
		{
			pos_x = frameX;
			pos_y = frameY;
		}
		else
		{
			// No driver mapping: assume the frame fills the whole canvas
			pos_x = (int)((pad.cursor_x * NES_WIDTH) / platform->getVideo()->getScreenWidth());
			pos_y = (int)((pad.cursor_y * NES_HEIGHT) / platform->getVideo()->getScreenHeight());
		}
	}
	else
	{
		// Convert unified analog stick to cursor movement
		float sensitivity = (float)ANALOG_SENSITIVITY / 128.0f;
		float stickX = pad.stickX;
		float stickY = pad.stickY;

		if (std::abs(stickX) > sensitivity) {
			pos_x += (int)(stickX * 6.4f);
		}

		if (std::abs(stickY) > sensitivity) {
			pos_y -= (int)(stickY * 6.4f); // y-axis is inverted visually
		}
	}

	// Clamp to the visible part of the NES frame (hidden overscan is unreachable)
	int minX = 0, minY = 0, maxX = NES_WIDTH - 1, maxY = NES_HEIGHT - 1;
	int visX, visY, visW, visH;

	if (emuVideo && emuVideo->getVisibleFrameRect(&visX, &visY, &visW, &visH))
	{
		minX = visX;
		minY = visY;
		maxX = visX + visW - 1;
		maxY = visY + visH - 1;
	}

	if (pos_x > maxX) pos_x = maxX;
	if (pos_x < minX) pos_x = minX;
	if (pos_y > maxY) pos_y = maxY;
	if (pos_y < minY) pos_y = minY;
}

/****************************************************************************
 * Convert GC Joystick Readings to JOY
 ****************************************************************************/

extern int rapidAlternator;

// hold Start + Z on a GameCube pad for the menu; what the game sees of the pad's buttons this frame
static GcMenuCombo gcMenuCombo[4];
static uint32_t gcHeld[4];

// the buttons the game sees from one kind of controller
static inline uint32_t HeldFor(const InputPadData& pad, unsigned short chan, uint32_t hw)
{
	return hw == INPUT_HW_GAMECUBE ? gcHeld[chan] : pad.hw_buttons_h[hw];
}

// A Wii Remote with a Nunchuk is one controller: read the Remote's buttons with the Nunchuk
// mapping and skip the Remote's own (sideways) mapping while a Nunchuk is plugged in.
static inline uint32_t HeldWithRemote(const InputPadData& pad, uint32_t hw, uint32_t held)
{
	if (hw == INPUT_HW_NUNCHUK)
		held |= pad.hw_buttons_h[INPUT_HW_WIIMOTE];
	return held;
}

static inline bool SkipSidewaysHw(const InputPadData& pad, uint32_t hw)
{
	return hw == INPUT_HW_WIIMOTE && pad.hw_connected[INPUT_HW_NUNCHUK];
}

static unsigned char DecodeJoy(unsigned short chan)
{
	if (!controller[chan]) return 0;
	const InputPadData& pad = controller[chan]->getPadData();
	unsigned char J = 0;

	// Unified Stick to D-Pad translation
	float sensitivity = (float)ANALOG_SENSITIVITY / 128.0f;

	if (pad.stickY > sensitivity) J |= JOY_UP;
	else if (pad.stickY < -sensitivity) J |= JOY_DOWN;
	if (pad.stickX < -sensitivity) J |= JOY_LEFT;
	else if (pad.stickX > sensitivity) J |= JOY_RIGHT;

	bool zapper_triggered = false;

	// Zapper Logic
	if (EmuSettings.controller == CTRL_ZAPPER)
	{
		int z = (GameInfo->type == GIT_VSUNI) ? 0 : 1;
		myzappers[z][2] = 0; // reset trigger

		// Poll all active hardware types for Zapper controls
		for (uint32_t hw = 0; hw < INPUT_HW_MAX; hw++)
		{
			if (!pad.hw_connected[hw]) continue;
			uint32_t hw_held = HeldFor(pad, chan, hw);

			if (hw_held & btnmap[CTRL_ZAPPER][hw][0]) {
				myzappers[z][2] |= 2; // Shoot
				zapper_triggered = true;
			}
			if (hw_held & btnmap[CTRL_ZAPPER][hw][1]) {
				if (GameInfo->type == GIT_VSUNI)
					FCEUI_VSUniCoin(); // Coin
				zapper_triggered = true;
			}
		}

		int zapperChan = 0;

		if (controller[1] && controller[1]->getPadData().validPointer) {
			zapperChan = 1;
		}

		UpdateCursorPosition(zapperChan);
		myzappers[z][0] = pos_x;
		myzappers[z][1] = pos_y;

		if (zapperdata[z]) {
			zapperdata[z]->Update(z, myzappers[z], 0);
		}
	}

	// Standard Gamepad Logic
	for (int i = 0; i < MAXJP; i++)
	{
		bool button_pressed = false;

		// Check if ANY connected hardware is triggering this specific NES mapping
		for (uint32_t hw = 0; hw < INPUT_HW_MAX; hw++)
		{
			if (!pad.hw_connected[hw] || SkipSidewaysHw(pad, hw)) continue;
			if (HeldWithRemote(pad, hw, HeldFor(pad, chan, hw)) & btnmap[CTRL_PAD][hw][i]) {
				button_pressed = true;
				break;
			}
		}

		if (button_pressed && !zapper_triggered) {
			if (rapidAlternator && nespadmap[i] == RAPID_A) {
				J |= JOY_A;
			}
			else if (rapidAlternator && nespadmap[i] == RAPID_B) {
				J |= JOY_B;
			}
			else if (nespadmap[i] > 0) {
				J |= nespadmap[i];
			}
			else {
				if (GameInfo->type == GIT_FDS) {
					if (FDSSwitchRequested == 0) FDSSwitchRequested = 1;
				} else if (GameInfo->type == GIT_VSUNI) {
					FCEUI_VSUniCoin();
				}
			}
		}
	}

	return J;
}

// The menu: Home (Wii Remote, Classic Controller; PS on a DS4), or Start + Z held for 1 s on a GameCube
// pad. Nothing else opens it, and no button speeds the game up (Turbo Mode is gone; turbo A / B stay).
bool isMenuRequested()
{
	bool menu = false;
	for(int i=0; i<4; i++)
	{
		gcHeld[i] = 0;
		if (!controller[i]) continue;
		const InputPadData& pad = controller[i]->getPadData();

		if (pad.buttons_h & INPUT_BTN_HOME)
			menu = true;
		if (pad.hw_connected[INPUT_HW_GAMECUBE])
			gcHeld[i] = gcMenuCombo[i].filter(pad.hw_buttons_h[INPUT_HW_GAMECUBE], INPUT_BTN_PLUS, INPUT_TRIGGER_ZR, &menu);
		else
			gcMenuCombo[i].reset();
	}
	return menu;
}

void GetJoy()
{
	JSReturn = 0; // reset buttons pressed
	unsigned char pad[4];
	short i;

	platform->getInput()->update();

	turbomode = 0;
	// request to go back to menu
	if(isMenuRequested())
		appRequest = AppRequest::MENU; // go to the menu

	for (i = 0; i < 4; i++)
		pad[playerMapping[i]] = DecodeJoy(i);

	JSReturn = pad[0] | pad[1] << 8 | pad[2] << 16 | pad[3] << 24;
}

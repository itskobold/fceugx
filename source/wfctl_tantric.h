/* wfctl_tantric.h - WiiFlow's per-game mappings (wfctl.h) in the input layer of fceugx, snes9xgx
 * and vbagx (drivers/InputData.h). The same file is in all three: keep the copies the same.
 *
 * GameControlsLoad() reads WiiFlow's argument once, at startup. For each controller it names a
 * scheme for, GameControlHeld() then answers from that scheme instead of the emulator's own
 * mapping (btnmap), for the session: btnmap, and so the saved settings, are left as they are.
 *
 * A Wii Remote with a Nunchuk is one controller: GameHeld() gives the Nunchuk's hardware the
 * Remote's buttons too, and GameSkipHw() leaves the Remote's own mapping (the sideways one) out
 * while a Nunchuk is plugged in, so the Remote is read the way the Nunchuk mapping says. */
#ifndef WFCTL_TANTRIC_H
#define WFCTL_TANTRIC_H

#include <stdint.h>
#include "wfctl.h"
#include "drivers/InputData.h"

#define GAME_CONTROLS_MAX 16

static struct {
	bool set[INPUT_HW_MAX];// WiiFlow gave a scheme for this hardware
	uint32_t map[INPUT_HW_MAX][GAME_CONTROLS_MAX];
	uint32_t both[INPUT_HW_MAX];// bit i: input i needs every one of its buttons held
	const char *const *inputs;
	int count;
} gameControls;

static const uint32_t schemeHw[WFCTL_SCHEMES] = { INPUT_HW_WIIMOTE, INPUT_HW_NUNCHUK, INPUT_HW_CLASSIC, INPUT_HW_GAMECUBE };

/* A WiiFlow button as this input layer has it on that scheme's hardware; 0 for one it doesn't
   have there (another controller's, or a stick) */
static uint32_t GameButtonMask(int scheme, int b)
{
	static const uint32_t wii[] = {// W_A .. W_HOME
		INPUT_BTN_A, INPUT_BTN_B, INPUT_BTN_1, INPUT_BTN_2, INPUT_BTN_PLUS, INPUT_BTN_MINUS, INPUT_BTN_HOME };
	static const uint32_t dpad[] = { INPUT_BTN_UP, INPUT_BTN_DOWN, INPUT_BTN_LEFT, INPUT_BTN_RIGHT };
	/* held sideways, the d-pad on the left: up is the Remote's right, and so on */
	static const uint32_t dpadSideways[] = { INPUT_BTN_RIGHT, INPUT_BTN_LEFT, INPUT_BTN_UP, INPUT_BTN_DOWN };
	static const uint32_t classic[] = {// C_A .. C_RIGHT
		INPUT_BTN_A, INPUT_BTN_B, INPUT_BTN_X, INPUT_BTN_Y, INPUT_TRIGGER_L, INPUT_TRIGGER_R, INPUT_TRIGGER_ZL,
		INPUT_TRIGGER_ZR, INPUT_BTN_PLUS, INPUT_BTN_MINUS, INPUT_BTN_HOME,
		INPUT_BTN_UP, INPUT_BTN_DOWN, INPUT_BTN_LEFT, INPUT_BTN_RIGHT };
	static const uint32_t gamecube[] = {// G_A .. G_RIGHT (the driver reports Z as ZR, Start as Plus)
		INPUT_BTN_A, INPUT_BTN_B, INPUT_BTN_X, INPUT_BTN_Y, INPUT_TRIGGER_ZR, INPUT_TRIGGER_L, INPUT_TRIGGER_R,
		INPUT_BTN_PLUS, INPUT_BTN_UP, INPUT_BTN_DOWN, INPUT_BTN_LEFT, INPUT_BTN_RIGHT };

	switch (scheme)
	{
		case WFCTL_SIDEWAYS:
		case WFCTL_NUNCHUK:
			if (b >= WFB_W_A && b <= WFB_W_HOME)
				return wii[b - WFB_W_A];
			if (b >= WFB_W_UP && b <= WFB_W_RIGHT)
				return (scheme == WFCTL_SIDEWAYS ? dpadSideways : dpad)[b - WFB_W_UP];
			if (scheme == WFCTL_NUNCHUK && b == WFB_N_C)
				return INPUT_TRIGGER_L;
			if (scheme == WFCTL_NUNCHUK && b == WFB_N_Z)
				return INPUT_TRIGGER_ZL;
			return 0;
		case WFCTL_CLASSIC:
			return b >= WFB_C_A && b <= WFB_C_RIGHT ? classic[b - WFB_C_A] : 0;
		case WFCTL_GAMECUBE:
			return b >= WFB_G_A && b <= WFB_G_RIGHT ? gamecube[b - WFB_G_A] : 0;
	}
	return 0;
}

static void GameControlsAdd(void *, int scheme, const char *input, const wfctl_buttons *btns)
{
	int i = wfctl_lookup(input, strlen(input), gameControls.inputs, gameControls.count);
	uint32_t hw = schemeHw[scheme];
	if (!gameControls.set[hw])
	{
		gameControls.set[hw] = true;// a scheme is complete: what it leaves out has no button
		for (int k = 0; k < GAME_CONTROLS_MAX; ++k)
			gameControls.map[hw][k] = 0;
		gameControls.both[hw] = 0;
	}
	if (i < 0)
		return;
	gameControls.map[hw][i] = GameButtonMask(scheme, btns->b[0]) | GameButtonMask(scheme, btns->b[1]);
	if (btns->both && btns->b[1] != WFB_NONE)
		gameControls.both[hw] |= 1u << i;
}

/* WiiFlow's argument, if argv has one. inputs: the console's buttons by WiiFlow's names, in the
   order of the emulator's mapping. True if it gave mappings. */
static bool GameControlsLoad(int argc, char *argv[], const char *const *inputs, int count)
{
	gameControls.inputs = inputs;
	gameControls.count = count < GAME_CONTROLS_MAX ? count : GAME_CONTROLS_MAX;
	return wfctl_read(argc, argv, GameControlsAdd, NULL) > 0;
}

/* What the game reads of one hardware's buttons: a Nunchuk's are the Remote's and its own */
static inline uint32_t GameHeld(const InputPadData &pad, uint32_t hw, uint32_t held)
{
	if (hw == INPUT_HW_NUNCHUK)
		held |= pad.hw_buttons_h[INPUT_HW_WIIMOTE];
	return held;
}

/* The Remote's own mapping is left out while a Nunchuk is plugged in (GameHeld) */
static inline bool GameSkipHw(const InputPadData &pad, uint32_t hw)
{
	return hw == INPUT_HW_WIIMOTE && pad.hw_connected[INPUT_HW_NUNCHUK];
}

/* Whether input i is held on hardware hw (held: its buttons): by WiiFlow's scheme for it if there
   is one, by the emulator's mapping (mask) otherwise */
static inline bool GameControlHeld(uint32_t held, uint32_t hw, int i, uint32_t mask)
{
	if (!gameControls.set[hw] || i >= GAME_CONTROLS_MAX)
		return (held & mask) != 0;
	uint32_t m = gameControls.map[hw][i];
	if (m == 0)
		return false;
	return (gameControls.both[hw] >> i & 1) ? (held & m) == m : (held & m) != 0;
}

#endif

/****************************************************************************
 * gcmenucombo.h
 *
 * The GameCube pad's way into the emulator menu: hold Start + Z for 1 second.
 * (Wii Remotes, Classic Controllers and a DS4 use Home / PS.)
 *
 * Start and Z are held back for a short window when pressed. Pressed together
 * within it, the game sees neither while they are held, so opening the menu
 * never presses Start or Select in the game. Alone, each reaches the game once
 * the window is over, or as a short tap if it was let go within it.
 ***************************************************************************/
#pragma once

#include <cstdint>
#include "drivers/Time.h"

class GcMenuCombo
{
	public:
		static const uint32_t HOLDBACK_MS = 100;
		static const uint32_t MENU_HOLD_MS = 1000;
		static const int TAP_FRAMES = 3; // a tap let go within the window still reaches the game

		GcMenuCombo() { reset(); }

		void reset()
		{
			for(int i = 0; i < 2; i++)
			{
				held[i] = false;
				tap[i] = 0;
			}
			together = false;
			bothHeld = false;
			menuFired = false;
		}

		//! Once per emulated frame. start / z: the button bits in the pad's held mask.
		//! \return the mask the game should see (Start and Z filtered)
		//! \param menu set to true on the frame the 1 s hold completes
		uint32_t filter(uint32_t buttons, uint32_t start, uint32_t z, bool * menu)
		{
			const Ticks now = SystemTime::now();
			const uint32_t bit[2] = { start, z };
			bool down[2];

			for(int i = 0; i < 2; i++)
			{
				down[i] = (buttons & bit[i]) != 0;
				if(down[i] && !held[i])
				{
					held[i] = true;
					pressedAt[i] = now;
					// the other one still inside its window: pressed together
					int o = 1 - i;
					if(held[o] && SystemTime::diffMillisecs(pressedAt[o], now) < HOLDBACK_MS)
						together = true;
				}
				else if(!down[i] && held[i])
				{
					held[i] = false;
					// let go within the window, alone: a tap
					if(!together && SystemTime::diffMillisecs(pressedAt[i], now) < HOLDBACK_MS)
						tap[i] = TAP_FRAMES;
				}
			}

			// the menu: both held for 1 s, once per hold
			if(held[0] && held[1])
			{
				if(!bothHeld)
				{
					bothHeld = true;
					bothSince = now;
				}
				else if(!menuFired && SystemTime::diffMillisecs(bothSince, now) >= MENU_HOLD_MS)
				{
					menuFired = true;
					together = true; // the game doesn't see them for the rest of this hold
					*menu = true;
				}
			}
			else
			{
				bothHeld = false;
				menuFired = false;
			}
			if(!held[0] && !held[1])
				together = false;

			uint32_t out = buttons & ~(start | z);
			for(int i = 0; i < 2; i++)
			{
				bool on = false;
				if(held[i])
					on = !together && SystemTime::diffMillisecs(pressedAt[i], now) >= HOLDBACK_MS;
				else if(tap[i] > 0)
				{
					on = true;
					tap[i]--;
				}
				if(on)
					out |= bit[i];
			}
			return out;
		}

	private:
		bool held[2];
		Ticks pressedAt[2];
		int tap[2];
		bool together;
		bool bothHeld;
		Ticks bothSince;
		bool menuFired;
};

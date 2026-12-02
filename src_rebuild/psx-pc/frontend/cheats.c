#include "driver.h"
/* Driver 1 PSX - frontend cheats menu.
   IDA folder: FRONTEND\CHEATS.C.
   Functions: 0x1C70F0-0x1C7728; data: 0x1C0748-0x1C07C0 (strings),
   0x1CEA40-0x1CEA60 (labels), 0x1D2E48-0x1D2E54 (menu state).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stddef.h>
#include "frontend.h"
#include "../dr_types.h"

/* Menu strings (0x1C0748..0x1C07C0), in address order. */

#define CHEAT_DISABLED		6	/* CheatCodes entry 6 ({3, -1}): SelectCheats closes it */

/* 0x1CEA40: labels per CheatCodes entry; entry 6 has no effect in SelectCheats. */
static char *cheats_names[8] =
{
	"CREDITS", "INVINCIBILITY", "IMMUNITY", "REAR WHEEL",
	"MINIS", "STILTS", "0", "ANTIPODEAN",
};

/* 0x1D2E48 / 0x1D2E50: highlighted cheat and number of open cheats. */
static int cheats_selection = 0;
static int cheats_num_open = 0;

/* [0x1C70F0] [D]
   NOTE: frontend (pc): runs the Cheats menu. The back button counts only in a frame
   without the cross button (the disassembly branches on 0x40 first). */
int SelectCheats(void)
{
	char found = 0;
	int i;
	int *code;
	int start;
	int next;
	int j;

	cheats_num_open = 0;
	cheats_selection = 0;
	CheatCodes[CHEAT_DISABLED][0] = -1;	/* NOTE: closes entry 6, a one-button code (IDB was cheats_unused) */
	if (NumCheats > 0)
	{
		code = CheatCodes[0];
		for (i = 0; i < NumCheats; ++i, code += 14)
		{
			if (*code == -2)
			{
				if (!found)
				{
					found = 1;
					cheats_selection = i;
				}
				++cheats_num_open;
			}
		}
	}
	gFrontendScreen = 6;
	FEOpenCloseScreen(0, 0, 1);
	for ( ;; )
	{
		ReadInput();
		if ((paddp & 0x4000) != 0)
		{
			start = cheats_selection++;
			if (cheats_selection >= 8)
				cheats_selection = 0;
			while (CheatCodes[cheats_selection][0] != -2)
			{
				next = cheats_selection + 1;
				if (start == cheats_selection)
					break;
				cheats_selection = next;
				if (next >= 8)
					cheats_selection = 0;
			}
		}
		else if ((paddp & 0x1000) != 0)
		{
			start = cheats_selection--;
			if (cheats_selection < 0)
				cheats_selection = 7;
			while (CheatCodes[cheats_selection][0] != -2)
			{
				next = cheats_selection - 1;
				if (start == cheats_selection)
					break;
				cheats_selection = next;
				if (next < 0)
					cheats_selection = 7;
			}
		}
		if ((paddp & 0x40) == 0)
		{
			if ((paddp & 0x10) != 0)
			{
				gFrontendScreen = 1;
				return -1;
			}
		}
		else if (cheats_num_open > 0)
		{
			switch (cheats_selection)
			{
			case 0:
				gPlayerImmune = 0;
				gInvincibleCar = 0;
				GameLevel = 7;
				gDoCredits = 1;
				gCurrentMissionNumber = 5;
				gCheatFlags.RearWheelSteer = 0;
				gCheatFlags.MiniCars = 0;
				gCheatFlags.Stilts = 0;
				gCheatFlags.LowGravity = 0;
				gCheatFlags.Australia = 0;
				GameType = GT_DEMO;
				GameStart();
				cheats_num_open = 0;
				if (NumCheats > 0)
				{
					code = CheatCodes[0];
					for (j = 0; j < NumCheats; ++j, code += 14)
					{
						if (*code == -2)
						{
							/* NOTE: found is not reset by the original here. */
							if (!found)
							{
								found = 1;
								cheats_selection = j;
							}
							++cheats_num_open;
						}
					}
				}
				break;
			case 1:
				gInvincibleCar ^= 1;
				break;
			case 2:
				gPlayerImmune ^= 1;
				break;
			case 3:
				gCheatFlags.RearWheelSteer ^= 1;
				break;
			case 4:
				gCheatFlags.MiniCars ^= 1;
				break;
			case 5:
				gCheatFlags.Stilts ^= 1;
				break;
			case 7:
				gCheatFlags.Australia ^= 1;
				break;
			default:
				break;
			}
		}
		DrawFrontend();
		EndFrame();
		SetupCheats();
	}
}

/* [0x1C753C] [D]
   NOTE: frontend (pc): PC SetupCheats role - lists cheats with ON/OFF or
   "Sorry - No Cheats Activated"; prints through two MCARD overlay text
   functions. Translated from the disassembly because Hex-Rays' goto-based
   loop hides which row is printed. */
void SetupCheats(void)
{
	int *flag = &gCheatFlags.RearWheelSteer;	/* rows 3.. walk the CHEATS fields */
	int i = 0;
	short y = 150;
	char **name = cheats_names;
	int *code = CheatCodes[0];
	char *str;

	if (NumCheats <= 0)
		goto done;
	for ( ;; )
	{
		int before_three = i < 3;

		if (*code == -2)
		{
			if (i == cheats_selection)
				FESetTextParams(20, y, 1, 0, 0);
			else
				FESetTextParams(20, y, 0, 0, 0);
			FEPrintString(*name);
			if (i == 1)
			{
				FESetTextParams(380, y, 0, 0, 0);
				str = gInvincibleCar ? "ON" : "OFF";
				FEPrintString(str);
			}
			else if (i == 2)
			{
				FESetTextParams(380, y, 0, 0, 0);
				str = gPlayerImmune ? "ON" : "OFF";
				FEPrintString(str);
			}
			else if (i != 0)
			{
				FESetTextParams(380, y, 0, 0, 0);
				str = *flag == 1 ? "ON" : "OFF";
				FEPrintString(str);
			}
			y += 36;
		}
		if (!before_three)
			++flag;
		++name;
		++i;
		code += 14;
		if (i >= NumCheats)
			break;
	}
done:
	if (cheats_num_open == 0)
	{
		FESetTextParams(320, 240, 1, 2, 0);
		FEPrintString("Sorry - No Cheats Activated");
	}
}

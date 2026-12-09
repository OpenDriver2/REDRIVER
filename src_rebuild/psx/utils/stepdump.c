// [A]
/*
 * stepdump.c - [A] the state of the game step after each StepSim, for the step check of
 * psx-pc against psx-port (docs/psx_platform_update.md, stages 3 and 8)
 *
 * Not an original file. The same file is in both builds (psx/utils/stepdump.c, psx-pc/stepdump.c);
 * it reads only fields, so the PSX VECTOR of psx/ and the IVECTOR of psx-pc both fit.
 * Command line: -stepdump <file> [steps]: one line per step; the game quits after [steps].
 * Draw-side data is left out: CAR_DATA life, coplife, life2 (the light fades of cosmetic.c, written
 * by DrawCar), light_trails and old_clock.
 */

#include "driver.h"

#ifndef PSX

#include <stddef.h>

char gStepDumpFile[260];
int gStepDumpMax;
int gStepDumpCar = -1;		// STEPDUMP_CAR=<n>: the raw bytes of that car too
int gStepDumpPed = -1;		// STEPDUMP_PED=<n>: the raw bytes of that pedestrian too

static FILE *stepDumpFp;

static unsigned int StepDumpHash(unsigned int h, const void *data, int size)
{
	const unsigned char *p = (const unsigned char *)data;

	while (size-- > 0)
		h = (h ^ *p++) * 16777619u;
	return h;
}

// [A]
// NOTE: StepSim calls it last.
void StepDump(void)
{
	int i;
	unsigned int h;
	CAR_DATA *cp;
	PEDESTRIAN *pp;

	if (gStepDumpFile[0] == 0)
		return;
	if (stepDumpFp == NULL)
	{
		if (getenv("STEPDUMP_CAR"))
			gStepDumpCar = atoi(getenv("STEPDUMP_CAR"));
		if (getenv("STEPDUMP_PED"))
			gStepDumpPed = atoi(getenv("STEPDUMP_PED"));
		stepDumpFp = fopen(gStepDumpFile, "wt");
		if (stepDumpFp == NULL)
		{
			gStepDumpFile[0] = 0;
			return;
		}
	}

	cp = &car_data[0];
	fprintf(stepDumpFp, "S %d lvl %d go %d cam %d %d %d fel %d cops %d ppk %d p0 %d %d %d dir %d spd %d",
		CameraCnt, GameLevel, game_over, camera_position.vx, camera_position.vy, camera_position.vz,
		FelonyRating, num_active_cops, player_position_known,
		cp->location.vx, cp->location.vy, cp->location.vz, cp->direction, cp->speed);

	fprintf(stepDumpFp, " sp %d %d %d %d %d %d %d %d %d %d %d npeds %d",
		spoolpos_reading, spoolpos_writing, spoolcounter, spool_regioncounter, LoadingArea,
		loading_region[0], loading_region[1], loading_region[2], loading_region[3],
		unpack_roadmap_flag, unpack_cellptr_flag, pedestrian_count);

	fprintf(stepDumpFp, " cv %d %d %d %d gm %d", cameraview, CameraCar, TargetCar, tracking_car, CurrentGameMode);

	fprintf(stepDumpFp, " civ %d %d %d", PingBufferPos, num_civilian_ai_cars, num_road_ping_points);
	fprintf(stepDumpFp, " cst");
	for (i = 0; i < 25; i++)
		fprintf(stepDumpFp, " %d", civilian_ai_data[i].ctrlState);

	fprintf(stepDumpFp, " cars");
	for (i = 0; i < 26; i++)
	{
		cp = &car_data[i];
		h = StepDumpHash(2166136261u, cp, offsetof(CAR_DATA, life));
		h = StepDumpHash(h, &cp->field_133, offsetof(CAR_DATA, light_trails) - offsetof(CAR_DATA, field_133));
		h = StepDumpHash(h, &cp->totalDamage, sizeof(CAR_DATA) - offsetof(CAR_DATA, totalDamage));
		fprintf(stepDumpFp, " %08x", h);
	}

	fprintf(stepDumpFp, " peds");
	for (i = 0; i < 20; i++)
	{
		pp = &pedestrians[i];
		h = StepDumpHash(2166136261u, &pp->position, offsetof(PEDESTRIAN, parts) - offsetof(PEDESTRIAN, position));
		h = StepDumpHash(h, &pp->flags, offsetof(PEDESTRIAN, motion) - offsetof(PEDESTRIAN, flags));
		h = StepDumpHash(h, &pp->speed, sizeof(PEDESTRIAN) - offsetof(PEDESTRIAN, speed));
		fprintf(stepDumpFp, " %08x", h);
	}
	if (gStepDumpCar >= 0)
	{
		const unsigned char *raw = (const unsigned char *)&car_data[gStepDumpCar];

		fprintf(stepDumpFp, " raw ");
		for (i = 0; i < (int)offsetof(CAR_DATA, light_trails); i++)
		{
			if (i >= (int)offsetof(CAR_DATA, life) && i < (int)offsetof(CAR_DATA, field_133))
				fprintf(stepDumpFp, "..");
			else
				fprintf(stepDumpFp, "%02x", raw[i]);
		}
	}
	if (gStepDumpPed >= 0)
	{
		const unsigned char *raw = (const unsigned char *)&pedestrians[gStepDumpPed];

		fprintf(stepDumpFp, " raw ");
		for (i = 0; i < (int)sizeof(PEDESTRIAN); i++)
		{
			if ((i >= (int)offsetof(PEDESTRIAN, parts) && i < (int)offsetof(PEDESTRIAN, flags))
				|| (i >= (int)offsetof(PEDESTRIAN, motion) && i < (int)offsetof(PEDESTRIAN, speed)))
				fprintf(stepDumpFp, "..");
			else
				fprintf(stepDumpFp, "%02x", raw[i]);
		}
	}
	fprintf(stepDumpFp, "\n");

	if (gStepDumpMax > 0 && CameraCnt >= gStepDumpMax)
	{
		fclose(stepDumpFp);
		exit(0);
	}
}

#endif /* PSX */

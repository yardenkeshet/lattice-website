/*****************************************************************************
*   Test code for MSDLL.						     *
*									     *
* Written by:  Gershon Elber				Ver 0.2, Nov 2025    *
******************************************************************************
* (C) Gershon Elber, Technion, Israel Institute	of Technology		     *
******************************************************************************
*   Module to provide a lattice generation interface to python.		     *
*****************************************************************************/

#include <stdio.h>
#include <math.h>
#include "inc_irit/misc_lib.h"
#include "inc_irit/geom_lib.h"
#include "inc_irit/allocate.h"
#include "inc_irit/iritprsr.h"
#include "inc_irit/triv_lib.h"
#include "inc_irit/cagd_lib.h"
#include "inc_irit/cagd_lib.h"
#include "inc_irit/user_lib.h"
#include "interface.h"

static void MicroStructProgressReportDefaultInit(IritMiscProgressReportStruct
								     *PRInfo);
static void MicroStructProgressReportDefaultUpdate(IritMiscProgressReportStruct
								     *PRInfo);
static void MicroStructProgressReportDefaultDone(IritMiscProgressReportStruct
					                             *PRInfo);

/*****************************************************************************
* DESCRIPTION:                                                               *
*   A default progress report init function - justs send IritMsg to stderr.  *
*                                                                            *
* PARAMETERS:                                                                *
*   char:   The message to initialize the progress.                          *
*                                                                            *
* RETURN VALUE:                                                              *
*   void                                                                     *
*****************************************************************************/
static void MicroStructProgressReportDefaultInit(IritMiscProgressReportStruct
					                              *PRInfo)
{
    fprintf(stderr, "%s     ", PRInfo -> InitMsg);
}

/*****************************************************************************
* DESCRIPTION:                                                               *
*   A default progress report update function - prints the current progress  *
* in percentages to stderr. 						     *
*                                                                            *
* PARAMETERS:                                                                *
*   Progress: N.S.F.I.                                                       *
*                                                                            *
* RETURN VALUE:                                                              *
*   void                                                                     *
*****************************************************************************/
static void MicroStructProgressReportDefaultUpdate(IritMiscProgressReportStruct
					                              *PRInfo)
{
    fprintf(stderr, "\b\b\b%3d", PRInfo -> Progress);
}

/*****************************************************************************
* DESCRIPTION:                                                               *
*   A default progress report done function - prints a new line to stderr.   *
*                                                                            *
* PARAMETERS:                                                                *
*   None                                                                     *
*                                                                            *
* RETURN VALUE:                                                              *
*   void                                                                     *
*****************************************************************************/
static void MicroStructProgressReportDefaultDone(IritMiscProgressReportStruct
					                              *PRInfo)
{
    fprintf(stderr, "\b\b\b%3d", 100);
    fprintf(stderr, "\n");
}

/*****************************************************************************
* DESCRIPTION:                                                               M
*   Test code.                                                               M
*                                                                            *
* PARAMETERS:                                                                M
*   arc:  N.S.F.I.                                                           M
*   argv: N.S.F.I.                                                           M
*                                                                            *
* RETURN VALUE:                                                              M
*   void                                                                     M
*                                                                            *
* SEE ALSO:                                                                  M
*                                                                            M
*                                                                            *
* KEYWORDS:                                                                  M
*   main                                                                     M
*****************************************************************************/
void main(int arc, char **argv)
{
    int NumTiles0[3] = { 0, 0, 0 },
        NumTiles[3] = { 4, 4, 4 };
    const char *ErrStr,
        *SrfRuled1IgsFile = "Input/RuledSrf1.igs",
	*SrfRuled2IgsFile = "Input/RuledSrf2.igs",
        *SrfExtrdIgsFile = "Input/ExtrudeSrf.igs",
        *SrfRevolvIgsFile = "Input/RevolveSrf.igs",
        *SrfOBJOutputFile = "Data/IGSConverted.obj",
	*VolDuckItdFile = "Input/DuckVol.itd",
      *VolSoleItdFile = "Input/SoleVol.itd";
    double TileParams[4],
        Graded[2] = { 0.5, 1.5 };

    MSDLLSetPolyTolerance(20);

    /* Update (once) to report progress. */
    MSDLLSetProgressReportFuncs(MicroStructProgressReportDefaultInit,
				MicroStructProgressReportDefaultUpdate,
				MicroStructProgressReportDefaultDone, NULL);

    ErrStr = MSDLLIGES2OBJ(SrfRevolvIgsFile, SrfOBJOutputFile);

    fprintf(stderr, "Generates some tiles...\n");
    TileParams[0] = 0.2;
    TileParams[1] = 0.1;
    TileParams[2] = 0.4;
    ErrStr = MSDLLGetTile(MSDLL_TILE_DIAGONAL, TileParams, Graded,
			  "Data/TileDiagonal.obj");
    TileParams[0] = 0.2;
    TileParams[1] = 0.0;
    ErrStr  = MSDLLGetTile(MSDLL_TILE_CROSS, TileParams, Graded,
			   "Data/TileCross.obj");
    TileParams[0] = 0.05;
    TileParams[1] = 3.5;
    ErrStr = MSDLLGetTile(MSDLL_TILE_CROSS_DIAGONAL, TileParams, Graded,
			  "Data/TileCrossDiag.obj");
    TileParams[0] = 3.0;
    TileParams[1] = 0.05;
    TileParams[2] = 0.4;
    TileParams[3] = 0.1;
    ErrStr = MSDLLGetTile(MSDLL_TILE_SPRING, TileParams, Graded,
			  "Data/TileSpring.obj");

    fprintf(stderr, "Processing Extrusion...\n");

    /* Center Size, Corner Size, Smooth Factor */
    TileParams[0] = 0.2;
    TileParams[1] = 0.1;
    TileParams[2] = 0.4;
    NumTiles[0] = NumTiles[1] = 4;
    NumTiles[2] = 3;
    ErrStr = MSDLLMSFromExtrusion("Input/BspDisk.igs", 1.0, NumTiles, Graded,
				  MSDLL_TILE_DIAGONAL, TileParams,
				  "Data/MSExtrd2.igs", "Data/MSExtrd2.obj");
    if (ErrStr != NULL)
        fprintf(stderr, ErrStr);

    /* Center Size, Corner Size, Smooth Factor */
    TileParams[0] = 0.2;
    TileParams[1] = 0.1;
    TileParams[2] = 0.4;
    NumTiles[0] = NumTiles[1] = NumTiles[2] = 3;
    ErrStr = MSDLLMSFromExtrusion(SrfExtrdIgsFile, 1.0, NumTiles0, Graded,
				  MSDLL_TILE_DIAGONAL, TileParams,
				  "Data/TVExtrd.igs", "Data/TVExtrd.obj");
    if (ErrStr != NULL)
        fprintf(stderr, ErrStr);
    ErrStr = MSDLLMSFromExtrusion(SrfExtrdIgsFile, 1.0, NumTiles, Graded,
				  MSDLL_TILE_DIAGONAL, TileParams,
				  "Data/MSExtrd.igs", "Data/MSExtrd.obj");
    if (ErrStr != NULL)
        fprintf(stderr, ErrStr);

    fprintf(stderr, "Processing Revolving...\n");

    /* Outer Radius, Inner Radius */
    TileParams[0] = 0.2;
    TileParams[1] = 0.0;
    NumTiles[0] = NumTiles[1] = 2;
    NumTiles[2] = 10;
    ErrStr = MSDLLMSFromRevolution(SrfRevolvIgsFile, NumTiles0, Graded,
				   MSDLL_TILE_CROSS, TileParams,
				   "Data/TVRevolv.igs", "Data/TVRevolv.obj");
    if (ErrStr != NULL)
        fprintf(stderr, ErrStr);
    ErrStr = MSDLLMSFromRevolution(SrfRevolvIgsFile, NumTiles, Graded,
				   MSDLL_TILE_CROSS, TileParams,
				   "Data/MSRevolv.igs", "Data/MSRevolv.obj");
    if (ErrStr != NULL)
        fprintf(stderr, ErrStr);

    fprintf(stderr, "Processing Ruling...\n");

    /* Cross Radius, Diagonal Rel Radius */
    TileParams[0] = 0.05;
    TileParams[1] = 3.5;
    NumTiles[0] = NumTiles[1] = 2;
    NumTiles[2] = 3;
    Graded[0] = 0.25;
    Graded[1] = 2.0;

    ErrStr = MSDLLMSFromRuling(SrfRuled1IgsFile, SrfRuled2IgsFile,
			       NumTiles0, Graded, MSDLL_TILE_CROSS_DIAGONAL,
			       TileParams, "Data/TVRuled.igs",
			       "Data/TVRuled.obj");
    if (ErrStr != NULL)
        fprintf(stderr, ErrStr);
    ErrStr = MSDLLMSFromRuling(SrfRuled1IgsFile, SrfRuled2IgsFile,
			       NumTiles, Graded, MSDLL_TILE_CROSS_DIAGONAL,
			       TileParams, "Data/MSRuled.igs",
			       "Data/MSRuled.obj");
    if (ErrStr != NULL)
        fprintf(stderr, ErrStr);

    Graded[0] = Graded[1] = 1.0; 			     /* No Grading. */

    ErrStr = MSDLLMSFromRuling(SrfRuled1IgsFile, SrfRuled2IgsFile,
			       NumTiles, Graded, MSDLL_TILE_CROSS_DIAGONAL,
			       TileParams, "Data/MSRuled2.igs",
			       "Data/MSRuled2.obj");
    if (ErrStr != NULL)
        fprintf(stderr, ErrStr);

    NumTiles[0] = NumTiles[1] = 3;
    TileParams[0] = 2.0;
    TileParams[1] = 0.075;
    TileParams[2] = 0.35;
    TileParams[3] = 0.1;

    ErrStr = MSDLLMSFromRuling(SrfRuled1IgsFile, SrfRuled2IgsFile,
			       NumTiles, Graded, MSDLL_TILE_SPRING,
			       TileParams, "Data/MSRuled3.igs",
			       "Data/MSRuled3.obj");
    if (ErrStr != NULL)
        fprintf(stderr, ErrStr);

    TileParams[0] = 0.2;
    TileParams[1] = 0.0;

    fprintf(stderr, "Processing Sole volume...\n");

    NumTiles[0] = NumTiles[1] = 10;
    NumTiles[2] = 1;
    ErrStr = MSDLLMSFromVolume(VolSoleItdFile,
			       NumTiles, Graded, MSDLL_TILE_CROSS,
			       TileParams, "Data/MSSoleVolume.igs",
			       "Data/MSSoleVolume.obj");
    if (ErrStr != NULL)
        fprintf(stderr, ErrStr);

    fprintf(stderr, "Processing Duck volume...\n");

    NumTiles[0] = NumTiles[1] = NumTiles[2] = 5;
    ErrStr = MSDLLMSFromVolume(VolDuckItdFile,
			       NumTiles, Graded, MSDLL_TILE_CROSS,
			       TileParams, "Data/MSDuckVolume.igs",
			       "Data/MSDuckVolume.obj");
    if (ErrStr != NULL)
        fprintf(stderr, ErrStr);

    fprintf(stderr, "Done...\n");
}

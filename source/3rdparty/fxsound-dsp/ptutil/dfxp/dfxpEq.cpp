/*
FxSound
Copyright (C) 2025  FxSound LLC

Contributors:
	www.theremino.com (2025)
	
This program is free software: you can redistribute it and/or modify
it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/* dfxpEq.cpp */

#include "codedefs.h"

#include <windows.h>
#include <stdio.h>

#include "u_dfxp.h" /* Must go before codedefs.h due to mmgr */

#include "dfxp.h"
#include "DfxSdk.h"
#include "qnt.h"
#include "GraphicEq.h"

/*
 * FUNCTION: dfxp_EqInit() 
 * DESCRIPTION:
 */
int dfxp_EqInit(PT_HANDLE *hp_dfxp)
{
	struct dfxpHdlType *cast_handle;

	cast_handle = (struct dfxpHdlType *)(hp_dfxp);

	if (cast_handle == NULL)
		return(OKAY);

	if (dfxpEqSetEqType(hp_dfxp, DFXP_GRAPHIC_EQ_NUM_BANDS) != OKAY)
		return(NOT_OKAY);

	/* Initialize the processing on flag */
	if (dfxpEqGetProcessingOn(hp_dfxp, DFXP_STORAGE_TYPE_MEMORY, &(cast_handle->eq.i_processing_on)) != OKAY)
		return(NOT_OKAY);


	return(OKAY);
}

/*
 * FUNCTION: dfxpEqSetEqType() 
 * DESCRIPTION:
 */
int dfxpEqSetEqType(PT_HANDLE *hp_dfxp, int i_eq_type)
{
	struct dfxpHdlType *cast_handle;

	cast_handle = (struct dfxpHdlType *)(hp_dfxp);

	if (cast_handle == NULL)
		return(OKAY);

	/* If the eq handle had previously been created, free the old one */
	if (cast_handle->eq.graphicEq_hdl != NULL)
	{
		if (GraphicEqFreeUp(&(cast_handle->eq.graphicEq_hdl)) != OKAY)
			return(NOT_OKAY);
	}

	/* Create the Graphic EQ handle */
	if (GraphicEqNew(&(cast_handle->eq.graphicEq_hdl), i_eq_type, cast_handle->trace.mode, cast_handle->slout1) != OKAY)

		return(NOT_OKAY);

	return(OKAY);
}

/*
 * FUNCTION: dfxpEqSetProcessingOn() 
 * DESCRIPTION:
 *
 *  i_storage_type can be either:
 *  DFXP_STORAGE_TYPE_REGISTRY
 *  DFXP_STORAGE_TYPE_MEMORY
 *  DFXP_STORAGE_TYPE_ALL
 *
 */
int dfxpEqSetProcessingOn(PT_HANDLE *hp_dfxp, int, int i_on)
{
	struct dfxpHdlType *cast_handle = (struct dfxpHdlType *)(hp_dfxp);
	if (cast_handle == NULL)
		return OKAY;
	cast_handle->eq.i_processing_on = i_on;
	return OKAY;
}

int dfxpEqGetProcessingOn(PT_HANDLE *hp_dfxp, int, int *ip_on)
{
	struct dfxpHdlType *cast_handle = (struct dfxpHdlType *)(hp_dfxp);
	if (cast_handle == NULL)
		return OKAY;
	if (ip_on == NULL)
		return NOT_OKAY;
	*ip_on = cast_handle->eq.i_processing_on;
	return OKAY;
}

int dfxpEqGetBandCenterFrequency(PT_HANDLE *hp_dfxp, int i_band_num, realtype *rp_center_freq)
{
	struct dfxpHdlType *cast_handle;

	cast_handle = (struct dfxpHdlType *)(hp_dfxp);

	if (cast_handle == NULL)
		return(OKAY);

	if (cast_handle->eq.graphicEq_hdl == NULL)
		return(NOT_OKAY);

	if (GraphicEqGetBandCenterFrequency(cast_handle->eq.graphicEq_hdl, i_band_num, rp_center_freq) != OKAY)
		return(NOT_OKAY);

	return(OKAY);
}

/*
 * FUNCTION: dfxpEqSetBandBoostCut() 
 * DESCRIPTION:
 */
int dfxpEqSetBandBoostCut(PT_HANDLE *hp_dfxp, int, int i_band_num, realtype r_boost_cut)
{
	struct dfxpHdlType *cast_handle = (struct dfxpHdlType *)(hp_dfxp);
	if (cast_handle == NULL)
		return OKAY;
	if (cast_handle->eq.graphicEq_hdl == NULL)
		return NOT_OKAY;
	if ((i_band_num < 1) || (i_band_num > DFXP_GRAPHIC_EQ_NUM_BANDS))
		return NOT_OKAY;
	if (r_boost_cut < DFXP_GRAPHIC_EQ_MIN_BOOST_OR_CUT_DB)
		r_boost_cut = DFXP_GRAPHIC_EQ_MIN_BOOST_OR_CUT_DB;
	else if (r_boost_cut > DFXP_GRAPHIC_EQ_MAX_BOOST_OR_CUT_DB)
		r_boost_cut = DFXP_GRAPHIC_EQ_MAX_BOOST_OR_CUT_DB;
	return GraphicEqSetBandBoostCut(cast_handle->eq.graphicEq_hdl, i_band_num, r_boost_cut);
}

int dfxpEqGetBandBoostCut_FromProcessing(PT_HANDLE *hp_dfxp, int i_band_num, realtype *rp_boost_cut, wchar_t *wcp_boost_cut)
{	
	struct dfxpHdlType *cast_handle;

	cast_handle = (struct dfxpHdlType *)(hp_dfxp);

	if (cast_handle == NULL)
		return(OKAY);

	*rp_boost_cut = (realtype)0.0;
	swprintf(wcp_boost_cut, L"%.2f", *rp_boost_cut);

	if (cast_handle->eq.graphicEq_hdl == NULL)
		return(NOT_OKAY);

	if ((i_band_num < 1) || (i_band_num > DFXP_GRAPHIC_EQ_NUM_BANDS))
		return(NOT_OKAY);

   if (GraphicEqGetBandBoostCut(cast_handle->eq.graphicEq_hdl, i_band_num, rp_boost_cut) != OKAY)
		return(NOT_OKAY);

	swprintf(wcp_boost_cut, L"%.2f", *rp_boost_cut);

	return(OKAY);
}

/*
 * FUNCTION: dfxpEqGetBandBoostCut_FromRegistry() 
 * DESCRIPTION:
 *
 *  Gets the currently stored boost cut setting in the registry for the specified band.
 *
 */
int dfxpEqGetBandBoostCut_FromRegistry(PT_HANDLE *hp_dfxp, int i_band_num, realtype *rp_boost_cut, wchar_t *wcp_boost_cut)
{
	return dfxpEqGetBandBoostCut_FromProcessing(hp_dfxp, i_band_num, rp_boost_cut, wcp_boost_cut);
}

int dfxpEqGetGraphicEqHdl(PT_HANDLE *hp_dfxp, PT_HANDLE **hpp_graphicEq)
{
	struct dfxpHdlType *cast_handle;

	cast_handle = (struct dfxpHdlType *)(hp_dfxp);

	if (cast_handle == NULL)
		return(OKAY);

	*hpp_graphicEq = cast_handle->eq.graphicEq_hdl;

	return(OKAY);
}
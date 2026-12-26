/*
 * An exposure adjustment driver based on Qcom DSPP for OLED devices
 *
 * Copyright (C) 2012-2014, The Linux Foundation. All rights reserved.
 * Copyright (C) Sony Mobile Communications Inc. All rights reserved.
 * Copyright (C) 2014-2018, AngeloGioacchino Del Regno <kholk11@gmail.com>
 * Copyright (C) 2018, Devries <therkduan@gmail.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/notifier.h>

#include "dsi_display.h"
#include "dsi_panel.h"
#include "../sde/sde_crtc.h"
#include "../sde/sde_plane.h"
#include "exposure_adjustment.h"

static bool pcc_backlight_enable = false;
static u32 last_level = ELVSS_OFF_THRESHOLD;

static int ea_panel_set_scale(u32 scale)
{
	struct dsi_display *display = get_main_display();
	struct drm_crtc *crtc = display->drm_conn->state->crtc;

	if (!crtc) {
		pr_err("ERROR: Cannot find display panel with CRTC\n");
		return -ENODEV;
	}

	return sde_cp_crtc_set_pcc_scale(crtc, scale);
}

bool ea_panel_is_enabled(void)
{
	return pcc_backlight_enable;
}

void ea_panel_mode_ctrl(struct dsi_panel *panel, bool enable)
{
	mutex_lock(&panel->panel_lock);
	if (pcc_backlight_enable != enable) {
		pcc_backlight_enable = enable;
		pr_debug("Recover backlight level = %d\n", last_level);
		dsi_panel_set_backlight(panel, last_level);
		if (!enable)
			ea_panel_set_scale(PCC_SCALE_ONE);
	}
	mutex_unlock(&panel->panel_lock);
}

u32 ea_panel_calc_backlight(u32 bl_lvl)
{
	u32 scale = PCC_SCALE_ONE;

	last_level = bl_lvl;

	if (!pcc_backlight_enable)
		return bl_lvl;

	if (bl_lvl < ELVSS_OFF_THRESHOLD)
		scale = min_t(u32, bl_lvl * PCC_BACKLIGHT_SCALE +
				EXPOSURE_ADJUSTMENT_MIN, PCC_SCALE_ONE);

	if (ea_panel_set_scale(scale)) {
		pr_err("ERROR: Failed to set PCC scale\n");
		return bl_lvl;
	}

	return max_t(u32, bl_lvl, ELVSS_OFF_THRESHOLD);
}
